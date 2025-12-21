#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
morph2d.py

Single-file 2D shape morphing demo.

Fixes:
- Correct hole rendering for glyphs (A/B/8 etc.) via explicit even-odd (XOR) fill.
- Correct hole-aware rasterization for SDF via even-odd mask.
- Add hold frames at start/end for GIF playback.

Supports:
- Geometry shapes
- Text / digits via glyph outlines (multiple contours)
- Three morphing algorithms: point / curve / sdf
- GIF export (one GIF per pair)
"""

# ============================================================
# Imports & Global Parameters
# ============================================================
import argparse
import numpy as np
import matplotlib.pyplot as plt
from matplotlib import animation
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
from matplotlib.patches import PathPatch
from scipy.ndimage import distance_transform_edt
from skimage.measure import find_contours

N_SAMPLES = 256
CANVAS_SIZE = 256
FPS = 30

# ============================================================
# Helpers
# ============================================================

def ensure_closed(pts: np.ndarray) -> np.ndarray:
    if len(pts) == 0:
        return pts
    if np.allclose(pts[0], pts[-1]):
        return pts
    return np.vstack([pts, pts[0]])

def signed_area(pts: np.ndarray) -> float:
    """Signed polygon area (shoelace)."""
    if len(pts) < 3:
        return 0.0
    p = pts
    if not np.allclose(p[0], p[-1]):
        p = np.vstack([p, p[0]])
    x, y = p[:, 0], p[:, 1]
    return 0.5 * float(np.sum(x[:-1] * y[1:] - x[1:] * y[:-1]))

def poly_centroid(pts: np.ndarray) -> np.ndarray:
    """Simple centroid (average of vertices) - good enough for containment tests."""
    return pts.mean(axis=0)

def point_in_poly(pt: np.ndarray, poly: np.ndarray) -> bool:
    """Point-in-polygon test using matplotlib Path."""
    poly = ensure_closed(poly)
    path = Path(poly)
    return bool(path.contains_point(tuple(pt)))

# ============================================================
# (A) Shape Sources
# ============================================================

def make_geom(name: str, n: int = N_SAMPLES):
    """Generate basic geometric shapes as closed contours: list of contours."""
    if name == "circle":
        t = np.linspace(0, 2 * np.pi, n, endpoint=False)
        pts = np.c_[np.cos(t), np.sin(t)]
        return [ensure_closed(pts)]

    if name == "square":
        pts = np.array([[-1, -1], [1, -1], [1, 1], [-1, 1]])
        return [ensure_closed(pts)]

    if name == "triangle":
        pts = np.array([[0, 1], [-1, -1], [1, -1]])
        return [ensure_closed(pts)]

    if name == "star":
        r1, r2 = 1.0, 0.45
        pts = []
        for i in range(10):
            r = r1 if i % 2 == 0 else r2
            a = i * np.pi / 5.0
            pts.append([r * np.cos(a), r * np.sin(a)])
        return [ensure_closed(np.array(pts))]

    raise ValueError(f"Unknown geometry: {name}")


def make_text(s: str, font_size: float = 1.0):
    """
    Convert text into polyline contours using matplotlib TextPath.
    Keep ALL contours (outer + holes).
    """
    font = FontProperties(family="DejaVu Sans")
    tp = TextPath((0, 0), s, size=font_size, prop=font)

    polys = tp.to_polygons()  # outer + holes as separate polygons
    contours = []
    for p in polys:
        if len(p) >= 3:
            contours.append(ensure_closed(p))

    if not contours:
        raise RuntimeError(f"No contours extracted from text: {s}")

    # Sort by absolute area descending (outer typically first)
    contours.sort(key=lambda c: abs(signed_area(c)), reverse=True)
    return contours

# ============================================================
# (B) Unified Representation + Sampling
# ============================================================

def resample(pts: np.ndarray, n: int = N_SAMPLES) -> np.ndarray:
    """Arc-length resampling of a polyline."""
    if len(pts) < 2:
        return np.repeat(pts[:1], n, axis=0)

    pts = ensure_closed(pts)
    d = np.linalg.norm(np.diff(pts, axis=0), axis=1)
    s = np.concatenate([[0.0], np.cumsum(d)])
    total = float(s[-1])
    if total <= 1e-12:
        return np.repeat(pts[:1], n, axis=0)

    t = np.linspace(0.0, total, n)
    out = np.zeros((n, 2), dtype=float)
    for i in range(2):
        out[:, i] = np.interp(t, s, pts[:, i])
    return out

def resample_shape(contours, n_per_contour: int = N_SAMPLES):
    return [resample(c, n_per_contour) for c in contours]

# ============================================================
# (C) Preprocessing
# ============================================================

def normalize_shape(contours):
    """Center and scale an entire shape (all contours)."""
    all_pts = np.vstack(contours)
    c = all_pts.mean(axis=0)
    shifted = [cc - c for cc in contours]

    all_shifted = np.vstack(shifted)
    scale = np.max(np.linalg.norm(all_shifted, axis=1))
    if scale <= 1e-12:
        scale = 1.0
    return [cc / scale for cc in shifted]

def best_circular_shift(A: np.ndarray, B: np.ndarray) -> np.ndarray:
    """Best circular shift for contour B to match A (same length)."""
    n = len(B)
    best_i, best_err = 0, 1e30
    for i in range(n):
        Br = np.roll(B, i, axis=0)
        err = np.mean(np.linalg.norm(A - Br, axis=1))
        if err < best_err:
            best_err = err
            best_i = i
    return np.roll(B, best_i, axis=0)

def align_shape_pointwise(A_contours, B_contours):
    """Align B to A by circular shift, contour-by-contour. Requires same contour count."""
    if len(A_contours) != len(B_contours):
        return None
    out = []
    for Ac, Bc in zip(A_contours, B_contours):
        out.append(best_circular_shift(Ac, Bc))
    return out

# ============================================================
# Hole handling: compute containment depth (parity)
# ============================================================

def contour_depths(contours):
    """
    For each contour, compute how many other contours contain it.
    Depth parity determines fill color in even-odd rule:
      depth even  -> filled (outer, islands)
      depth odd   -> hole
    """
    centroids = [poly_centroid(c) for c in contours]
    depths = [0] * len(contours)

    for i in range(len(contours)):
        pt = centroids[i]
        count = 0
        for j in range(len(contours)):
            if i == j:
                continue
            if point_in_poly(pt, contours[j]):
                count += 1
        depths[i] = count
    return depths

# ============================================================
# (D) Morphing Algorithms
# ============================================================

def morph_point(A_contours, B_contours, t: float):
    return [(1.0 - t) * Ac + t * Bc for Ac, Bc in zip(A_contours, B_contours)]

def morph_curve(A_contours, B_contours, t: float):
    """
    Lightweight curve-ish morph:
    interpolate positions + tangent blend for smoother transition.
    """
    out = []
    for Ac, Bc in zip(A_contours, B_contours):
        TA = np.gradient(Ac, axis=0)
        TB = np.gradient(Bc, axis=0)
        P = (1.0 - t) * Ac + t * Bc
        T = (1.0 - t) * TA + t * TB
        out.append(P + 0.08 * T)
    return out

def shape_to_mask_evenodd(contours, size=CANVAS_SIZE):
    """
    Rasterize shape into a binary mask using true even-odd rule:
    mask = XOR over inside(contour_i)
    """
    ys, xs = np.mgrid[0:size, 0:size]
    X = xs / (size - 1) * 2 - 1
    Y = ys / (size - 1) * 2 - 1
    points = np.c_[X.ravel(), Y.ravel()]

    mask = np.zeros((size * size,), dtype=bool)
    for c in contours:
        c = ensure_closed(c)
        inside = Path(c).contains_points(points)
        mask ^= inside  # XOR = even-odd fill
    return mask.reshape((size, size))

def morph_sdf(A_contours, B_contours, t: float):
    """
    SDF morphing using even-odd masks (hole aware).
    """
    maskA = shape_to_mask_evenodd(A_contours)
    maskB = shape_to_mask_evenodd(B_contours)

    sdfA = distance_transform_edt(~maskA) - distance_transform_edt(maskA)
    sdfB = distance_transform_edt(~maskB) - distance_transform_edt(maskB)
    sdf = (1.0 - t) * sdfA + t * sdfB

    cs = find_contours(sdf, 0.0)
    if not cs:
        return A_contours

    out = []
    for c in cs:
        c = np.fliplr(c)                       # (row,col)->(x,y)
        c = c / (CANVAS_SIZE - 1) * 2 - 1      # to [-1,1]
        c = ensure_closed(c)
        out.append(resample(c, N_SAMPLES))

    # Sort by abs area descending (outer first)
    out.sort(key=lambda cc: abs(signed_area(cc)), reverse=True)
    return out

# ============================================================
# (E) Render & Export
# ============================================================

def render_frame(ax, contours, title=None):
    """
    Render with explicit even-odd rule:
    - contours with even depth: fill black
    - contours with odd depth : fill white (hole)
    """
    ax.clear()

    depths = contour_depths(contours)

    # Draw filled regions first (even depth)
    for c, d in sorted(zip(contours, depths), key=lambda x: abs(signed_area(x[0])), reverse=True):
        path = Path(ensure_closed(c))
        if d % 2 == 0:
            patch = PathPatch(path, facecolor="black", edgecolor="black", lw=1)
            ax.add_patch(patch)

    # Draw holes on top (odd depth)
    for c, d in sorted(zip(contours, depths), key=lambda x: abs(signed_area(x[0])), reverse=True):
        path = Path(ensure_closed(c))
        if d % 2 == 1:
            patch = PathPatch(path, facecolor="white", edgecolor="black", lw=1)
            ax.add_patch(patch)

    if title:
        ax.set_title(title, fontsize=10)

    ax.set_aspect('equal')
    ax.axis('off')
    ax.set_xlim(-1.2, 1.2)
    ax.set_ylim(-1.2, 1.2)

def export_gif(A_contours, B_contours, algo, out_path, frames=60, hold=10):
    fig, ax = plt.subplots()
    total_frames = frames + 2 * hold

    def morph_fn(tt):
        if algo == "point":
            return morph_point(A_contours, B_contours, tt)
        if algo == "curve":
            return morph_curve(A_contours, B_contours, tt)
        if algo == "sdf":
            return morph_sdf(A_contours, B_contours, tt)
        raise ValueError(algo)

    def animate(i):
        if i < hold:
            tt = 0.0
        elif i >= hold + frames:
            tt = 1.0
        else:
            tt = (i - hold) / max(1, (frames - 1))
        C = morph_fn(tt)
        render_frame(ax, C)

    anim = animation.FuncAnimation(fig, animate, frames=total_frames)
    anim.save(out_path, fps=FPS)
    plt.close(fig)

# ============================================================
# (F) Main
# ============================================================

def parse_shape(spec: str):
    """Parse 'text:1' or 'geom:circle' -> list of contours."""
    kind, name = spec.split(":")
    if kind == "text":
        contours = make_text(name)
    elif kind == "geom":
        contours = make_geom(name)
    else:
        raise ValueError(spec)

    contours = normalize_shape(contours)
    contours = resample_shape(contours, N_SAMPLES)
    return contours

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--algo", choices=["point", "curve", "sdf"], default="point",
                        help="Morphing algorithm.")
    parser.add_argument("--pairs", nargs="*", default=None,
                        help="Pairs like: text:1-text:7 geom:circle-geom:square")
    parser.add_argument("--frames", type=int, default=60,
                        help="Number of transition frames (excluding hold).")
    parser.add_argument("--hold", type=int, default=10,
                        help="Number of hold frames at start and end.")
    parser.add_argument("--fps", type=int, default=30,
                        help="GIF fps.")
    parser.add_argument("--out_prefix", default="out",
                        help="Output prefix (one gif per pair).")
    args = parser.parse_args()

    global FPS
    FPS = args.fps

    pairs = [
        ("text:1", "text:7"),
        ("text:3", "text:8"),
        ("text:A", "text:B"),
        ("text:8", "text:0"),
        ("text:O", "text:I"),
        ("geom:circle", "geom:square"),
    ]

    if args.pairs:
        pairs = [tuple(p.split("-")) for p in args.pairs]

    for a, b in pairs:
        A = parse_shape(a)
        B = parse_shape(b)

        algo = args.algo

        # point/curve requires same contour count; otherwise fallback to sdf
        if algo in ("point", "curve"):
            aligned_B = align_shape_pointwise(A, B)
            if aligned_B is None:
                print(f"[WARN] Contour count mismatch for {a} -> {b}. Fallback to SDF.")
                algo = "sdf"
            else:
                B = aligned_B

        out_name = f"{args.out_prefix}_{a.replace(':','_')}_to_{b.replace(':','_')}_{algo}.gif"
        print("Exporting:", out_name)
        export_gif(A, B, algo, out_name, frames=args.frames, hold=args.hold)

if __name__ == "__main__":
    main()

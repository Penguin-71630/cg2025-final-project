# gen_mesh.py
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
from matplotlib.tri import Triangulation

def get_text_triangles(text, density=20):
    # 1. 取得文字路徑
    font = FontProperties(family="DejaVu Sans", weight='bold')
    tp = TextPath((0, 0), text, size=1, prop=font)
    
    # 2. 產生網格點 (Grid Sampling)
    # 我們在文字的 Bounding Box 內產生密集的點
    extents = tp.get_extents()
    xmin, ymin, xmax, ymax = extents.xmin, extents.ymin, extents.xmax, extents.ymax
    
    # 產生規則網格
    x = np.linspace(xmin, xmax, density)
    y = np.linspace(ymin, ymax, density)
    xv, yv = np.meshgrid(x, y)
    xv = xv.flatten()
    yv = yv.flatten()
    points = np.column_stack((xv, yv))
    
    # 3. 篩選：只保留「在文字內部」的點
    path = Path(tp.vertices, tp.codes)
    mask = path.contains_points(points)
    valid_points = points[mask]
    
    # 4. 三角化 (Delaunay Triangulation)
    # matplotlib 會自動幫我們把這些散亂的點連成三角形
    tri = Triangulation(valid_points[:, 0], valid_points[:, 1])
    
    # 5. 過濾掉太長或錯誤的三角形 (Delaunay 會試圖填滿凹陷處，如 G 的缺口)
    # 我們檢查三角形的重心是否在文字內
    triangles = tri.triangles # 這是索引 [ [0,1,2], [2,3,4] ... ]
    vertices = np.column_stack((tri.x, tri.y))
    
    final_vertices = []
    
    for t_indices in triangles:
        # 取出這個三角形的三個點
        p0 = vertices[t_indices[0]]
        p1 = vertices[t_indices[1]]
        p2 = vertices[t_indices[2]]
        
        # 算重心
        centroid = (p0 + p1 + p2) / 3.0
        
        # 如果重心在文字內，這個三角形才是合法的
        if path.contains_point(centroid):
            # 存入三個點 (Triangle Soup 格式，不共用頂點)
            final_vertices.extend([p0, p1, p2])
            
    return np.array(final_vertices)

def save_to_file(filename, verts):
    # 存檔格式：每行一個點 x y z (z=0)
    # 每 3 行代表一個三角形
    with open(filename, 'w') as f:
        for p in verts:
            f.write(f"{p[0]:.6f} {p[1]:.6f} 0.000000\n")
    print(f"Saved {len(verts)//3} triangles ({len(verts)} vertices) to {filename}")

# --- 主程式 ---
# 密度越高，三角形越多，字越圓滑
tris_G = get_text_triangles("G", density=40)
tris_A = get_text_triangles("A", density=40)

# 為了 Morphing，兩個檔案的頂點數必須一樣
# 我們補齊較少的那個 (補 0 或補最後一個三角形都可以)
max_verts = max(len(tris_G), len(tris_A))

def pad_vertices(verts, target_len):
    current_len = len(verts)
    if current_len < target_len:
        # 拿最後一個三角形重複填補
        last_tri = verts[-3:] 
        needed = target_len - current_len
        # 補滿
        padding = np.tile(last_tri, (needed // 3 + 1, 1))
        verts = np.vstack((verts, padding[:needed]))
    return verts

tris_G = pad_vertices(tris_G, max_verts)
tris_A = pad_vertices(tris_A, max_verts)

save_to_file("mesh_G.txt", tris_G)
save_to_file("mesh_A.txt", tris_A)
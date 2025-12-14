import numpy as np
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, PillowWriter

# ----------------------------------------------------
# SDF 定義：方形與圓形
# ----------------------------------------------------
def sdf_square(x, y, size=1.0):
    # 方形中心在 (0,0)，半邊長 = size
    dx = np.abs(x) - size
    dy = np.abs(y) - size
    outside = np.maximum(dx, dy)
    inside = np.minimum(np.maximum(dx, dy), 0.0)
    return outside + inside   # signed distance

def sdf_circle(x, y, radius=1.0):
    return np.sqrt(x*x + y*y) - radius   # r - R


# ----------------------------------------------------
# SDF 線性補間
# ----------------------------------------------------
def sdf_lerp(sdfA, sdfB, t):
    return (1 - t) * sdfA + t * sdfB


# ----------------------------------------------------
# 建立像素網格
# ----------------------------------------------------
res = 400
lin = np.linspace(-1.5, 1.5, res)
X, Y = np.meshgrid(lin, lin)

SDF_A = sdf_square(X, Y, size=1.0)
SDF_B = sdf_circle(X, Y, radius=1.0)


# ----------------------------------------------------
# 動畫設定
# ----------------------------------------------------
fig, ax = plt.subplots(figsize=(5,5))
ax.set_axis_off()
img = ax.imshow(SDF_A < 0, extent=[-1.5,1.5,-1.5,1.5], cmap="gray_r")

def update(frame):
    t = frame / 100
    # smoothstep easing
    f = 3*t*t - 2*t*t*t
    S = sdf_lerp(SDF_A, SDF_B, f)
    img.set_data(S < 0)  # inside = True = 白色 (或反色)
    return [img]

ani = FuncAnimation(fig, update, frames=101, interval=40)

# ----------------------------------------------------
# 輸出 GIF
# ----------------------------------------------------
ani.save("sdf_morph.gif", writer=PillowWriter(fps=30))
print("GIF saved as sdf_morph.gif")

plt.show()


import numpy as np
import matplotlib.pyplot as plt
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
from matplotlib.path import Path
from scipy.spatial import cKDTree

def get_outline_points(text, density=1000):
    """取得文字的外框點雲 (用來做吸附的目標)"""
    font = FontProperties(family="DejaVu Sans", weight='bold')
    tp = TextPath((0, 0), text, size=1, prop=font)
    vertices = tp.vertices
    
    # 簡單插值讓邊緣點夠密
    new_vertices = []
    for i in range(len(vertices)-1):
        p1, p2 = vertices[i], vertices[i+1]
        dist = np.linalg.norm(p1 - p2)
        steps = int(dist * 50) + 1
        for s in range(steps):
            new_vertices.append(p1 + (p2 - p1) * (s/steps))
    return np.array(new_vertices), tp

def generate_rubber_mesh(text_start, text_end, grid_res=50):
    # 1. 建立標準網格 (Rubber Sheet)
    x = np.linspace(-0.2, 1.2, grid_res) # 範圍稍微抓大一點包住字
    y = np.linspace(-0.2, 1.2, grid_res)
    xv, yv = np.meshgrid(x, y)
    
    # 原始網格點
    grid_points = np.column_stack((xv.flatten(), yv.flatten()))
    
    # 2. 建立三角形索引 (Indices) - 這是 Manim 效果的關鍵，保持連接！
    indices = []
    for i in range(grid_res - 1):
        for j in range(grid_res - 1):
            # 四個角的 index
            a = i * grid_res + j
            b = i * grid_res + (j + 1)
            c = (i + 1) * grid_res + j
            d = (i + 1) * grid_res + (j + 1)
            # 切成兩個三角形
            indices.extend([a, b, d, a, d, c])
            
    # 3. 定義 "吸附" 函式 (Shrinkwrap)
    def shrinkwrap(target_text, points):
        boundary_pts, tp = get_outline_points(target_text)
        path = Path(tp.vertices, tp.codes)
        
        # 建立 KDTree 方便找最近點
        tree = cKDTree(boundary_pts)
        
        morphed_points = []
        for p in points:
            # 如果點在字裡面，保留原位 (或是稍微做一點平滑)
            if path.contains_point(p):
                morphed_points.append(p)
            else:
                # 如果在外面，吸附到最近的邊緣點
                dist, idx = tree.query(p)
                morphed_points.append(boundary_pts[idx])
                
        return np.array(morphed_points)

    # 4. 對兩個字分別做吸附
    # 這裡有個小技巧：我們先把網格置中對齊文字
    # 但為了簡單，假設文字都在 0~1 之間
    
    mesh_start = shrinkwrap(text_start, grid_points)
    mesh_end   = shrinkwrap(text_end,   grid_points)
    
    return mesh_start, mesh_end, np.array(indices)

def save_obj_like(filename, verts, indices):
    # 為了方便 C++ 讀取，我們存成簡單格式
    # V <num_verts>
    # I <num_indices>
    # ... vertices ...
    # ... indices ...
    with open(filename, 'w') as f:
        f.write(f"V {len(verts)}\n")
        f.write(f"I {len(indices)}\n")
        for p in verts:
            f.write(f"{p[0]:.6f} {p[1]:.6f} 0.000000\n")
        for i in indices:
            f.write(f"{i}\n")
    print(f"Saved {filename}")

# --- 主程式 ---
pts_G, pts_K, indices = generate_rubber_mesh("G", "K", grid_res=60)

save_obj_like("rubber_G.txt", pts_G, indices)
save_obj_like("rubber_K.txt", pts_K, indices)
#save_obj_like("rubber_indices.txt", indices, None) # Indices 是一樣的，存一份就好
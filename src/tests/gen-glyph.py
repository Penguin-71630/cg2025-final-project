import matplotlib.pyplot as plt
from matplotlib.text import TextPath
import numpy as np

def text_to_cpp_data(text, sample_points=1000, visualize=True):
    # 1. 建立 TextPath
    # size=10 讓座標大一點比較好讀，prop=None 使用預設字型
    t = TextPath((0, 0), text, size=10, prop=None) 
    
    # 2. 將貝茲曲線轉為多邊形
    polygons = t.to_polygons()
    
    if not polygons:
        print("Error: No polygons generated.")
        return []

    # 3. 取出最長的那段輪廓 (暫時忽略 'O' 的內圈或 'i' 的點)
    best_poly = max(polygons, key=lambda x: len(x))
    
    # --- 改良版取樣邏輯 (Arc Length Resampling) ---
    # 為了讓 Morphing 速度均勻，我們不應該用 Index 插值，而應該用「長度」插值
    # 這樣直線和曲線上的點密度才會一樣
    
    # A. 算出原本多邊形每一段的長度
    old_points = np.array(best_poly)
    diffs = old_points[1:] - old_points[:-1]
    distances = np.sqrt(np.sum(diffs**2, axis=1)) # 每一小段的歐式距離
    
    # B. 算出累積長度 (Cumulative Distance)
    # [0, d1, d1+d2, d1+d2+d3, ...]
    cum_dist = np.zeros(len(old_points))
    cum_dist[1:] = np.cumsum(distances)
    total_length = cum_dist[-1]
    
    # C. 產生新的均勻分布的距離點 (0 ~ total_length)
    new_distances = np.linspace(0, total_length, sample_points)
    
    # D. 對 X 和 Y 分別做線性插值 (Based on distance)
    new_xs = np.interp(new_distances, cum_dist, old_points[:, 0])
    new_ys = np.interp(new_distances, cum_dist, old_points[:, 1])
    
    # 合併回 (N, 2) 的陣列
    new_points = np.column_stack((new_xs, new_ys))
    
    # --- 視覺化 ---
    if visualize:
        plt.figure(figsize=(6, 6))
        
        # 畫出原本的輪廓 (灰色虛線) 用來比對
        plt.plot(old_points[:,0], old_points[:,1], 'k--', alpha=0.3, label='Original Path')
        
        # 畫出 Resample 後的點 (紅色點點)
        plt.scatter(new_points[:,0], new_points[:,1], c='red', s=2, label=f'Resampled ({sample_points} pts)')
        
        # 畫出連線 (藍色線)
        plt.plot(new_points[:,0], new_points[:,1], c='blue', alpha=0.5)
        
        plt.axis('equal') # 保持長寬比
        plt.legend()
        plt.title(f"Shape Preview: '{text}'")
        plt.grid(True)
        plt.show()

    return new_points

# --- Main Execution ---

target_text = "G"  # 在這裡修改你想抓的字 (例如: G, S, &)
points = text_to_cpp_data(target_text, sample_points=1000, visualize=True)

# 輸出成 C++ Code
print(f"// Data for letter '{target_text}'")
print(f"std::vector<glm::vec3> getLetter{target_text}() {{")
print(f"    std::vector<glm::vec3> points;")
print(f"    points.reserve({len(points)});") # 優化：預留記憶體

# 計算中心點，讓圖形自動置中 (Optional)
center_x = np.mean(points[:, 0])
center_y = np.mean(points[:, 1])

for p in points:
    # 輸出時自動置中 (減去中心點)，這樣在 OpenGL 裡比較好控制旋轉縮放
    # 這裡把 Z 軸設為 0.0f
    print(f"    points.push_back(glm::vec3({p[0]-center_x:.4f}f, {p[1]-center_y:.4f}f, 0.0f));")

print("    return points;")
print("}")
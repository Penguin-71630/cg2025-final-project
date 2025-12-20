import matplotlib.pyplot as plt
from matplotlib.text import TextPath
from matplotlib.font_manager import FontProperties
import numpy as np

def generate_cpp_header(target_text, points, var_name_suffix):
    # (這部分的 C++ 輸出邏輯跟上一版一樣，為了節省篇幅我這裡省略)
    # (請直接用上一回提供的 generate_cpp_header 即可)
    # (唯一要注意的是要把變數名稱處理好，避免 C++ 語法錯誤)
    
    # 這裡稍微補一個簡單的名稱處理，防止特殊符號報錯
    safe_name = var_name_suffix
    replacements = {
        "\\": "", "$": "", "{": "", "}": "", 
        "sum": "Sum", "int": "Integral", "pi": "Pi", 
        "infty": "Infinity", "sqrt": "Sqrt", "=": "Equal"
    }
    for k, v in replacements.items():
        safe_name = safe_name.replace(k, v)
    
    # ... (接續上一回的 print 邏輯) ...
    print(f"namespace ShapeData_{safe_name} {{")
    print(f"    static const float rawData[] = {{")
    
    center_x = np.mean(points[:, 0])
    center_y = np.mean(points[:, 1])
    
    buffer = "        "
    for i, p in enumerate(points):
        entry = f"{p[0]-center_x:.5f}f, {p[1]-center_y:.5f}f, 0.0f, "
        buffer += entry
        if (i + 1) % 3 == 0:
            print(buffer)
            buffer = "        "
    if buffer.strip(): print(buffer)
            
    print("    };")
    print(f"    static const int totalRawPoints = sizeof(rawData) / (3 * sizeof(float));")
    print(f"}}")
    print(f"inline std::vector<glm::vec3> get{safe_name}(int targetCount) {{")
    # ... (接續上一回的 resampling 邏輯) ...
    # ...
    print(f"}}")


def text_to_cpp_data_multi_stroke(text, sample_points=2000, visualize=True):
    # 1. 建立 TextPath
    # 關鍵：這裡不需要特別指定 FontProperties，
    # 只要字串裡有 $，Matplotlib 會自動用內建的數學字體 (cmr10)
    t = TextPath((0, 0), text, size=10) 
    
    # 2. 轉為多邊形列表 (list of arrays)
    polygons = t.to_polygons()
    
    if not polygons:
        print("Error: No polygons generated.")
        return []

    # --- 核心修改：處理多筆畫 (Multi-stroke) ---
    
    # A. 先算出「所有筆畫」的總長度
    total_arc_length = 0.0
    poly_lengths = []     # 存每一筆畫的長度
    poly_distances = []   # 存每一筆畫內部的 distance array
    
    for poly in polygons:
        # 算出這一筆畫的長度
        pts = np.array(poly)
        diffs = pts[1:] - pts[:-1]
        dists = np.sqrt(np.sum(diffs**2, axis=1))
        length = np.sum(dists)
        
        total_arc_length += length
        poly_lengths.append(length)
        poly_distances.append(dists)

    # B. 開始分配點數
    # 我們要把 sample_points (例如 2000) 分配給不同的筆畫
    # 筆畫越長，分配到的點越多
    
    all_new_points = []
    
    for i, poly in enumerate(polygons):
        # 這一筆畫應該分到幾個點？ (按比例分配)
        if total_arc_length == 0: break
        
        count_for_this_stroke = int(sample_points * (poly_lengths[i] / total_arc_length))
        if count_for_this_stroke < 2: continue # 太短的噪點忽略
        
        # --- 對這一筆畫做 Resampling (跟之前邏輯一樣) ---
        old_points = np.array(poly)
        dists = poly_distances[i]
        
        cum_dist = np.zeros(len(old_points))
        cum_dist[1:] = np.cumsum(dists)
        
        # 產生均勻分佈的距離
        new_dists = np.linspace(0, poly_lengths[i], count_for_this_stroke)
        
        new_xs = np.interp(new_dists, cum_dist, old_points[:, 0])
        new_ys = np.interp(new_dists, cum_dist, old_points[:, 1])
        
        stroke_points = np.column_stack((new_xs, new_ys))
        all_new_points.append(stroke_points)
        
    # C. 合併所有筆畫的點
    final_points = np.vstack(all_new_points)
    
    # --- 視覺化 ---
    if visualize:
        plt.figure(figsize=(6, 6))
        for poly in polygons:
            plt.plot(poly[:,0], poly[:,1], 'k--', alpha=0.3) # 原始輪廓
            
        plt.scatter(final_points[:,0], final_points[:,1], c='red', s=2) # 取樣點
        plt.axis('equal')
        plt.title(f"Math Symbol: {text}")
        plt.show()

    return final_points

# --- Main Execution Examples ---

# 範例 1: 積分符號 (LaTeX 語法)
# 注意：前面要加 r (raw string)，並且用 $ 包起來
latex_str = r"$\int$" 
points = text_to_cpp_data_multi_stroke(latex_str, visualize=True)
generate_cpp_header(latex_str, points, "SymbolIntegral")

# 範例 2: Summation
latex_str = r"$\sum$"
points = text_to_cpp_data_multi_stroke(latex_str, visualize=True)
generate_cpp_header(latex_str, points, "SymbolSum")

# 範例 3: Pi (測試多筆畫)
latex_str = r"$\pi$"
points = text_to_cpp_data_multi_stroke(latex_str, visualize=True)
generate_cpp_header(latex_str, points, "SymbolPi")

# 範例 4: 根號 (測試不連通)
latex_str = r"$\sqrt{i}$"
points = text_to_cpp_data_multi_stroke(latex_str, visualize=True)
generate_cpp_header(latex_str, points, "SymbolSqrt")
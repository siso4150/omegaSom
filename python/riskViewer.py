import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation

# マップのサイズ設定
MAP_ROW = 794
MAP_COL = 823
TOTAL_TIME = 24

# Min-Max正規化を行う関数（ゼロ除算防止付き）
def min_max_normalize(series):
    s_min = series.min()
    s_max = series.max()
    if s_max == s_min:
        return pd.Series(0, index=series.index)
    return (series - s_min) / (s_max - s_min)

# ==========================================
# 1. ベースマップと静的リスク（地形）の事前計算
# ==========================================
mesh_df = pd.read_csv('/home/sakai/cppfile/omegaSOM/csv/mesh_base.csv') 

# 静的データの正規化
buffer_norm = min_max_normalize(mesh_df['bufferRadius_max'])
dem_norm = min_max_normalize(mesh_df['dem_mean'])

# 静的リスクを合算して「ベースリスク」を作成（ループ外で1回だけ計算）
base_risk = buffer_norm + dem_norm

# プロットの初期設定
fig, ax = plt.subplots(figsize=(12, 8))
cbar = None

# ==========================================
# 2. アニメーションの更新関数（動的リスクの加算）
# ==========================================
def update(frame):
    global cbar
    ax.clear()
    
    # 対象時刻の気象データを読み込み（ヘッダーなし前提）
    weatherFile = f'/home/sakai/cppfile/omegaSOM/csv/weather_{frame}.csv'
    weatherDf = pd.read_csv(weatherFile)
    
    rainNorm = min_max_normalize(weatherDf['rain'])
    windspeedNorm = min_max_normalize(weatherDf['windspeed'])
    tempreNorm = min_max_normalize(weatherDf['tempre'])

    
    # 総合リスクスコアの算出（静的ベースリスク ＋ 動的気象リスFク）
    # ※全5要素を足し合わせているため、最大値は 5.0 になります
    total_risk = base_risk + rainNorm + windspeedNorm + tempreNorm
    
    # 1次元リストを2次元グリッドにマッピング
    grid = np.full((MAP_ROW + 1, MAP_COL + 1), np.nan) 
    grid[mesh_df['row_index'], mesh_df['col_index']] = total_risk
    
    # ヒートマップの描画
    # 最大値が5.0になるため、色の変化を見やすくするために vmax=4.0〜5.0 あたりに設定します
    im = ax.imshow(grid, cmap='jet', origin='upper', vmin=0, vmax=5.0) 
    
    if cbar is None:
            cbar = fig.colorbar(im, ax=ax)
            cbar.set_label('Total Risk Score')
        
    ax.set_title(f'Multi-Hazard Risk Map - Time: {frame:02d}:00')
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    
    return [im]

# アニメーションの生成と保存
print("アニメーションを生成中...")
ani = animation.FuncAnimation(fig, update, frames=TOTAL_TIME, blit=False)
output_path = 'risk_map_animation.mp4'
ani.save(output_path, fps=2, extra_args=['-vcodec', 'libx264'])
print(f"保存完了: {output_path}")
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation

mapRow = 794
mapCol = 823
totalTime = 24

def minMaxNormalize(series):
    sMin = series.min()
    sMax = series.max()
    if sMax == sMin:
        return pd.Series(0, index=series.index)
    return (series - sMin) / (sMax - sMin)

# ==========================================
# 1. ベースマップと静的リスクの事前計算
# ==========================================
meshDf = pd.read_csv('/home/sakai/cppfile/omegaSOM/csv/mesh_base.csv') 
bufferNorm = minMaxNormalize(meshDf['bufferRadius_max'])
# 標高が低い（浸水しやすい）ほどリスクを高くしたい場合は 1.0 - ... にする
demNorm = minMaxNormalize(meshDf['dem_mean']) 
baseRisk = bufferNorm + demNorm

fig, ax = plt.subplots(figsize=(10, 8))
cbar = None

# ==========================================
# 2. アニメーションの更新関数（雨リスクのみ加算）
# ==========================================
def update(frame):
    global cbar
    ax.clear()
    
    weatherFile = f'/home/sakai/cppfile/omegaSOM/csv/weather_{frame}.csv'
    weatherDf = pd.read_csv(weatherFile)
    
    # 動的データは雨（降水量）のみ正規化
    rainNorm = minMaxNormalize(weatherDf['rain'])
    windspeedNorm = minMaxNormalize(weatherDf['windspeed'])
    tempreNorm = minMaxNormalize(weatherDf['tempre'])
    
    # 総合リスクスコア（静的ベースリスク2.0 ＋ 雨リスク1.0）
    totalRisk = tempreNorm + rainNorm + windspeedNorm
    grid = np.full((mapRow + 1, mapCol + 1), np.nan) 
    grid[meshDf['row_index'], meshDf['col_index']] = totalRisk
    
    # 最大値が3.0になるため、vmax=3.0に変更。origin='upper'で地図の向きを合わせる
    im = ax.imshow(grid, cmap='jet', origin='upper', vmin=0, vmax=3.0) 
    
    # カラーバーは初回のみ生成
    if cbar is None:
        cbar = fig.colorbar(im, ax=ax)
        cbar.set_label('Total Risk Score (Terrain + Rain)')
        
    ax.set_title(f'DynamicRisk Map - Time: {frame:02d}:00')
    ax.set_xlabel('X Coordinate')
    ax.set_ylabel('Y Coordinate')
    
    # ※もしこれでもY軸の数字の増え方が現実の地図と逆転している場合は、下の1行のコメントアウトを外す
    # ax.invert_yaxis()
    
    return [im]

print("アニメーションを生成中...")
ani = animation.FuncAnimation(fig, update, frames=totalTime, blit=False)
outputPath = 'risk_map_dynamicRisk_sum.mp4'
ani.save(outputPath, fps=2, extra_args=['-vcodec', 'libx264'])
print(f"保存完了: {outputPath}")
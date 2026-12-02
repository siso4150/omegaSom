import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import copy
import os

# --- 設定 ---
csvDir = "/home/sakai/cppfile/som_csv/hamNormalizeQsplitSample"
routeDir = csvDir + "/route"
snapshotDir = csvDir + "/snapshot_color"
TOTAL_TIME = 24
ITER_NUM = 10
SCALE_MAX = 3.0 # 目盛りの最大値

os.makedirs(snapshotDir, exist_ok=True)

mapHeight = 794
mapWidth = 823
weightIdx = 2
isPossibleIdx = 3

def loadRoadData(filePath):
    dataType = np.dtype([
        ('x', 'i4'),
        ('y', 'i4'),
        ('riskSum', 'f4'),
        ('possible', 'i4')
    ])
    
    grid = np.full((mapHeight, mapWidth), np.nan)
    
    try:
        roadData = np.fromfile(filePath, dtype=dataType)
        validMask = (roadData['x'] >= 0) & (roadData['x'] < mapWidth) & \
                    (roadData['y'] >= 0) & (roadData['y'] < mapHeight)
        
        validData = roadData[validMask]
        xCoords = validData['x']
        yCoords = validData['y']
        riskSums = validData['riskSum']
        isPossibleFlags = validData['possible']
        
        finalVals = np.where(isPossibleFlags == 0, -1.0, riskSums)
        grid[yCoords, xCoords] = finalVals
        
    except Exception as e:
        print(f"Error loading {filePath}: {e}")
        return None
        
    return grid

def loadRouteData(filePath):
    dataType = np.dtype([
        ('x','i4'),
        ('y','i4')
    ])
    
    try:
        routeData = np.fromfile(filePath, dtype=dataType)
        xCoords = routeData['x']
        yCoords = routeData['y']
        return xCoords, yCoords
        
    except Exception as e:
        print(f"Error loading {filePath}: {e}")
        return None, None

def main():
    currentCmap = copy.copy(plt.cm.jet)
    currentCmap.set_bad(color='lightgray')
    currentCmap.set_under(color='black')

    # 図と軸の初期化（ループの外で1回だけ行います）
    fig, ax = plt.subplots(figsize=(12, 6))

    # --- 描画オブジェクトの初期化 ---
    dummyData = np.zeros((mapHeight, mapWidth))
    im = ax.imshow(dummyData, cmap=currentCmap, origin='upper', vmin=0, vmax=SCALE_MAX)
    plt.colorbar(im, label='Risk Weight')

    routeLine, = ax.plot([], [], color='purple', linestyle='--', linewidth=2, markersize=3, zorder=10, label='Route')
    startPoint, = ax.plot([], [], marker='o', color='lime', markersize=10, markeredgecolor='black', zorder=15, label='Start')
    goalPoint, = ax.plot([], [], marker='*', color='red', markersize=14, markeredgecolor='black', zorder=15, label='Goal')

    ax.legend(fontsize="xx-large")
    ax.set_xticks([])
    ax.set_yticks([])

    # --- 動画保存用の設定 ---
    videoFilePath = os.path.join(snapshotDir, "routeAnimation.mp4")
    fpsValue = 5
    videoWriter = animation.FFMpegWriter(fps=fpsValue)

    print(f"画像と動画の出力を開始します。出力先ディレクトリ: {snapshotDir}")

    # withブロックを使って、動画の書き込みプロセスを開始します
    # 動画はファイルサイズ削減のためdpi=100程度に設定しています
    with videoWriter.saving(fig, videoFilePath, dpi=100):
        
        for targetGen in range(ITER_NUM, ITER_NUM*TOTAL_TIME+1, ITER_NUM):
            targetNeuronFile = os.path.join(csvDir, f"neuron_gen_{targetGen:06d}.bin")
            routeIdx = targetGen // ITER_NUM
            targetRouteFile = os.path.join(routeDir, f"route_{routeIdx:06d}.bin")

            print(f"処理中: 世代 {targetGen} (時間ステップ {routeIdx}) ...")

            # マップデータのロードと更新
            roadData = loadRoadData(targetNeuronFile)
            if roadData is not None:
                im.set_data(roadData)
            else:
                print(f"  -> スキップ: マップデータが見つかりません ({targetNeuronFile})")
                continue

            # 経路データのロードと更新
            if os.path.exists(targetRouteFile):
                xCoords, yCoords = loadRouteData(targetRouteFile)
                if xCoords is not None and len(xCoords) > 0:
                    routeLine.set_data(xCoords, yCoords)
                    startPoint.set_data([xCoords[0]], [yCoords[0]])
                    goalPoint.set_data([xCoords[-1]], [yCoords[-1]])
            else:
                print(f"  -> 警告: 経路ファイルが見つかりません ({targetRouteFile})")
                routeLine.set_data([], [])
                startPoint.set_data([], [])
                goalPoint.set_data([], [])

            ax.set_title(f"Time Step: {routeIdx}")

            # 1. 静止画を保存 (論文用に高解像度 dpi=300 を維持)
            outputImagePath = os.path.join(snapshotDir, f"snapshot_gen_{targetGen:06d}.png")
            plt.savefig(outputImagePath, dpi=300, bbox_inches='tight')

            # 2. 動画の1フレームとして、現在の図の状態を書き込む
            videoWriter.grab_frame()

    # 全ての処理が終わったら図を閉じてメモリを解放
    plt.close(fig) 
    print(f"\nすべての処理が完了しました！")
    print(f"動画出力先: {videoFilePath}")

if __name__ == "__main__":
    main()
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import copy
import os

# --- 設定 ---
csvDir = "/home/sakai/cppfile/som_csv/hamBeta1.2"
routeDir = csvDir + "/route"
ITER_NUM = 100
TOTAL_TIME = 24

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
    dataType = np.dtype([('x','i4'), ('y','i4')])
    try:
        routeData = np.fromfile(filePath, dtype=dataType)
        xCoords = routeData['x']
        yCoords = routeData['y']
        return xCoords, yCoords
    except Exception as e:
        return None, None

def main():
    currentCmap = copy.copy(plt.cm.jet)
    currentCmap.set_bad(color='lightgray')
    currentCmap.set_under(color='black')

    fig, ax = plt.subplots(figsize=(12, 6))

    # --- 描画オブジェクトの初期化 ---
    dummyData = np.zeros((mapHeight, mapWidth))
    im = ax.imshow(dummyData, cmap=currentCmap, origin='upper', vmin=0, vmax=3.0)
    plt.colorbar(im, label='Risk Weight')

    routeLine, = ax.plot([], [], color='purple', linestyle='--', linewidth=2, markersize=3, zorder=10, label='Route')
    startPoint, = ax.plot([], [], marker='o', color='lime', markersize=10, markeredgecolor='black', zorder=15, label='Start')
    goalPoint, = ax.plot([], [], marker='*', color='red', markersize=14, markeredgecolor='black', zorder=15, label='Goal')
    
    ax.legend(fontsize="xx-large")
    ax.set_xticks([])
    ax.set_yticks([])

    # 再生する世代のリストを作成
    targetGens = list(range(ITER_NUM, ITER_NUM*TOTAL_TIME+1, ITER_NUM))

    # --- アニメーション更新用のコールバック関数 ---
    def update(targetGen):
        routeIdx = targetGen // ITER_NUM
        targetNeuronFile = os.path.join(csvDir, f"neuron_gen_{targetGen:06d}.bin")
        targetRouteFile = os.path.join(routeDir, f"route_{routeIdx:06d}.bin")

        print(f"描画更新中: 世代 {targetGen} (時間ステップ {routeIdx})")

        roadData = loadRoadData(targetNeuronFile)
        if roadData is not None:
            im.set_data(roadData)

        if os.path.exists(targetRouteFile):
            xCoords, yCoords = loadRouteData(targetRouteFile)
            if xCoords is not None and len(xCoords) > 0:
                routeLine.set_data(xCoords, yCoords)
                startPoint.set_data([xCoords[0]], [yCoords[0]])
                goalPoint.set_data([xCoords[-1]], [yCoords[-1]])
        else:
            routeLine.set_data([], [])
            startPoint.set_data([], [])
            goalPoint.set_data([], [])

        ax.set_title(f"Time Step: {routeIdx}")
        
        # FuncAnimationの仕様により、更新したオブジェクトをタプルで返す
        return im, routeLine, startPoint, goalPoint

    # 悪いところの回避：必ず変数 ani に代入する
    # interval はフレーム間の待機時間（ミリ秒）です。再生速度はここを変えて調整します。
    ani = animation.FuncAnimation(fig, update, frames=targetGens, interval=200, blit=False, repeat=False)

    # 保存ファイル名と動画のライター設定
    outputFileName = routeDir + "/routeAnimation.mp4"
    
    print(f"動画を保存しています: {outputFileName} ...")
    
    # interval=200 (0.2秒間隔) と同じ速度にするため、fps=5 (1秒間に5フレーム) を指定します
    ani.save(outputFileName, writer="ffmpeg", fps=5)
    
    print("動画の保存が完了しました。")
    plt.close() # メモリ解放のために図を閉じます

if __name__ == "__main__":
    main()
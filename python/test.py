import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import copy
import os

# --- 設定 ---
#csvDir = "/home/sakai/cppfile/som_csv/hamNormalizeQsplitSample"
csvDir =  "/home/sakai/cppfile/som_csv/hamAddHazardgen30"
iterNum = 30
totalTime = 24
scaleMax = 3.0  # カラーバーの最大値

mapHeight = 794
mapWidth = 823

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

def main():
    currentCmap = copy.copy(plt.cm.jet)
    currentCmap.set_bad(color='lightgray')
    currentCmap.set_under(color='black')

    fig, ax = plt.subplots(figsize=(12, 6))

    # --- 描画オブジェクトの初期化 ---
    dummyData = np.zeros((mapHeight, mapWidth))
    im = ax.imshow(dummyData, cmap=currentCmap, origin='upper', vmin=0, vmax=scaleMax)
    plt.colorbar(im, label='Risk Weight')

    ax.set_xticks([])
    ax.set_yticks([])

    # 再生する世代のリストを作成
    targetGens = list(range(iterNum, iterNum * totalTime + 1, iterNum))

    # --- アニメーション更新用のコールバック関数 ---
    def update(targetGen):
        timeStep = targetGen // iterNum
        targetNeuronFile = os.path.join(csvDir, f"neuron_gen_{targetGen:06d}.bin")

        print(f"描画更新中: 世代 {targetGen} (時間ステップ {timeStep})")

        roadData = loadRoadData(targetNeuronFile)
        if roadData is not None:
            im.set_data(roadData)

        ax.set_title(f"Time Step: {timeStep}")

        return (im,)

    ani = animation.FuncAnimation(fig, update, frames=targetGens, interval=200, blit=False, repeat=False)

    print("ウィンドウを開いて再生を開始します...")
    plt.show()

if __name__ == "__main__":
    main()
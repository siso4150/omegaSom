import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import matplotlib.patheffects as pathEffects
import copy
import os

# --- 設定 ---
csvDir = "/home/sakai/cppfile/som_csv/acoChange"
routeDir = csvDir + "/route/"
executedCsvPath = os.path.join(csvDir, routeDir + "executed_route.csv")
snapshotDir = os.path.join(csvDir, "snapshots")

# 各時刻の計画経路スナップショットCSVがある場合の名前フォーマット（無ければ自動スキップ）
planCsvFormat = os.path.join(csvDir, "route_t{hazardTime}.csv")

iterNum = 20
totalTime = 24
scaleMax = 3.0  # カラーバーの最大値

mapHeight = 794
mapWidth = 823

# executed_route.csv の hazardTime 列が 0 始まりなら True、1 始まりなら False
isZeroBasedHazardTime = False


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
    os.makedirs(snapshotDir, exist_ok=True)

    # 確定軌跡 CSV の読み込み
    if not os.path.exists(executedCsvPath):
        print(f"Error: 確定軌跡CSVが見つかりません: {executedCsvPath}")
        return
    execDf = pd.read_csv(executedCsvPath)

    # 実際に進んだ最大 hazardTime までに絞る
    maxHazardTime = int(execDf['hazardTime'].max())
    actualSteps = maxHazardTime + 1 if isZeroBasedHazardTime else maxHazardTime
    playSteps = min(totalTime, actualSteps)

    currentCmap = copy.copy(plt.cm.jet)
    currentCmap.set_bad(color='lightgray')
    currentCmap.set_under(color='black')

    fig, ax = plt.subplots(figsize=(12, 7))

    # --- 描画オブジェクトの初期化 ---
    dummyData = np.zeros((mapHeight, mapWidth))
    im = ax.imshow(dummyData, cmap=currentCmap, origin='upper', vmin=0, vmax=scaleMax)
    plt.colorbar(im, ax=ax, label='Risk Weight')

    # 1. 計画経路（未来の予測ルート：シアン破線）
    planLine, = ax.plot([], [], linestyle='--', color='cyan', linewidth=1.5, alpha=0.85, label='Planned Route')

    # 2. 走行済みの確定軌跡（白線＋黒縁取り）
    execLine, = ax.plot([], [], linestyle='-', color='white', linewidth=2.5, label='Executed Trajectory')
    execLine.set_path_effects([
        pathEffects.Stroke(linewidth=4.2, foreground='black'),
        pathEffects.Normal()
    ])

    # 3. 各ホライズン切り替わり地点（リプランニング地点）
    horizonScatter = ax.scatter([], [], c='yellow', edgecolors='black', s=45, zorder=5, label='Horizon Switch')

    # 4. スタート・ゴール・現在地マーカー
    startPoint = execDf.iloc[0]
    goalPoint = execDf.iloc[-1]
    ax.scatter([startPoint['x']], [startPoint['y']], c='lime', edgecolors='black', s=90, marker='o', zorder=6, label='Start')
    ax.scatter([goalPoint['x']], [goalPoint['y']], c='magenta', edgecolors='black', s=110, marker='D', zorder=6, label='Goal')
    currentScatter = ax.scatter([], [], c='red', edgecolors='white', s=150, marker='*', zorder=7, label='Current Pos')

    ax.set_xticks([])
    ax.set_yticks([])
    ax.legend(loc='upper right', framealpha=0.85)

    targetGens = [iterNum * (i + 1) for i in range(playSteps)]

    def update(targetGen):
        rawStep = targetGen // iterNum  # 1, 2, 3...
        csvHazardTime = (rawStep - 1) if isZeroBasedHazardTime else rawStep

        targetNeuronFile = os.path.join(csvDir, f"neuron_gen_{targetGen:06d}.bin")
        roadData = loadRoadData(targetNeuronFile)
        if roadData is not None:
            im.set_data(roadData)

        # このハザード時刻までに確定した軌跡を抽出
        subDf = execDf[execDf['hazardTime'] <= csvHazardTime]
        if not subDf.empty:
            execLine.set_data(subDf['x'].values, subDf['y'].values)

            # 現在位置（この時刻の到達点）
            currRow = subDf.iloc[-1]
            currentScatter.set_offsets([[currRow['x'], currRow['y']]])

            # ホライズン切り替わり地点（hazardTime が変化した最初の行）
            switchDf = subDf.drop_duplicates(subset=['hazardTime'], keep='first')
            horizonScatter.set_offsets(switchDf[['x', 'y']].values)

        # その時刻の計画経路スナップショットCSVがあれば重ねる
        planFile = planCsvFormat.format(hazardTime=csvHazardTime)
        if os.path.exists(planFile):
            planDf = pd.read_csv(planFile)
            planLine.set_data(planDf['x'].values, planDf['y'].values)
        else:
            planLine.set_data([], [])

        ax.set_title(f"Hazard Time: T = {csvHazardTime} (SOM Gen: {targetGen})")

        # PNG スナップショットを自動保存
        snapPath = os.path.join(snapshotDir, f"snapshot_t{csvHazardTime:02d}.png")
        fig.savefig(snapPath, dpi=150, bbox_inches='tight')
        print(f"スナップショット保存完了: {snapPath}")

        return (im, execLine, planLine, horizonScatter, currentScatter)

    ani = animation.FuncAnimation(fig, update, frames=targetGens, interval=500, blit=False, repeat=False)

    print("ウィンドウを開いて再生＆スナップショット保存を開始します...")
    plt.show()


if __name__ == "__main__":
    main()
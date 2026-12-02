import numpy as np
import matplotlib.pyplot as plt

TOTAL_TIME = 24

# 読み込むバイナリファイルのパス
binfile = '/home/sakai/cppfile/som_csv/hamNormalizeRiskphr0.2/result/'
binFilePath = binfile + 'param.bin'
outputImage = 'hamNormalizeRiskphr0.2'

# C++の構造体と一致するデータ型（dtype）を定義
# int32_t -> np.int32, float -> np.float32
structType = np.dtype([
    ('time', np.int32),
    ('minDist', np.int32),
    ('minRisk', np.float32),
    ('minCost', np.float32)
])

# バイナリファイルを一括読み込み
binaryData = np.fromfile(binFilePath, dtype=structType)

# timeが1から24のデータを抽出
filteredData = binaryData[(binaryData['time'] >= 0) & (binaryData['time'] <= TOTAL_TIME)]

# プロット用の配列へ分離
timeData = filteredData['time'] + 1
minDistData = filteredData['minDist']
minRiskData = filteredData['minRisk']

# 描画処理（既存コードから変更なし）
fig, ax1 = plt.subplots(figsize=(10, 2.5))

# 1つ目のY軸 (minDist)
colorMinDist = 'tab:blue'
ax1.set_xlabel('time')
ax1.set_ylabel('Dist', color=colorMinDist)
line1 = ax1.plot(timeData, minDistData, color=colorMinDist, marker='o', label='Dist')
ax1.tick_params(axis='y', labelcolor=colorMinDist)
ax1.set_xticks(range(1, 25))
ax1.set_xlim(1, 24)

# 2つ目のY軸 (minRisk)
ax2 = ax1.twinx()
colorMinRisk = 'tab:orange'
ax2.set_ylabel('Risk', color=colorMinRisk)
line2 = ax2.plot(timeData, minRiskData, color=colorMinRisk, marker='x', label='Risk')
ax2.tick_params(axis='y', labelcolor=colorMinRisk)

# 凡例をまとめる
lines = line1 + line2
labels = [l.get_label() for l in lines]
ax1.legend(lines, labels, loc='upper left')

ax1.grid(True)

outputImageName = binfile + outputImage + '.pdf'
plt.savefig(outputImageName, format="pdf", bbox_inches='tight', pad_inches=0.1)
plt.close()
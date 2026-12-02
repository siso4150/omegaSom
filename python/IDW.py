import pandas as pd
import numpy as np
from pyproj import Transformer
from scipy.spatial.distance import cdist


#緯度経度→xy座標の変換
coordTransformer = Transformer.from_crs(
    "EPSG:4326","EPSG:6676",always_xy=True
)

#気象台の座標
observatory = {
    'toyonaka':{'lon': 135.263, 'lat': 34.47},
    'osaka' : {'lon': 135.311, 'lat': 34.409},
    'kobe': {'lon': 135.127, 'lat': 34.418},
    'sanda': {'lon': 135.127, 'lat': 34.537},
    'kumatori': {'lon': 135.21, 'lat': 34.231}
}

meterObservatoryData = {}
for stationName, coordinates in observatory.items():
    # 辞書から経度(lon)と緯度(lat)を取得して変換
    meterX, meterY = coordTransformer.transform(
        coordinates["lon"], coordinates["lat"]
    )
    # メートル単位の座標を新しい辞書に格納
    meterObservatoryData[stationName] = {"meterX": meterX, "meterY": meterY}
    
observatoryDf = pd.DataFrame(meterObservatoryData).T

#メッシュデータの読み込み
mesh = pd.read_csv("kobe_mesh.csv")
#メッシュの緯度経度をxyに変換して、追加
meterX,meterY = coordTransformer.transform(mesh['lon'].values,mesh['lat'].values)
mesh["meterX"] = meterX
mesh["meterY"] = meterY

#観測所の座標情報(x,y)だけ取り出す
obCoord = observatoryDf[["meterX","meterY"]].values
#メッシュも
meshCoord = mesh[["meterX","meterY"]].values

#距離行列(di)を計算（推定点数,観測所数)の形
distanceMatrix = cdist(meshCoord,obCoord,"euclidean")

#距離が観測所と全く一緒のとき、微小値に置き換える
distanceMatrix = np.maximum(distanceMatrix, 1e-10)

#重み行列(wi)を計算
p = 1.0 #べき乗値＃
weightMatrix = 1.0 / (distanceMatrix**p)

weightSum = np.sum(weightMatrix, axis=1, keepdims=True)

# ゼロ除算（0.0 / 0.0）の原因を検知して回避
zeroSumMask = (weightSum == 0)
if zeroSumMask.any():
    badCount = np.sum(zeroSumMask)
    print(f"警告: 座標が不正（距離が無限大）なメッシュ点が {badCount} 個見つかりました。ゼロ除算を回避します。")
    # 分母を1.0にして 0.0 / 1.0 = 0.0 にすることで警告を消す
    weightSum[zeroSumMask] = 1.0

# 正規化
normalizedWeights = weightMatrix / weightSum


normalizedWeights = weightMatrix / np.sum(weightMatrix, axis=1, keepdims=True)

#天候データを読み込み
precipitationDf = pd.read_csv("rain.csv")  # 降水量
windDf = pd.read_csv("windSpeed.csv")  # 風速
temperatureDf = pd.read_csv("temperature.csv")  # 気温


# #静的データを出力　既存のものから、必要なものだけ
staticColumns = ["bufferRadius_max","col_index","row_index","dem_mean"]
mesh_base = mesh[staticColumns]
mesh_base.to_csv("mesh_base.csv", index=False)
print("mesh_base.csv を出力しました。")

totalTimeSteps = len(windDf)

for timeIdx in range(totalTimeSteps):

    # 行番号（timeIdx）を直接指定して、該当する時間のデータを1行ずつ取得
    rainRow = precipitationDf.iloc[timeIdx]
    windRow = windDf.iloc[timeIdx]
    tempRow = temperatureDf.iloc[timeIdx]

    # [豊中〜熊取] の順番で観測値の配列を作成
    rainValues = np.array([rainRow["toyonaka"], rainRow["osaka"], rainRow["kobe"],rainRow["sanda"],rainRow["kumatori"]])
    windValues = np.array([windRow["toyonaka"], windRow["osaka"], windRow["kobe"],windRow["sanda"],windRow["kumatori"]])
    tempValues = np.array([tempRow["toyonaka"], tempRow["osaka"], tempRow["kobe"],tempRow["sanda"],tempRow["kumatori"]])

    # 100万点の一括IDW補間計算（行列とベクトルの内積）
    interpolatedRain = np.dot(normalizedWeights, rainValues)
    interpolatedWind = np.dot(normalizedWeights, windValues)
    interpolatedTemp = np.dot(normalizedWeights, tempValues)

    # C++側が最速で読み込める「3列だけ」のDataFrameを作成
    currentWeatherData = pd.DataFrame(
        {
            "rain": interpolatedRain,
            "windspeed": interpolatedWind,
            "tempre": interpolatedTemp,
        }
    )

    # ファイル名にインデックス（weather_0.csv, weather_1.csv...）を付与して保存
    outputFileName = f"weather_{timeIdx}.csv"
    currentWeatherData.to_csv(outputFileName, index=False)
    print(f"{outputFileName} を出力しました。")

print("すべてのCSV出力が完了しました。")

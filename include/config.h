#pragma once

#include "json.hpp"

using namespace std;

//ACOのコンフィグ
struct AcoConfig{
    int antNum;
    double acoGenNum;
    double acoPhrWeight;
    double acoAlpha;
    double acoBeta;
    double evaRate;
    double phrMax;
    double phrMin;
    double penaltyGamma;
    double lambda;
    double epsilonE;
    double epsilonR;


};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(AcoConfig,
    antNum,
    acoGenNum,
    acoPhrWeight,
    acoAlpha,
    acoBeta,
    evaRate,
    phrMax,
    phrMin)

//共通＋SOMのコンフィグ
struct config{
    int dimensionNum;
    int staticDimensionNum;
    int dynamicDimensionNum;
    int totalTime;
    int mapRow;
    int mapCol;

    double somInitAlpha;
    double somFinAlpha;

    double somInitNbRadius;
    double somFinNbRadius;

    int somIterNum;
    int somIterMax;

    int somWindowSize;

    double somBeta;

    string csvDirPath;
    string binOutputPath;
    string binOutputRoutePath;
    string binOutputParamPath;
    string outputROCpath;

    int startX;
    int startY;
    int goalX;
    int goalY;

    int somSeed;

    int trainMode;

    int batchSize;
    int semiBatchSeed;

    double cellSizeMeter; //セルのサイズ[m]
    double mapUpdateIntervalHour; //ハザード時間間隔[h]
    double vehicleSpeedkmh; //車両速度[km/h]

    double getMapUpdateIntarvalSec()const{return mapUpdateIntervalHour * 3600.0;}; //ハザード時を秒数にして返す
    double getVehicleSpeedMs()const{return (vehicleSpeedkmh * 1000) / 3600.0;}; //車両の秒速を出す


    AcoConfig acoCfg;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(config,
    dimensionNum,
    staticDimensionNum,
    dynamicDimensionNum,
    totalTime,
    mapRow,
    mapCol,
    somInitAlpha,
    somFinAlpha,
    somInitNbRadius,
    somFinNbRadius,
    somIterNum,
    somIterMax,
    somWindowSize,
    somBeta,
    csvDirPath,
    binOutputPath,
    binOutputRoutePath,
    binOutputParamPath,
    outputROCpath,
    startX,
    startY,
    goalX,
    goalY,
    somSeed,
    trainMode,
    batchSize,
    semiBatchSeed,
    cellSizeMeter,
    mapUpdateIntervalHour,
    vehicleSpeedkmh,
    acoCfg)



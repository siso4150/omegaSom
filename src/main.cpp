#include "config.h"
#include "disasterMap.h"
#include "omegaSom.h"
#include "json.hpp"
#include "colony.h"
#include "HazardManager.h"

#include <fstream>
#include <iostream>
#include <filesystem>

#define DEBUG

enum TrainMode {
    TRAIN_BATCH = 0,
    TRAIN_ONLINE = 1,
    TRAIN_SEMI_BATCH = 2
};


using namespace std;
using json = nlohmann::json;

int main(int argc, char* argv[]){

    
    
    string config_file = "/home/sakai/cppfile/omegaSOM/configs/acoChange.json";
    if(argc >= 2){//コマンドラインにjsonが指定されている時
        config_file = argv[1];
    }

    //ファイルの読み込み
    ifstream f(config_file);
    if (!f.is_open()) {
        cerr << "Error: Failed to open " << config_file << "\n";
        return 1;
    }

    cout << config_file << "読み込み" << "\n";

    json data = json::parse(f);
    config cfg = data.get<config>(); //構造体へ代入(Bconfig.hppでマクロ使用)

    //フォルダ作成
    std::filesystem::create_directories(cfg.binOutputPath);
    std::filesystem::create_directories(cfg.binOutputRoutePath);
    std::filesystem::create_directories(cfg.binOutputParamPath);

    DisasterMap dMap(cfg);
    cout << "csvデータの読み込み中" << "\n";
    dMap.loadFromCsv("/home/sakai/cppfile/omegaSOM/csv/mesh_base.csv");
    dMap.loadDynamicData();

    cout << "csvの読み込み終了" << "\n";

    OmegaSom som(cfg,dMap.getDisasterMap());

    Colony colony(cfg,som.getSomMap());
    
    //HazardManager hazardManager(cfg,&som,&colony);

    cout << "初期化終了" << "\n";

    // int csvCnt = 1;
    // for(int time = 1; time <= cfg.somIterMax; time++){

    //     #ifdef DEBUG
    //         cout << "som :  "<< time << "世代目\n";
    //     #endif // DEBUG

    //     if(cfg.trainMode == 0){//Modeが0ならバッチ、1ならオンライン、2ならセミバッチ
    //         som.batchLearn(time);
    //     }else if(cfg.trainMode == 1){
    //         som.onlineLearn(time);
    //     }else if(cfg.trainMode == 2){
    //         som.semiBatchLearn(time);
    //     }
        
    //     som.saveNeuronState(time);
        
    //     if(time % cfg.somIterNum == 0 && csvCnt < cfg.totalTime){

    //         colony.run();

    //         //som.saveROCparam(time);
            
    //         //マップの更新
    //         cout << "マップの更新:";
    //         dMap.updateData(csvCnt);
    //         som.calcDataVariance();
    //         csvCnt++;

    //         som.resetLocalIter();
    //         //som.resetOmega();
    //         //塞ぐ
    //         //hazardManager.randomRoadClose();
    //         som.resetOmega();

            
    //     }
    // }
    // colony.run();
    // //colony.resultParam();

    cout << "全ての処理が終了" << "\n";

    bool isRachedGoal = false;
    int somTotalIter = 0;

    for(int timeStep = 0; timeStep < cfg.totalTime; ++timeStep){//ハザード時間ループ
        

        for(int iter = 0; iter < cfg.somIterNum; ++iter){//ハザード時間TでのSOMの学習
            ++somTotalIter;

            switch(cfg.trainMode){
                case TRAIN_BATCH:      som.batchLearn(somTotalIter);     break;
                case TRAIN_ONLINE:     som.onlineLearn(somTotalIter);    break;
                case TRAIN_SEMI_BATCH: som.semiBatchLearn(somTotalIter); break;
            }
            som.saveNeuronState(somTotalIter);
        }

        //ACOの探索とRH前進
        if(colony.run(timeStep+1)){
            isRachedGoal = true;
            cout << "ゴール到達(ハザード時刻T = " << timeStep << ")\n";
            break;
        }

        //マップの更新
        if (timeStep + 1 < cfg.totalTime) {
            dMap.updateData(timeStep + 1);
            som.calcDataVariance();
            som.resetLocalIter();
            som.resetOmega();

            //マップの局所的な変化
            //hazardManager.randomRoadClose();
        }
        
    }

    if (!isRachedGoal) {
        std::cout << "時間上限内にゴールへ到達できませんでした\n";
    }

    colony.outputExecutedTrajectory();

    cout << "全ての処理が終了" << "\n";

}
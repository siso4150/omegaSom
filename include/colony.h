#pragma once

#include "config.h"
#include "omegaSom.h"
#include "ant.h"

#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <queue>

using namespace std;

struct saveParam{//各指標の出力用構造体
    int32_t time;
    int32_t minDist;
    float minRisk;
    float minCost;
};

struct saveCoord{//経路の出力用構造体
    int32_t x;
    int32_t y;
};

class Colony{

private:
    const config* cfgPtr;
    vector<Neuron>* mapPtr;

    vector<Ant> ants;
    
    vector<vector<int>> neuronIdxTable; //一次元のsomニューロン情報を二次元のマップに移す

    int Q;
    double QDist; //それぞれの指標のQ値を追加
    double QRisk;

    int minDist;
    double minRisk;
    double minCost;
    vector<Coord> bestRoute;

    double maxToGoal;
    double minToGoal;

    // vector<vector<bool>> isAlreadyAdd;

    //--12/09追加--
    
    double dbase; //フェロモン操作時に使用する基準距離
    double rbase; //基準リスク

    double eLimit; //許容限界
    double ePrev;  //前時刻から受け継ぐ累積リスク

    int curStart_x; //現在の時刻のスタートx座標
    int curStart_y; //現在の時刻のスタートy座標

    //--12/09追加--



    vector<vector<Coord>> bestRouteHistery;

    vector<vector<double>> result;

    int runCnt;

    inline static const int dX[] = {0, 1, 1, 1, 0, -1, -1, -1};
    inline static const int dY[] = {-1, -1, 0, 1, 1, 1, 0, -1};
    
    //移動距離　直進1,斜めルート2
    inline static const double dt[8] = {
        1.0,sqrt(2.0),1.0,sqrt(2.0),1.0,sqrt(2.0),1.0,sqrt(2.0)
    };

public:
    Colony(const config&,vector<Neuron>&);

    void run();
    void updatePhr();
    void updateSolution(int);

    void terminateRun();

    double normalize(double x,double xmin,double xmax){return (x-xmin) / (xmax-xmin);};

    void outputRoute();

    void resultParam();

    const vector<vector<int>>& getNeuronIdxTable() const{
        return neuronIdxTable;
    }

    void setNeuronIdxTable(int y, int x, int val){
        neuronIdxTable[y][x] = val;
    }

    void initNeuronAcoData();
    void updateNeuronHeuristic(); //ヒューリスティック値のリスク値部分の更新

    void initBaselines(int,int); //基準系の初期化 
    void updateBaselines(int,int); //基準系の更新　時刻が経過するときに呼び出す
    vector<Coord> runDijkstra(int,int,const vector<Neuron>&, const vector<vector<int>>&,bool); //基準経路の計算　スタート座標,距離かリスク優先を入力　経路を返却


    void evaluateAnts(); //アントの評価
    double evaluateSimpleRisk(vector<Coord>&); //累積リスクなし
    double evaluateComplexRisk(const vector<Coord>&); //累積リスクあり
    double calcCellRisk(const vector<Neuron>&,const vector<vector<int>>&,int,int);

    double evaluateDist(const vector<Coord>&)const;


    //ePrev引き継ぎ・NDソート関連
    bool dominate(const Ant&, const Ant&)const;
    void makeParetoFront();

    const Ant& selectExectionAnt();//引き継ぎアント選択
    void advanceHorizon(); //後退ホライゾン処理

    void nonDominateSort();
    void calcCrowdingDistance(const vector<size_t>&);

};
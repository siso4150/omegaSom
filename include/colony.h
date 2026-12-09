#pragma once

#include "config.h"
#include "omegaSom.h"
#include "ant.h"

#include <vector>
#include <string>
#include <fstream>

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
    double ePrev;  //前時刻から受け継いだ累積リスク

    //--12/09追加--



    vector<vector<Coord>> bestRouteHistery;

    vector<vector<double>> result;

    int runCnt;

    inline static const int dX[] = {0, 1, 1, 1, 0, -1, -1, -1};
    inline static const int dY[] = {-1, -1, 0, 1, 1, 1, 0, -1};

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

};
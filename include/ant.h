#pragma once

#include "config.h"
#include "omegaSom.h"

using namespace std;

struct Coord{
    int x;
    int y;
    int d;
};



class Ant{
private:
    vector<Coord> route;
    vector<double> pVec;

    int dist;
    double risk;
    int stepCnt;

    //12月追加
    double rawDist;
    double rawRisk;
    double normDist;
    double normRisk;

    Coord cur;

    inline static const int dX[] = {0, 1, 1, 1, 0, -1, -1, -1};
    inline static const int dY[] = {-1, -1, 0, 1, 1, 1, 0, -1};

    mt19937_64 randomGen;

    vector<vector<int>> visit;
    vector<vector<int>> pathIdx;
    
    int paretoRank = 0; //パレートランク
    double crowdingDist = 0.0; //混雑距離


public:

    Ant(const config&, int seed);
    void initAnt();
    void search(const config&, const vector<Neuron>&, const vector<vector<int>>&,int,int);

    void calcProb(const config& cfgRef,const vector<Neuron>&, const vector<vector<int>>&);
    int dirSelect();
    void restart(int,int);

    void calcRisk(const config& cfgRef, const vector<Neuron>& mapRef,const vector<vector<int>>& tableRef);

    int getDist() const{return dist;};
    double getRisk()const{return risk;};
    const vector<Coord>& getRoute()const{return route;}; 
    const vector<vector<int>>& getVisit()const{return visit;};

    void setMetrics(double rawDist,double rawRisk,double normDist,double normRisk){
        this->rawDist = rawDist;
        this->rawRisk = rawRisk;
        this->normDist = normDist;
        this->normRisk = normRisk;
    }
    
    double getNormDist()const{return normDist;};
    double getNormRisk()const{return normRisk;};

    //NDソート用アクセサ
    void setParetoRank(int rank) { paretoRank = rank; }
    int getParetoRank() const { return paretoRank; }

    void setCrowdingDist(double dist) { crowdingDist = dist; }
    double getCrowdingDist() const { return crowdingDist; }

    
    
};


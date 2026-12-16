#include "colony.h"
#include "acoData.h"

#define DEBUG


Colony::Colony(const config& cfg, vector<Neuron>& map): cfgPtr(&cfg),mapPtr(&map){

    minDist = 1e9;
    minRisk = 1e9;
    minCost = 1e9;

    maxToGoal = -1;
    minToGoal = 1e9;

    Q = 1e9;
    QDist = 1e9;
    QRisk = 1e9;

    runCnt = 1;
    
    //table初期化
    neuronIdxTable.assign(cfgPtr->mapRow+1, vector<int>(cfgPtr->mapCol+1, -1));
    //二次元配列に一次元配列のインデックスを書き込む
    for(int i = 0; i < mapPtr->size();i++){

        int targetX = mapPtr->at(i).x;
        int targetY = mapPtr->at(i).y;

        if (targetX < 0 || targetX > cfgPtr->mapCol || targetY < 0 || targetY > cfgPtr->mapRow) {
            std::cerr << "Invalid coord at i=" << i
                        << " x=" << targetX << " y=" << targetY << std::endl;
            continue; // 確認のため一旦スキップ
        }

        neuronIdxTable.at(targetY).at(targetX) = i;

        mapPtr->at(i).acoData = make_unique<AcoData>();
        mapPtr->at(i).acoData->riskPhr.resize(8,1.0);
        mapPtr->at(i).acoData->distPhr.resize(8,1.0);
        mapPtr->at(i).acoData->heurisitc.resize(8,1.0);
        
    }

    random_device rd;
    unsigned int baseSeed = rd();

    curStart_x = cfgPtr->startX;
    curStart_y = cfgPtr->startY;
    executedTrajectory.clear();
    executedTrajectory.push_back({curStart_x,curStart_y});

    //アントの初期化
    for(int i = 0; i < cfgPtr->acoCfg.antNum; i++){
        ants.push_back(Ant(*cfgPtr,baseSeed + i));
    }

    
    initBaselines(); //基準系の初期化　Elimitも初期化
    initNeuronAcoData();//ヒューリスティック値を初期化

}

bool Colony::run(int T){

    updateBaselines(); //基準系の更新
    updateNeuronHeuristic(); //ヒューリスティック値のリスク値更新

    for(int gen = 0; gen < cfgPtr->acoCfg.acoGenNum; gen++){
        
        // if(gen % 10 == 0){
        //     cout << "aco : "<< gen+1 << "世代目\n";
        // }
        
        #pragma omp parallel for
        for(size_t i = 0; i < ants.size(); i++){
            ants[i].search(*cfgPtr,*mapPtr,neuronIdxTable,curStart_x,curStart_y);
        }

        //updateSolution(gen);
        evaluateAnts();
        updatePhr();
    }

    //引き継ぎ・ホライゾン前進
    makeParetoFront();
    const Ant& inheritAnt = selectInheritAnt();
    bool isReach = advanceHorizon(inheritAnt.getRoute(),T);

    //その時刻でのパレート最適経路を出力
    bestRoute.clear();
    bestRoute = inheritAnt.getRoute();
    outputRoute(T);

    #ifdef DEBUG
    std::cout << "[Debug] InheritAnt | rawDist=" << inheritAnt.getDist()
        << " | rawRisk=" << inheritAnt.getRisk()
        << " | normDist=" << inheritAnt.getNormDist()
        << " | normRisk=" << inheritAnt.getNormRisk()
        << " | \n";
    #endif

    terminateRun();

    return isReach; //RH制御でゴールに到達したらtrue,そうでなければfalse
    
}

void Colony::updatePhr(){
    
    //フェロモンの蒸発
    double rate = ((double)1 - cfgPtr->acoCfg.evaRate);
    for(auto& neuron : *mapPtr){
        if(!neuron.acoData)continue;
        for (size_t j = 0; j < neuron.acoData->distPhr.size(); ++j) {
            int X = neuron.x + dX[j];
            int Y = neuron.y + dY[j];

            //範囲外かつ、道がある方向にのみ蒸発処理
            if(!(X >= 0 && Y >= 0 && X < cfgPtr->mapCol && Y < cfgPtr->mapRow)){
                continue;
            }
            if(neuronIdxTable[Y][X] >= 0){
                neuron.acoData->distPhr[j] = max(neuron.acoData->distPhr[j]*rate,cfgPtr->acoCfg.phrMin);
                neuron.acoData->riskPhr[j] = max(neuron.acoData->riskPhr[j]*rate,cfgPtr->acoCfg.phrMin);
            }
        }
    }

    //Q値の更新
    if (minCost > 0) {
        Q = minCost;
        QDist = minDist;
        QRisk = minRisk;
    }

    //フェロモンの加算
    for(auto& ant: ants){
        //if(ant.getDist() != minDist)continue; //一番いいやつだけ加算させる
        double distAdd = 1 / ant.getNormDist();
        double riskAdd = 1 / ant.getNormRisk();

        vector<vector<int>> visitRef = ant.getVisit();
        
        //加算済みかどうかをチェックする
        // for(size_t i = 0; i < isAlreadyAdd.size(); i++){
        //     fill(isAlreadyAdd[i].begin(),isAlreadyAdd[i].end(),false);
        // }
        
        for(const Coord& coord : ant.getRoute()){
            if(coord.d == -1)break;

            //一度通った所は加算しない
            // if(isAlreadyAdd[coord.y][coord.x] == false){

                int neuronIdx = neuronIdxTable[coord.y][coord.x];
                int visitNum = visitRef[coord.y][coord.x];

                //最大値を設定
                mapPtr->at(neuronIdx).acoData->distPhr[coord.d] = min(cfgPtr->acoCfg.phrMax,mapPtr->at(neuronIdx).acoData->distPhr[coord.d] + (distAdd));
                mapPtr->at(neuronIdx).acoData->riskPhr[coord.d] = min(cfgPtr->acoCfg.phrMax,mapPtr->at(neuronIdx).acoData->riskPhr[coord.d] + (riskAdd));

                // isAlreadyAdd[coord.y][coord.x] = true;
            //}
        }
    }
}

void Colony::updateSolution(int time){
    for(const auto& ant : ants){
        double cost = ant.getDist() + ant.getRisk();
        
        if(minCost > cost){
            minDist = ant.getDist();
            minRisk = ant.getRisk();
            minCost = cost;

            bestRoute.clear();
            for(const auto& coord : ant.getRoute()){
                bestRoute.push_back(coord);
            }
        }
    }
    if(time % 10 == 0){
        cout << "現在までの最適解 距離:" << minDist << " リスク:" << minRisk << " コスト:" << minCost << "\n";
    }
}

void Colony::terminateRun(){
    //cout << "このマップでの最適解 距離:" << minDist << " リスク:" << minRisk << " コスト:" << minCost << "\n";
    //各種数値を出力
    result.push_back({(double)minDist,(double)minRisk,(double)minCost});
    
    bestRouteHistery.push_back(bestRoute);
    bestRoute.clear();
    minDist = 1e9;
    minRisk = 1e9;
    minCost = 1e9;


    //時刻ごとの探索が終わった後、フェロモンを蒸発させる？
    double rate = 0.5;
    for(auto& neuron : *mapPtr){
        if(!neuron.acoData)continue;
        for (size_t j = 0; j < neuron.acoData->distPhr.size(); ++j) {
            int X = neuron.x + dX[j];
            int Y = neuron.y + dY[j];

            //範囲外かつ、道がある方向にのみ蒸発処理
            if(!(X >= 0 && Y >= 0 && X < cfgPtr->mapCol && Y < cfgPtr->mapRow)){
                continue;
            }
            if(neuronIdxTable[Y][X] >= 0){
                neuron.acoData->distPhr[j] = max(neuron.acoData->distPhr[j]*rate,cfgPtr->acoCfg.phrMin);
                neuron.acoData->riskPhr[j] = max(neuron.acoData->riskPhr[j]*rate,cfgPtr->acoCfg.phrMin);
            }
        }
    }
}

// void Colony::outputRoute(){
//     ostringstream oss;
//     oss << cfgPtr->binOutputRoutePath << "route_" << setfill('0') << setw(6) << runCnt << ".csv";
//     string target = oss.str();

//     ofstream file(target);
//     if (!file.is_open()) {
//         std::cerr << "Error: ファイルを開けませんでした: " << target << "\n";;
//         return;
//     }

//     file << "x,y" << "\n";
//     for(auto& c : bestRoute){
//         file << c.x << "," << c.y << "\n";
//     }
//     file.close();
//     cout << target << "に結果を出力" << "\n";
// }

void Colony::outputRoute(int T)const{
    ostringstream oss;
    oss << cfgPtr->binOutputRoutePath << "route_"  << setfill('0') << setw(6) << T << ".bin";
    string target = oss.str();

    ofstream outFile(target,std::ios::binary);

    

    for(auto& c : bestRoute){
        saveCoord sc = {c.x,c.y};
        if(!outFile.is_open()){
            std::cerr << "error" << endl;
        }
        outFile.write(reinterpret_cast<const char*>(&sc),sizeof(saveCoord));
    }
    outFile.close();
}

// void Colony::resultParam(){
//     ostringstream oss;
//     oss << cfgPtr-binOutputParamPath << "param.csv";
//     string target = oss.str();

//     ofstream file(target);
//     if (!file.is_open()) {
//         std::cerr << "Error: ファイルを開けませんでした: " << target << "\n";;
//         return;
//     }

//     file << "minDist,minRisk,minCost" << "\n";
//     for(int i = 0; i < result.size(); i++){
//         for(auto& val : result[i]){
//             file << val << ",";
//         }
//         file << "\n";
//     }

//     file.close();
//     cout << target <<  "に距離、リスク、コストを出力" << endl;
// }

void Colony::resultParam(){//ACOが作成した経路の指標を一括出力
    ostringstream oss;
    oss << cfgPtr->binOutputParamPath << "param.bin";
    string target = oss.str();

    ofstream outFile(target,std::ios::binary);
    for(int32_t i = 0; i < result.size(); i++){
        saveParam sp = {i,static_cast<int32_t>(result[i][0]),
            static_cast<float>(result[i][1]),static_cast<float>(result[i][2])};
        if(outFile.is_open()){
            outFile.write(reinterpret_cast<const char*>(&sp),sizeof(saveParam));
        }

        cout << sp.time << " " <<  sp.minDist << " " << sp.minRisk << "\n";
    }
    outFile.close();
}




void Colony::initNeuronAcoData(){//とりあえずゴールまでの距離だけでヒューリスティック値を付ける

    maxToGoal = -std::numeric_limits<double>::infinity();
    minToGoal =  std::numeric_limits<double>::infinity();

    for (size_t i = 0; i < mapPtr->size(); ++i) {
        double dx = static_cast<double>(mapPtr->at(i).x - cfgPtr->goalX);
        double dy = static_cast<double>(mapPtr->at(i).y - cfgPtr->goalY);
        double tmp = dx * dx + dy * dy; // ユークリッド距離にする場合は std::hypot(dx, dy)
        mapPtr->at(i).acoData->toGoal = tmp;
        maxToGoal = std::max(tmp, maxToGoal);
        minToGoal = std::min(tmp, minToGoal);
    }

    for (size_t i = 0; i < mapPtr->size(); ++i) {
        double x = mapPtr->at(i).acoData->toGoal;
        mapPtr->at(i).acoData->toGoal = normalize(x, minToGoal, maxToGoal);
    }

    // 初回のヒューリスティック計算
    updateNeuronHeuristic();

}

void Colony::updateNeuronHeuristic(){
    const double qConst = 1.0; // 定数 Q（既存の 1 に合わせる場合は 1.0）
    const double epsDist = 0.01; // ゴール地点でのゼロ除算防止
    const double lambdaRisk = 1.0;

    for (size_t i = 0; i < mapPtr->size(); ++i) {
        for (int d = 0; d < 8; ++d) {
            int movedX = mapPtr->at(i).x + dX[d];
            int movedY = mapPtr->at(i).y + dY[d];

            if (movedX < 0 || movedY < 0 || movedX >= cfgPtr->mapCol || movedY >= cfgPtr->mapRow) {
                continue;
            }

            int movedNeuronIdx = neuronIdxTable[movedY][movedX];
            if (movedNeuronIdx < 0) {
                continue;
            }

            // 移動先セル j の正規化距離 d_j
            double distTerm = mapPtr->at(movedNeuronIdx).acoData->toGoal + epsDist;

            // 移動先セル j のスカラーリスク r(v_j, t) を計算
            double cellRisk = calcCellRisk(*mapPtr,neuronIdxTable,movedX,movedY);

            // η_{i,j}(t) = Q / (d_j * (1 + λ * r(v_j, t)))
            double riskPenalty = 1.0 + lambdaRisk * cellRisk;
            mapPtr->at(i).acoData->heurisitc[d] = qConst / (distTerm * riskPenalty);
        }
    }
}

void Colony::initBaselines(){
    vector<Coord> initalShortPath = runDijkstra(curStart_x,curStart_y,*mapPtr,neuronIdxTable,false);
    eLimit = evaluateSimpleRisk(initalShortPath);
}

void Colony::updateBaselines(){
    vector<Coord> safePath = runDijkstra(curStart_x,curStart_y,*mapPtr,neuronIdxTable,true);
    rbase = evaluateComplexRisk(safePath);
    vector<Coord> shortPath = runDijkstra(curStart_x,curStart_y,*mapPtr,neuronIdxTable,false);
    dbase = evaluateDist(shortPath);

    #ifdef DEBUG
    std::cout << "[Debug] eLimit=" << eLimit
        << " | ePrev=" << ePrev
        << " | dBase=" << dbase
        << " | rBase=" << rbase
        << " | curStartX=" << curStart_x
        << " | curStartY=" << curStart_y
        << " | shortSteps=" << shortPath.size()
        << " | safeSteps=" << safePath.size() << std::endl;
    #endif 
}

vector<Coord> Colony::runDijkstra(
    int startX,
    int startY,
    const vector<Neuron>& mapRef,
    const vector<vector<int>>& tableRef,
    bool isSafe
){

    double epsilonTie = 1e-5;
    int height = static_cast<int>(tableRef.size());
    int width  = (height > 0) ? static_cast<int>(tableRef[0].size()) : 0;
    int totalCells = width * height;

    const double inf = std::numeric_limits<double>::infinity();
    vector<double> dist(totalCells, inf);
    vector<int> parentIdx(totalCells, -1);
    vector<int> parentDir(totalCells, -1);

    using Node = pair<double, int>; // {コスト, 1次元インデックス}
    auto cmp = [](const Node& a, const Node& b) { return a.first > b.first; };
    std::priority_queue<Node, vector<Node>, decltype(cmp)> pq(cmp);

    int startIdx = startY * width + startX;
    int goalIdx = cfgPtr->goalY * width + cfgPtr->goalX;

    dist[startIdx] = 0.0;
    pq.push({0.0,startIdx});

    while(!pq.empty()){
        auto [curCost,curIdx] = pq.top();
        pq.pop();
        if(curCost > dist[curIdx])continue;
        if(curIdx == goalIdx) break;

        int curX = curIdx % width;
        int curY = curIdx / width;

        for(int dir = 0; dir < 8; dir++){
            int nextX = curX + dX[dir];
            int nextY = curY + dY[dir];

            if (nextX < 0 || nextX >= width || nextY < 0 || nextY >= height) continue;

            int nextNeuronIdx = tableRef[nextY][nextX];
            if (nextNeuronIdx < 0) continue; //非道路ならスキップ

            //斜め移動ならsqrt(2)、直進なら1
            double deltaDist = (dX[dir] != 0 && dY[dir] != 0) ? std::sqrt(2.0) : 1.0;
            deltaDist *= cfgPtr->cellSizeMeter;
            double deltaTime = deltaDist / cfgPtr->getVehicleSpeedMs();

            double edgeCost = 0.0;
            if(isSafe){//リスク最小化
                edgeCost = calcCellRisk(mapRef,tableRef,nextX,nextY) * deltaTime;
            }else{//距離最小化
                edgeCost = deltaDist;
            }

            int nextIdx = nextY * width + nextX;
            double nextCost = curCost + edgeCost;
            
            if(nextCost < dist[nextIdx]){//移動先のコストより小さい時
                dist[nextIdx] = nextCost;
                parentIdx[nextIdx] = curIdx;
                parentIdx[nextIdx] = curIdx;
                parentDir[nextIdx] = dir;
                pq.push({nextCost, nextIdx});
            }
        }
    }

    //経路の復元
    std::vector<Coord> path;
    if (dist[goalIdx] == inf) {
        return path; // 到達不可時は空
    }

    int traceIdx = goalIdx;
    int nextDirForNode = -1;

    while (traceIdx != -1) {
        int tx = traceIdx % width;
        int ty = traceIdx / width;
        path.push_back({tx, ty, nextDirForNode});

        if (traceIdx == startIdx) break;
        nextDirForNode = parentDir[traceIdx];
        traceIdx = parentIdx[traceIdx];
    }

    std::reverse(path.begin(), path.end());
    return path;

}

void Colony::evaluateAnts(){
    const double epsR = 1e-10; // ゼロ除算防止用の微小定数
    double safeDBase = std::max(dbase, 1e-10);
    double safeRBase = std::max(rbase, epsR);

    for(auto& ant :ants){
        const auto& route = ant.getRoute();
        //生の指標を計算
        double rawDist = evaluateDist(route);
        double rawRisk = evaluateComplexRisk(route);

        //ユートピア点で正規化
        double normDist = rawDist / safeDBase;
        double normRisk = max(rawRisk,epsR) / safeRBase;

        ant.setMetrics(rawDist,rawRisk,normDist,normRisk);
    }
}


double Colony::evaluateSimpleRisk(vector<Coord>& route){
    if (route.size() <= 1) return 0.0;

    double riskSum = 0.0;
    const double cellSize = cfgPtr->cellSizeMeter;
    const double speedMs = cfgPtr->getVehicleSpeedMs();

    for (size_t s = 1; s < route.size(); ++s) {
        int dx = route[s].x - route[s - 1].x;
        int dy = route[s].y - route[s - 1].y;

        double dist = (dx != 0 && dy != 0) ? std::sqrt(2.0) : 1.0;
        dist *= cellSize;
        double dTime = dist / speedMs;

        double stepRisk = calcCellRisk(*mapPtr, neuronIdxTable, route[s].x, route[s].y);
        riskSum += stepRisk * dTime;
    }

    return riskSum;
}

double Colony::evaluateComplexRisk(const vector<Coord>& route){
    if (route.size() <= 1) return 0.0;

    double currentExposure = ePrev; // 過去ホライズンからの累積被曝量を引き継ぎ
    double weightedRiskSum = 0.0;
    double totalTime = 0.0;

    const double cellSize = cfgPtr->cellSizeMeter;
    const double speedMs = cfgPtr->getVehicleSpeedMs();
    const double safeELimit = std::max(eLimit, 1e-10);

    for (size_t s = 1; s < route.size(); ++s) {
        int dx = route[s].x - route[s - 1].x;
        int dy = route[s].y - route[s - 1].y;

        double dist = (dx != 0 && dy != 0) ? std::sqrt(2.0) : 1.0;
        dist *= cellSize;
        double dTime = dist / speedMs;

        double stepRisk = calcCellRisk(*mapPtr, neuronIdxTable, route[s].x, route[s].y);
        double stepExposure = stepRisk * dTime;

        // 累積リスクの加算
        currentExposure += stepExposure;

        // ペナルティ項の計算
        double expArg = std::min(cfgPtr->acoCfg.penaltyGamma * (currentExposure / safeELimit), 50.0);
        weightedRiskSum += stepExposure * std::exp(expArg);

        // 総移動時間の加算
        totalTime += dTime;
    }

    return (totalTime > 0.0) ? (weightedRiskSum / totalTime) : 0.0;
}

double Colony::calcCellRisk(
    const vector<Neuron>& mapRef,
    const vector<vector<int>>& tableRef,
    int curX,
    int curY
){  
    double risk = 0;
    int nextNeuronIdx = tableRef[curY][curX];
    for(int n = 2; n < cfgPtr->dimensionNum; n++){
        double r = mapRef[nextNeuronIdx].weightVec[n];
        double sur = std::max(1.0 - r,1e-10);
        risk += -std::log(sur);
    }

    return risk;
}

double Colony::evaluateDist(const vector<Coord>& route) const{
    if (route.size() <= 1) return 0.0;

    double distSum = 0.0;
    for (size_t s = 1; s < route.size(); ++s) {
        int dx = route[s].x - route[s - 1].x;
        int dy = route[s].y - route[s - 1].y;
        distSum += (dx != 0 && dy != 0) ? std::sqrt(2.0) : 1.0;
    }
    return distSum;
}


//NDソート関連
bool Colony::dominate(const Ant& antA, const Ant& antB)const{
    bool betterOrEqual = (antA.getNormDist() <= antB.getNormDist()) &&
                         (antA.getNormRisk() <= antB.getNormRisk());
    bool strictlyBetter = (antA.getNormDist() < antB.getNormDist()) ||
                          (antA.getNormRisk() < antB.getNormRisk());
    return betterOrEqual && strictlyBetter;
}

//パレートフロントの作成のみ
void Colony::makeParetoFront(){
    const size_t popSize = cfgPtr->acoCfg.antNum;
    for (size_t p = 0; p < popSize; ++p) {
        bool isDominated = false;
        for (size_t q = 0; q < popSize; ++q) {
            if (p == q) continue;
            if (dominate(ants[q], ants[p])) {
                isDominated = true;
                break;
            }
        }
        ants[p].setParetoRank(isDominated ? 2 : 1);
    }
}

const Ant& Colony::selectInheritAnt(){
    // const Ant* bestAnt = nullptr;
    // double minNormRisk = std::numeric_limits<double>::infinity();
    // double bestNormDist = std::numeric_limits<double>::infinity();

    // for(const auto& ant : ants){

    //     if(ant.getParetoRank() != 1)continue;

    //     double risk = ant.getNormRisk();
    //     double dist = ant.getNormDist();

    //     //リスクが低い　同じ時は距離が短いのを優先
    //     if(risk < minNormRisk || (std::abs(risk - minNormRisk) < 1e-12 &&dist < bestNormDist)){
    //         minNormRisk = risk;
    //         bestNormDist = dist;
    //         bestAnt = &ant;
    //     }   
    // }

    //return (bestAnt != nullptr) ? *bestAnt : ants.front();

    //ニーポイントで選択
    const Ant* bestAnt = nullptr;
    double minScore = std::numeric_limits<double>::max();

    //どちらの指標を優先するかの重み
    const double wDist = 0.5;
    const double wRisk = 0.5;

    for(const auto& ant : ants){
        if(!ant.getParetoRank())continue;

        double diffDist = ant.getNormDist();
        double diffRisk = ant.getNormRisk();

        //ユートピア点からのユークリッド距離を測る
        double score = wDist * (diffDist * diffDist) + wRisk * (diffRisk * diffRisk);

        if(score < minScore){
            minScore = score;
            bestAnt = &ant;
        }

    }

    if (bestAnt == nullptr) {
        return ants[0];
    }

    return *bestAnt;
}

bool Colony::advanceHorizon(const vector<Coord>& exeRoute, int T){
    if(exeRoute.empty()){
        return false;
    }
    //経過時間
    double elapsedTime = 0.0;
    //上限時間
    double changeTime = cfgPtr->getMapUpdateIntarvalSec();

    //ゴールに到達したか
    bool isReach = false;

    int lastIdx = 0;

    for (size_t s = 1; s < exeRoute.size(); ++s) {

        int dx = exeRoute[s].x - exeRoute[s - 1].x;
        int dy = exeRoute[s].y - exeRoute[s - 1].y;

        //距離の加算
        double dist = (dx != 0 && dy != 0) ? std::sqrt(2.0) : 1.0;
        dist *= cfgPtr->cellSizeMeter;
        double dTime = dist / cfgPtr->getVehicleSpeedMs();

        if (s > 1 && elapsedTime + dTime > changeTime) break; //時間内に収まるか
        elapsedTime += dTime;

        //累積リスクE_k[ePrev]の加算
        double risk = calcCellRisk(*mapPtr,neuronIdxTable,exeRoute[s].x,exeRoute[s].y);
        ePrev += risk * dTime;

        //実際に進んだ経路の格納
        executedTrajectory.push_back({exeRoute[s].x,exeRoute[s].y,T});
        lastIdx = s;

        if(exeRoute[s].x == cfgPtr->goalX && exeRoute[s].y == cfgPtr->goalY){//ゴールに到達したか
            isReach = true;
            break;
        }

        if(elapsedTime > changeTime){//経過時間がハザード時間間隔を超えた時
            break;
        }
    }
    
    if(!isReach){
        curStart_x = exeRoute[lastIdx].x;
        curStart_y = exeRoute[lastIdx].y;
    }
    return isReach;
}

void Colony::outputExecutedTrajectory()const{
    string filePath = cfgPtr->binOutputRoutePath + "executed_route.csv";
    std::ofstream ofs(filePath);
    if (!ofs.is_open()) {
        std::cerr << "Error: 軌跡CSVファイルを開けません: " << filePath << "\n";
        return;
    }

    // ヘッダ行（既存スクリプトの step,x,y と互換性のある列名）
    ofs << "step,x,y,hazardTime\n";

    for (size_t i = 0; i < executedTrajectory.size(); ++i) {
        ofs << i << ","
            << executedTrajectory[i].x << ","
            << executedTrajectory[i].y << ","
            << executedTrajectory[i].hazardTime << "\n";
    }

    std::cout << "確定軌跡を出力しました: " << filePath
            << " (総ステップ数: " << executedTrajectory.size() << ")\n";
}



//NDソート本体
void Colony::nonDominateSort(){
    const size_t popSize = cfgPtr->acoCfg.antNum;
    
    std::vector<std::vector<size_t>> dominatedSet(popSize);
    std::vector<int> dominationCount(popSize, 0);
    std::vector<std::vector<size_t>> fronts(1);

    //ランク1を抽出
    for (size_t p = 0; p < popSize; ++p) {
        dominatedSet[p].clear();
        dominationCount[p] = 0;

        for (size_t q = 0; q < popSize; ++q) {
            if (p == q) continue;

            if (dominate(ants[p], ants[q])) {
                dominatedSet[p].push_back(q);
            } else if (dominate(ants[q], ants[p])) {
                dominationCount[p]++;
            }
        }

        if (dominationCount[p] == 0) {
            ants[p].setParetoRank(1);
            fronts[0].push_back(p);
        }
    }

    //ランク２以降を構築
    // size_t currentFrontIdx = 0;
    // while (currentFrontIdx < fronts.size() && !fronts[currentFrontIdx].empty()) {
    //     std::vector<size_t> nextFront;

    //     for (size_t p : fronts[currentFrontIdx]) {
    //         for (size_t q : dominatedSet[p]) {
    //             dominationCount[q]--;
    //             if (dominationCount[q] == 0) {
    //                 ants[q].setParetoRank(static_cast<int>(currentFrontIdx + 2));
    //                 nextFront.push_back(q);
    //             }
    //         }
    //     }

    //     if (!nextFront.empty()) {
    //         fronts.push_back(std::move(nextFront));
    //     }
    //     currentFrontIdx++;
    // }

    // for (const auto& front : fronts) {
    //     calcCrowdingDistance(front);
    // }
}

//混雑距離の計算
void Colony::calcCrowdingDistance(const std::vector<size_t>& front) {

    const size_t n = front.size();
    if (n == 0) return;

    for (size_t idx : front) {
        ants[idx].setCrowdingDist(0.0);
    }

    if (n <= 2) {
        for (size_t idx : front) {
            ants[idx].setCrowdingDist(std::numeric_limits<double>::infinity());
        }
        return;
    }

    std::vector<size_t> sortedIdx = front;

    // 目的1：正規化距離（normDist）についてソートして加算
    std::sort(sortedIdx.begin(), sortedIdx.end(), [&](size_t a, size_t b) {
        return ants[a].getNormDist() < ants[b].getNormDist();
    });
    ants[sortedIdx.front()].setCrowdingDist(std::numeric_limits<double>::infinity());
    ants[sortedIdx.back()].setCrowdingDist(std::numeric_limits<double>::infinity());

    double minDist = ants[sortedIdx.front()].getNormDist();
    double maxDist = ants[sortedIdx.back()].getNormDist();
    double rangeDist = maxDist - minDist;

    if (rangeDist > 1e-12) {
        for (size_t i = 1; i + 1 < n; ++i) {
            double prevVal = ants[sortedIdx[i - 1]].getNormDist();
            double nextVal = ants[sortedIdx[i + 1]].getNormDist();
            double curCrowd = ants[sortedIdx[i]].getCrowdingDist();
            ants[sortedIdx[i]].setCrowdingDist(curCrowd + (nextVal - prevVal) / rangeDist);
        }
    }

    // 目的2：正規化リスク密度（normRisk）についてソートして加算
    std::sort(sortedIdx.begin(), sortedIdx.end(), [&](size_t a, size_t b) {
        return ants[a].getNormRisk() < ants[b].getNormRisk();
    });
    ants[sortedIdx.front()].setCrowdingDist(std::numeric_limits<double>::infinity());
    ants[sortedIdx.back()].setCrowdingDist(std::numeric_limits<double>::infinity());

    double minRisk = ants[sortedIdx.front()].getNormRisk();
    double maxRisk = ants[sortedIdx.back()].getNormRisk();
    double rangeRisk = maxRisk - minRisk;

    if (rangeRisk > 1e-12) {
        for (size_t i = 1; i + 1 < n; ++i) {
            double prevVal = ants[sortedIdx[i - 1]].getNormRisk();
            double nextVal = ants[sortedIdx[i + 1]].getNormRisk();
            double curCrowd = ants[sortedIdx[i]].getCrowdingDist();
            ants[sortedIdx[i]].setCrowdingDist(curCrowd + (nextVal - prevVal) / rangeRisk);
        }
    }
}
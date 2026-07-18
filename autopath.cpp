#include "autopath.h"
AutoPath::AutoPath() {}
TimeConfig g_time;
//获取r行c列块id
int AutoPath::getBlockID(int r, int c){
    if (c == 0) return 3 + r * 3;
    if (c == 1) return 2 + r * 3;
    if (c == 2) return 1 + r * 3;
    return 0;
}

int AutoPath::changeColID(int id)
{
    if (id == 0)
        return 3;
    if (id == 1)
        return 2;
    if (id == 2)
        return 1;
    return -1;
}

int AutoPath::getRollID (int id)
{
    int k = (id - 1) / 3;
    if (k == 0) return 0;
    else if (k == 1) return 1;
    else if (k == 2) return 2;
    else if (k == 3) return 3;
    else return -1;
}

int AutoPath::onColumn(const QVector<QVector<BlockType>> &grid, int col)
{
    int oneBlock = 0;
    if (col >= 0){
        for (int i = 0; i < 4; i++){
            if(grid[i][col] == R2){
                oneBlock = getBlockID(i, col);
            }
        }
    }
    return oneBlock;

}

bool AutoPath::dMRN(const QVector<QVector<BlockType>> &grid){
#ifdef EnableSidePick
    if(grid[0][1] == R1 && grid[3][1] == R1) return true;
    else return false;
#endif

#ifdef DisableSidePick
    return false;
#endif
}

bool AutoPath::isFaColumn(const QVector<QVector<BlockType>> &grid, int col)
{
    for (uint8_t i = 0; i < 4; i++){
        if (grid[i][col] == FA){
                return false;
        }
    }
    return true;
}

int AutoPath::EmptyOrOneColumn(const QVector<QVector<BlockType>> &grid, int col)
{
    int n1 = 0;
    int n2 = 0;
    for (int i = 0; i < 4; i++){
        if (grid[i][col] == R2){
            n2++;
        }else if (grid[i][col] == R1){
            n1++;
        }
    }
#ifdef EnableSidePick
    if(n2 < 2 && n1 != 1 && n1 != 3 && isFaColumn(grid, col)){
        return n1;
    }
    else{
        return -1;
    }
#endif

#ifdef DisableSidePick
    if(n2 < 2 && n1 < 3 && isFaColumn(grid, col)){
        return n1;
    }
    else{
        return -1;
    }
#endif
}

int AutoPath::getEOColumn(const QVector<QVector<BlockType>> &grid)
{
    int l = 0;
    QVector <int> gcol;
    gcol.clear();
    for(int i = 0; i < 3; i++){
        int num = EmptyOrOneColumn(grid, i);
        if(num != -1){
            l++;
            gcol.append(i);
            gcol.append(num);
        }
    }

    if(l == 0){
        return -1;
    }else if(l == 1){
        return gcol[0];
    }else if(l == 2){
        for (int i = 0; i < l; i++){
            if(gcol[(i * 2) + 1] == 0) return gcol[i * 2];
        }
        if(gcol[1] - gcol[3] > 0 && gcol[0] != 1) return gcol[0];
        else if (gcol[1] - gcol[3] > 0 && gcol[0] == 1) return gcol[2];
        else if(gcol[1] - gcol[3] < 0 && gcol[2] != 1 ) return gcol[2];
        else if(gcol[1] - gcol[3] < 0 && gcol[2] == 1 ) return gcol[0];
        else return gcol[2];
    }
    return -1;
}

//单列计算时间
PathResult AutoPath::pathDecision(int col, int subset, const QVector<int>& entry_t2_ids, const QVector<QVector<BlockType>>& grid) {
    PathResult res;
    res.colIndex = col;
    res.isFeasible = true;
    res.totalTime = 0;
    res.sidepick = 0;
    uint8_t take_count = 0;
    uint8_t r1_count = 0;
    for (uint8_t i = 0; i < 4; i++){
        if (grid[i][col] == FA){
            res.isFeasible = false;
            return res;//有假则不取
        }
    }
    for (int i = 0; i < static_cast<int>(entry_t2_ids.size()); ++i){
        if (((subset >> i) & 1) == 0) continue;
        int id = entry_t2_ids[i];
        res.taskBlocks.append(getBlockID(0, id));
        take_count++;
        res.totalTime += g_time.forward_pick + g_time.move_time;
    }
    //计算所需时间，即能直走不侧取，能丢块不侧取，少r1则走之
    for (uint8_t i = 0; i < 4; i++){
        int current_id = getBlockID(i, col);
        BlockType current_block = grid[i][col];
        if (current_block == R1){
            if (r1_count == 0){
                    res.totalTime += g_time.wait_clear_first;
                    r1_count++;
            }
            else{
                    res.totalTime += g_time.wait_clear_after;
            }
        }
        else if (current_block == R2 && !res.taskBlocks.contains(current_id)){
            if(take_count < 2){
                res.totalTime += g_time.forward_pick;
                res.taskBlocks.append(current_id);
                take_count++;
            }
            else {
                res.totalTime += g_time.discard_time;
                res.wasteBlocks.append(current_id);
            }
        }
        else{
            res.totalTime += 0;
        }

        //如果一列r2块少于2，考虑侧取
        uint8_t farRealBlock = 0;
        for (uint8_t j = i+1; j < 4; j++){
            if (grid[j][col] == R2) {farRealBlock++;}
        }
        if (take_count + farRealBlock < 2){
            int sideBlock[] = {col - 1, col + 1};
            for (uint8_t k = 0; k < 2; k++) {
                int sc = sideBlock[k];
                if (sc >= 0 && sc < 3) {
                    if (grid[i][sc] == R2) {
                        int side_id = getBlockID(i, sc);
                        if (res.taskBlocks.contains(side_id)) continue;
                        res.totalTime += g_time.side_pick;
                        res.taskBlocks.append(side_id);
                        res.sidepick++;
                        take_count++;
                        if(take_count + farRealBlock >= 2) break;
                    }
                }
            }
        }
    }

    if (take_count < 2) res.isFeasible = false;
        return res;
}

PathResult AutoPath::solve(int col, const QVector<QVector<BlockType>>& grid){
    PathResult entryBestRes;
    QVector<int> entry_t2_ids;
    int minTime = 9999;
    for (int id : {0, 1, 2}){
        if (grid[0][id] == R2) entry_t2_ids.append(id);
    }
    int subset_total = 1 << static_cast<int>(entry_t2_ids.size());
    if (subset_total > 1){
        for (int subset = 1; subset < subset_total; subset++){
            PathResult current = pathDecision(col, subset, entry_t2_ids, grid);
            if (current.isFeasible) {
                if (current.totalTime < minTime){
                   minTime = current.totalTime;
                   entryBestRes = current;
                }
            }
        }
        return entryBestRes;
    }
    else{
        for (int subset = 0; subset < subset_total; subset++){
            PathResult current = pathDecision(col, subset, entry_t2_ids, grid);
            if (current.isFeasible) {
                if (current.totalTime < minTime){
                   minTime = current.totalTime;
                   entryBestRes = current;
                }
            }
        }
        return entryBestRes;
    }
}


//比较时间，得出最佳路径
PathResult AutoPath::planBestPath(const QVector<QVector<BlockType>>& grid) {
    PathResult bestRes;
    int minTime = 9999;
    for (int i = 0; i < 3; i++) {
        PathResult current = solve(i, grid);
        if (current.isFeasible) {
            qDebug() << "now time:" << current.totalTime;
            qDebug() << "now taskBlocks:" << current.taskBlocks;
             if (current.totalTime < minTime){
                minTime = current.totalTime;
                bestRes = current;
             }
        }
    }
    if (bestRes.taskBlocks.size() == 2 && bestRes.wasteBlocks.size() == 2) bestRes.eocol = -1;
    else bestRes.eocol = getEOColumn(grid);
    bestRes.oncol = onColumn(grid, bestRes.eocol);
    bestRes.dmrn = dMRN(grid);
    return bestRes;
}

//合成数据包，输出路径即取丢块
QVector<int> AutoPath::outPutPath(PathResult& res){
    if (!res.isFeasible) return {};
    //std::sort(res.taskBlocks.begin(), res.taskBlocks.end());
    qDebug() << "now taskBlocks:" << res.taskBlocks;
    QVector<int> take_and_waste;
    qDebug() << "now eocol:" << res.eocol;
    qDebug() << "now col:" << res.colIndex;
    qDebug() << "now oncol:" << res.oncol;
    qDebug() << "now dmrn:" << res.dmrn;
    if (res.sidepick > 0 && res.eocol >= 0){

        if (res.eocol == res.colIndex && res.taskBlocks[0] > 3 && res.oncol != 0 && !res.dmrn){
            res.taskBlocks.clear();
            res.taskBlocks.append(res.oncol);
            qDebug() << "After removal - taskBlocks:" << res.taskBlocks;
            res.wasteBlocks.clear();
        }
        else if (res.eocol == res.colIndex && res.oncol == 0){
            res.taskBlocks.removeLast();
            qDebug() << "After removal - taskBlocks:" << res.taskBlocks;
            res.wasteBlocks.clear();
        }
        else if(res.eocol != res.colIndex && res.taskBlocks[0] < 4 && res.oncol == 0){
            res.colIndex = res.eocol;
            qDebug() << "now eocol:" << res.colIndex;
            res.taskBlocks.removeLast();
            qDebug() << "After removal - taskBlocks:" << res.taskBlocks;
            res.wasteBlocks.clear();
        }
        else if(res.eocol != res.colIndex && res.oncol != 0 && !res.dmrn){
            res.colIndex = res.eocol;
            qDebug() << "now eocol:" << res.colIndex;
            res.taskBlocks.clear();
            res.taskBlocks.append(res.oncol);
            qDebug() << "After removal - taskBlocks:" << res.taskBlocks;
            res.wasteBlocks.clear();
        }
    }
    if (res.colIndex == 0) {take_and_waste << 3 << 3 << 6 << 9 << 12;}
    else if (res.colIndex == 1) {take_and_waste << 2 << 2 << 5 << 8 << 11;}
    else if (res.colIndex == 2) {take_and_waste << 1 << 1 << 4 << 7 << 10;}
    take_and_waste.append(res.taskBlocks);
    take_and_waste.append(res.wasteBlocks);
    while (take_and_waste.size() < 9) {
            take_and_waste.append(0);
        }
    return take_and_waste;
}

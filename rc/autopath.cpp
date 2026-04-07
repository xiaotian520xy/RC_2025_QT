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

//单列计算时间
PathResult AutoPath::pathDecision(int col, const QVector<QVector<BlockType>>& grid) {
    PathResult res;
    res.colIndex = col;
    res.isFeasible = true;
    res.totalTime = 0;

    uint8_t take_count = 0;
    uint8_t r1_count = 0;
    for (uint8_t i = 0; i < 4; i++){
        if (grid[i][col] == FA){
            res.isFeasible = false;
            return res;//有假则不取
        }
    }
    bool startOnPath = (grid[0][col] == R2);
    if (!startOnPath) {
        int bestSideId = -1;
        for (int c = 0; c < 3; c++) {
            if (c == col) continue;
            if (grid[0][c] == R2) {
                bestSideId = getBlockID(0, c);
                res.taskBlocks.append(bestSideId);
                break;
            }
        }
        if (bestSideId != -1) {
            take_count = 1;
            res.totalTime += g_time.forward_pick;
        }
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
        else if (current_block == R2){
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

//比较时间，得出最佳路径
PathResult AutoPath::planBestPath(const QVector<QVector<BlockType>>& grid) {
    PathResult bestRes;
    int minTime = 9999;

    for (int i = 0; i < 3; i++) {
        PathResult current = pathDecision(i, grid);
        if (current.isFeasible) {
            if (current.taskBlocks[0] < 4 && current.taskBlocks[0] != changeColID(current.colIndex))
                        {
                            current.totalTime += g_time.move_time;
                        }
                        if (current.totalTime < minTime)
                        {
                            minTime = current.totalTime;
                            bestRes = current;
                        }
        }
    }
    return bestRes;
}

//合成数据包，输出路径即取丢块
QVector<int> AutoPath::outPutPath(const PathResult& res){
    if (!res.isFeasible) return {};
    QVector<int> take_and_waste;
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

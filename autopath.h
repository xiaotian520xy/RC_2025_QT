#ifndef AUTOPATH_H
#define AUTOPATH_H

#define EnableSidePick
//#define DisableSidePick

#include <QVector>
#include <algorithm>
#include <QtAlgorithms>
#include <QDebug>
//示意图
/*r
 *
 *3      12 11 10
 *2      9  8  7
 *1      6  5  4
 *0      3  2  1
 *
 *       0  1  2    c
 */


enum BlockType {
    EMPTY = 0,
    R1 = 1, // R1块
    R2 = 2, // R2块
    FA = 9    // 假块
};

struct TimeConfig
{
    double forward_pick = 1.0;     // 正着取块时间 (s)
#ifdef EnableSidePick
    double side_pick = 6.0;        // 侧着取块时间 (s)
#endif
#ifdef DisableSidePick
    double side_pick = 6.0;
#endif
    double discard_time = 1.0;     // 丢弃货物时间 (s)
    double wait_clear_first = 0.0; // 第一次清障等待 (s)
    double wait_clear_after = 3.0; // 后续清障等待 (s)
    double move_time = 2.0;        // 第一排取完侧移时间 (s)
};

struct PathResult {
    bool isFeasible;
    int totalTime;
    int colIndex; // 3=左, 2=中, 1=右
    int eocol;
    int oncol;
    int sidepick;
    bool dmrn;
    QVector<int> taskBlocks;  // 存放作为任务取走的ID
    QVector<int> wasteBlocks; // 存放作为丢弃取走的ID
    PathResult() : isFeasible(false), totalTime(0), colIndex(-1), eocol(-1), oncol(false), sidepick(0) ,dmrn(false){}
};

class AutoPath
{
public:
    AutoPath();
    PathResult planBestPath(const QVector<QVector<BlockType>>& grid);
    QVector<int> outPutPath(PathResult& res);
private:
    int getBlockID(int r, int c);
    int changeColID(int id);
    int getRollID (int id);
    bool isFaColumn(const QVector<QVector<BlockType>> &grid, int col);
    bool dMRN(const QVector<QVector<BlockType>> &grid);
    int EmptyOrOneColumn(const QVector<QVector<BlockType>> &grid, int col);
    int getEOColumn(const QVector<QVector<BlockType>> &grid);
    int onColumn(const QVector<QVector<BlockType>> &grid, int col);
    PathResult pathDecision(int col, int subset, const QVector<int>& entry_t2_ids, const QVector<QVector<BlockType>>& grid);
    PathResult solve(int col, const QVector<QVector<BlockType>>& grid);
};

#endif // AUTOPATH_H

#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>
#include <QDateTime>
#include <QThread>
#include <QList>
#include <QVector>
#include "autopath.h"
#include <QButtonGroup>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();
private slots:

    void on_openButton_clicked();

    void on_Button_1_clicked();

    void on_Button_2_clicked();

    void on_Button_3_clicked();

    void on_Button_4_clicked();

    void on_Button_5_clicked();

    void on_Button_6_clicked();

    void on_Button_7_clicked();

    void on_Button_8_clicked();

    void on_Button_9_clicked();

    void on_Button_10_clicked();

    void on_Button_11_clicked();

    void on_Button_12_clicked();

    void on_closeButton_2_clicked();

    void on_clearButton_clicked();

    void on_Button_send_clicked();

    void on_Button_FA_clicked();

    void on_Button_R1_clicked();

    void on_Button_R2_clicked();

    void on_Button_path1_toggled(bool checked);

    void on_Button_path2_toggled(bool checked);

    void on_Button_path3_toggled(bool checked);

    void on_place_three_area_clicked(bool checked);

    void on_way_three_area_clicked(bool checked);

private:
    Ui::Widget *ui;
    QSerialPort *serialPort;
    QByteArray dataBuffer;
    QByteArray reDataBuffer;
    QByteArray threeAreaBuffer;
    QByteArray R1Buffer;//r1块储存列表
    QByteArray R2Buffer;//r2块储存列表
    QByteArray FaBuffer;//假块列表
    QButtonGroup *handGroup;// 新增，与 way_flag 区分
    uint8_t count = 0;
    uint8_t mode = 0;
    uint8_t hand_take = 0;
    bool hand_mode_flag = false;
    bool reflag = false;
    bool three_area_flag = false;
    bool first_area_flag = false;
    bool way_flag = true;
    std::vector<std::vector<int>> mapID = {{},
            {0,2},{0,1},{0,0},
            {1,2},{1,1},{1,0},
            {2,2},{2,1},{2,0},
            {3,2},{3,1},{3,0}
        };//id在地图的位置，参考autopath.h
    QVector<QVector<BlockType>> grid;
    QList<QPushButton*> numberButtons;
    QList<bool> buttonStates;//所有按键状态
    void updateDisplay();
    void init();
    QString setColor();
    QByteArray* setBuffer();
    void setPush(uint8_t num);
    void display(QString text);
    void setGrid();
    QByteArray vecToQby(QVector<int> re);
    uint8_t get_r1_path(const QVector<int> &path);
    void fast_choose(QVector<int> &path);
    void onHandButtonToggled(int id, bool checked);
    void Clear();
};
#endif // WIDGET_H

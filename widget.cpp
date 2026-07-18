#include "widget.h"
#include "ui_widget.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    QStringList serialNamePort;
        ui->setupUi(this);
        this->setWindowTitle("rc_serial");
        init();
        grid = QVector<QVector<BlockType>>(4, QVector<BlockType>(3, EMPTY));
        serialPort = new QSerialPort(this);
        // 查找所有可用串口
           QStringList allPorts;
           foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts())
           {
               allPorts << info.portName();
           }

           // 优先查找通过软链接命名的串口
           QString qtPort = "qt_";

           // 方法1：直接检查串口列表中是否有软链接名称
           if (allPorts.contains(qtPort)) {
               // 如果直接能找到qt_，说明系统已经识别了软链接
               ui->serialBox->addItem(qtPort);
               ui->serialBox->setCurrentText(qtPort);
               qDebug() << "找到软链接串口:" << qtPort;
           }
           // 方法2：检查/dev目录下的串口设备文件
           else {
               QDir devDir("/dev");
               QStringList devFilters;
               devFilters << "ttyUSB*" << "qt_*" << "ttyACM*";
               QStringList serialDevices = devDir.entryList(devFilters, QDir::System);

               qDebug() << "/dev目录下的串口设备:" << serialDevices;

               // 优先查找qt_
               if (serialDevices.contains("qt_")) {
                   ui->serialBox->addItem("qt_");
                   ui->serialBox->setCurrentText("qt_");
                   qDebug() << "在/dev目录下找到qt_";
               }
               // 如果都没有，显示所有可用串口
               else {
                   ui->serialBox->addItems(allPorts);
                   if (!allPorts.isEmpty()) {
                       QMessageBox::information(this, "提示",
                           QString("未找到软链接串口，请从列表中选择"));
                   } else {
                       QMessageBox::warning(this, "警告", "未找到任何可用串口");
                   }
               }
           }
           ui->hand_1->setCheckable(true);
           ui->hand_2->setCheckable(true);
           ui->hand_3->setCheckable(true);
           ui->hand_4->setCheckable(true);
           ui->hand_5->setCheckable(true);
           ui->hand_6->setCheckable(true);
           ui->Button_path1->setCheckable(true);
           ui->Button_path2->setCheckable(true);
           ui->Button_path3->setCheckable(true);
           ui->place_three_area->setCheckable(true);
           ui->way_three_area->setCheckable(true);
           ui->way_three_area->setChecked(true);
           handGroup = new QButtonGroup(this);
           handGroup->addButton(ui->hand_1, 1);
           handGroup->addButton(ui->hand_2, 2);
           handGroup->addButton(ui->hand_3, 3);
           handGroup->addButton(ui->hand_4, 4);
           handGroup->addButton(ui->hand_5, 5);
           handGroup->addButton(ui->hand_6, 6);
           handGroup->setExclusive(false);
           ui->Button_send->setEnabled(false);
           ui->textBrowser->clear();

           connect(handGroup, QOverload<int, bool>::of(&QButtonGroup::buttonToggled),
                   this, &Widget::onHandButtonToggled);

}

Widget::~Widget()
{
    delete ui;
}

//初始化按键颜色及按键状态
void Widget::init()
{
    numberButtons = {
            ui->Button_1, ui->Button_2, ui->Button_3,
            ui->Button_4, ui->Button_5, ui->Button_6,
            ui->Button_7, ui->Button_8, ui->Button_9,
            ui->Button_10, ui->Button_11, ui->Button_12
        };
    QString baseStyle = "";
    for(int i = 0; i < numberButtons.size(); i++){
        buttonStates.append(false);
        numberButtons[i]->setStyleSheet(baseStyle);
    }
}

//设置颜色
QString Widget::setColor()
{
    QString nowcolor;
       if (mode == 1) {        // R1: 蓝色
           nowcolor = "#9999ff";
       } else if (mode == 2) { // R2: 绿色
           nowcolor = "#99ff99";
       } else if (mode == 3) { // Fa: 红色
           nowcolor = "#ff9999";
       } else {                // 默认
           nowcolor = "#f0f0f0";
       }

    return QString(
                "QPushButton {"
                "    background-color: %1;"
                "    color: white;"
                "    border-radius: 8px;"
                "    padding: 12px;"
                "    font-size: 14px;"
                "    font-weight: bold;"
                "}"
                "QPushButton:hover {"
                "    background-color: %2;"
                "    border-color: #333;"
                "}"
                ).arg(nowcolor).arg(nowcolor);
}

//列表选取
QByteArray* Widget::setBuffer()
{
    switch (mode) {
        case 1: return &R1Buffer;
        case 2: return &R2Buffer;
        case 3: return &FaBuffer;
        default: return nullptr;
    }
}

//在不同模式下点击的块设置不同颜色并放入各自列表
void Widget::setPush(uint8_t num)
{
    int index = num - 1;
    QByteArray* buf = setBuffer();
    if (!buf) {
        QMessageBox::warning(this, "警告", "请先选择模式 (R1/R2/Fa)");
        return;
    }
    buttonStates[index] = !buttonStates[index];
    if (buttonStates[index]) {
        QString style = setColor();
        numberButtons[index]->setStyleSheet(style);
        if ((mode == 1 && buf->size() >= 3) ||
           (mode == 2 && buf->size() >= 4) ||
           (mode == 3 && buf->size() >= 1))
        {
            QMessageBox::warning(this, "警告",
            QString("模式%1缓冲区已满").arg(mode));
            buttonStates[index] = false;
            numberButtons[index]->setStyleSheet("");
            return;
        }

        buf->append(static_cast<char>(num));
    }
    else {
        numberButtons[index]->setStyleSheet("");
        for (int i = buf->size() - 1; i >= 0; i--) {
            if (static_cast<uint8_t>(buf->at(i)) == num) {
                buf->remove(i, 1);
                break;
            }
        }
    }
}

//显示当前某列表里的块
void Widget::display(QString text)
{
    if (mode == 1) {
        ui->textBrowser->setText("R1:" + text);
    }
    else if (mode == 2) {
        ui->textBrowser->setText("R2:" + text);
    }
    else if (mode == 3) {
        ui->textBrowser->setText("Fa:" + text);
    }
    else {
        ui->textBrowser->setText("请选择模式");
    }
}

//更新显示，提示是否可以发送
void Widget::updateDisplay()
{
    QByteArray* buff = setBuffer();
    if (!buff) {
        ui->textBrowser->setText("请选择模式");
        return;
    }
    // 更新显示当前选择的数字
    QString displayText;
    for (int i = 0; i < buff->size(); i++) {
        displayText += QString::number(static_cast<uint8_t>(buff->at(i)));
        if (i < buff->size() - 1) {
            displayText += " ";
        }
    }
    display(displayText);
    if (R1Buffer.size() == 3 && R2Buffer.size() == 4 && FaBuffer.size() == 1)
    {
        ui->textBrowser->append("数据已就位");
    }
}

//根据各块对应的列表把位置填入地图
void Widget::setGrid()
{
    for(uint8_t i = 1; i < 13; i++){
        if(R1Buffer.contains(static_cast<uint8_t>(i))){
            grid[mapID[i][0]][mapID[i][1]] = R1;
        }
        else if(R2Buffer.contains(static_cast<uint8_t>(i))){
            grid[mapID[i][0]][mapID[i][1]] = R2;
        }
        else if(FaBuffer.contains(static_cast<uint8_t>(i))){
            grid[mapID[i][0]][mapID[i][1]] = FA;
        }
        else{
            grid[mapID[i][0]][mapID[i][1]] = EMPTY;
        }
    }
}

//vector转换为qbytearray
QByteArray Widget::vecToQby(QVector<int> re){
    QByteArray byteArray;
    for (int value : re) {
        if (value >= 0 && value <= 255) {
            byteArray.append(static_cast<char>(value));
        } else {
            qWarning() << "值超出范围:" << value;
        }
    }
    return byteArray;
}

void Widget::on_openButton_clicked()
{
    /* 串口设置 */
    serialPort->setPortName(ui->serialBox->currentText());
    serialPort->setBaudRate(ui->baudratelBox->currentText().toInt());
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setParity(QSerialPort::NoParity);

    if(serialPort->open(QIODevice::ReadWrite))
    {
        ui->Button_send->setEnabled(true);
        ui->serialBox->setEnabled(false);
        ui->baudratelBox->setEnabled(false);
        ui->openButton->setEnabled(false); // 禁用打开按钮
        ui->closeButton_2->setEnabled(true); // 启用关闭按钮
    }
    else
    {
        QMessageBox::critical(this, "打开串口错误", "无法打开串口，请检查串口是否被占用");
    }
}

void Widget::on_closeButton_2_clicked()
{
    serialPort->close();
    ui->Button_send->setEnabled(false);
    ui->serialBox->setEnabled(true);
    ui->baudratelBox->setEnabled(true);
    ui->openButton->setEnabled(true); // 启用打开按钮
    ui->closeButton_2->setEnabled(false); // 禁用关闭按钮
}

void Widget::on_Button_1_clicked() { setPush(1); updateDisplay(); }
void Widget::on_Button_2_clicked() { setPush(2); updateDisplay(); }
void Widget::on_Button_3_clicked() { setPush(3); updateDisplay(); }
void Widget::on_Button_4_clicked() { setPush(4); updateDisplay(); }
void Widget::on_Button_5_clicked() { setPush(5); updateDisplay(); }
void Widget::on_Button_6_clicked() { setPush(6); updateDisplay(); }
void Widget::on_Button_7_clicked() { setPush(7); updateDisplay(); }
void Widget::on_Button_8_clicked() { setPush(8); updateDisplay(); }
void Widget::on_Button_9_clicked() { setPush(9); updateDisplay(); }
void Widget::on_Button_10_clicked() { setPush(10); updateDisplay(); }
void Widget::on_Button_11_clicked() { setPush(11); updateDisplay(); }
void Widget::on_Button_12_clicked() { setPush(12); updateDisplay(); }

void Widget::fast_choose(QVector<int> &path)
{
    if(path[0] == 2){
        return;
    }
    else{
        if(path[5] == 5 and R2Buffer.contains(static_cast<uint8_t>(8))){
             path[5] = 8;
        }
        else if(path[6] == 5 and R2Buffer.contains(static_cast<uint8_t>(8))){
             path[6] = 8;
        }
        else{
            return;
        }
    }
}

uint8_t Widget::get_r1_path(const QVector<int> &path)
{
    uint8_t k = 0, l = 0;
    uint8_t lf = 0, mid = 0, ri = 0;
    uint8_t r2_path = path[0];
    for(uint8_t id : R1Buffer)
    {
        if((id - r2_path) % 3 == 0){
            k++;
        }
        if(id % 3 == 0){
            l++;
        }
    }
    if(k > 0){
        return r2_path;
    }else{
        if (path[6] != 0 && path[7] == 0 && path[8] == 0 && path[9] == 0)
        {
            for (uint8_t id : R1Buffer)
            {
                if (id % 3 == 0)
                {
                    lf++;
                }
                else if ((id + 1) % 3 == 0)
                {
                    mid++;
                }
                else if ((id + 2) % 3 == 0)
                {
                    ri++;
                }
            }
            if (lf == 2)
            {
                return 3;
            }
            else if (ri == 2)
            {
                return 1;
            }
        }
        if(l > 0){
            return 3;
        }else{
            return 1;
        }
    }
}

void Widget::on_Button_send_clicked()
{
    QByteArray sendData;
    if (!reflag && !three_area_flag && !first_area_flag){
        dataBuffer = R1Buffer + R2Buffer + FaBuffer;
        if (dataBuffer.isEmpty()) {
            QMessageBox::warning(this, "警告", "没有数据可发送");
            return;
        }
        if(dataBuffer.size() != 8 && reflag == false){
            QMessageBox::warning(this, "警告", "数据位数不准确");
            return;
        }
        setGrid();//设置地图
        AutoPath ap;
        PathResult result = ap.planBestPath(grid);//执行算法
        QVector<int> path = ap.outPutPath(result);//输出结果
        fast_choose(path);
        if (R1Buffer.contains(static_cast<char>(1)) && path[0] == 1) {
            path.insert(1, 1);
        }
        else if (R1Buffer.contains(static_cast<char>(2)) && path[0] == 2) {
            path.insert(1, 1);
        }
        else if (R1Buffer.contains(static_cast<char>(3)) && path[0] == 3) {
            path.insert(1, 1);
        }
        else path.insert(1, 0);
        path.insert(path.begin() + 1, get_r1_path(path));

        //转换结果并添加包头包尾
        if (result.isFeasible){
            sendData = vecToQby(path);
            sendData.prepend(0xAA);
            sendData.append(0xBB);
            serialPort->write(sendData);
            QString hexString = sendData.toHex(' ').toUpper();
            ui->textBrowser->append("已发送: " + hexString);
            sendData.remove(0, 1);
            sendData.chop(1);
        }
        else{
            ui->textBrowser->append("数据无效");
        }
    }
    else if(!reflag && three_area_flag && !first_area_flag){
        if (way_flag) threeAreaBuffer.append(static_cast<char>(1));
        else threeAreaBuffer.append(static_cast<char>(0));
        if (threeAreaBuffer.size() != 2) {
            QMessageBox::warning(this, "警告", "数据位数不准确");
            threeAreaBuffer.clear();
            return;
        }
        sendData = threeAreaBuffer;
        sendData.prepend(0xEE);
        sendData.append(0xFF);
        serialPort->write(sendData);
        QString hexString = sendData.toHex(' ').toUpper();
        ui->textBrowser->append("已发送: " + hexString);
        sendData.remove(0, 1);
        sendData.chop(1);
        threeAreaBuffer.resize(1);
    }
    else if(reflag && !three_area_flag && !first_area_flag){
        int count = reDataBuffer.size();
        reDataBuffer += R2Buffer;
        if (reDataBuffer.size() < 5) {
                reDataBuffer.append(5 - reDataBuffer.size(), '\0');
        }
        else if(reDataBuffer.size() < 1 || reDataBuffer.size() > 5) {
            QMessageBox::warning(this, "警告", "数据位数不准确");
            return;
        }
        sendData = reDataBuffer;
        sendData.prepend(0xCC);
        sendData.append(0xDD);
        serialPort->write(sendData);
        QString hexString = sendData.toHex(' ').toUpper();
        ui->textBrowser->append("已发送: " + hexString);
        sendData.remove(0, 1);
        sendData.chop(1);
        reDataBuffer.resize(count);
    }
    else{
        if (first_area_flag && hand_take != 0){
            sendData.prepend(0xAF);
            sendData.append(hand_take);
            sendData.append(0xFA);
            serialPort->write(sendData);
            QString hexString = sendData.toHex(' ').toUpper();
            ui->textBrowser->append("已发送: " + hexString);
            sendData.remove(0, 3);
        }
    }
}
void Widget::Clear(){
    R1Buffer.clear();
    R2Buffer.clear();
    FaBuffer.clear();
    reDataBuffer.clear();
    threeAreaBuffer.clear();
    for (int i = 0; i < buttonStates.size(); i++) {
        buttonStates[i] = false;
        numberButtons[i]->setStyleSheet("");
    }
    mode = 0;
}

void Widget::on_clearButton_clicked()
{
    Clear();
    ui->textBrowser->setText("已清空所有数据");
}

void Widget::on_Button_FA_clicked()
{
    mode = 3;
}


void Widget::on_Button_R1_clicked()
{
    mode = 1;
}


void Widget::on_Button_R2_clicked()
{
    mode = 2;
}

void Widget::on_Button_path1_toggled(bool checked)
{
    if (checked) {
        if(!three_area_flag) {
            reflag = true;
            Clear();
            ui->textBrowser->setText("当前为重试模式，path对应梅林一列");
            ui->Button_path1->setStyleSheet(
                "QPushButton {"
                "    background-color: #3498db;"
                "    color: white;"
                "}"
            );
            ui->Button_R1->setEnabled(false);
            ui->Button_R2->setEnabled(false);
            ui->Button_FA->setEnabled(false);
            ui->Button_path2->setEnabled(false);
            ui->Button_path3->setEnabled(false);
            mode = 2;
            reDataBuffer.append(static_cast<char>(1));
            ui->textBrowser->append("选择走梅林第一列");
        } else {
            Clear();
            ui->textBrowser->setText("当前为三区模式，path对应九宫格一列");
            ui->Button_path1->setStyleSheet(
                "QPushButton {"
                "    background-color: #123456;"
                "    color: white;"
                "}"
            );
            ui->Button_path2->setEnabled(false);
            ui->Button_path3->setEnabled(false);
            threeAreaBuffer.append(static_cast<char>(1));
            ui->textBrowser->append("选择九宫格第一列");
            if (way_flag) ui->textBrowser->append("当前为斜着放");
            else ui->textBrowser->append("当前为竖着放");
        }

    } else {
        reflag = false;
        ui->Button_path1->setStyleSheet(
            "QPushButton {"
            "    background-color: #f0f0f0;"
            "    color: black;"
            "}"
        );
        ui->Button_R1->setEnabled(true);
        ui->Button_R2->setEnabled(true);
        ui->Button_FA->setEnabled(true);
        ui->Button_path2->setEnabled(true);
        ui->Button_path3->setEnabled(true);
        reDataBuffer.clear();
        threeAreaBuffer.clear();
        ui->textBrowser->setText("已退出三区或重试模式");
    }
}

void Widget::on_Button_path2_toggled(bool checked)
{
    if (checked) {
        if(!three_area_flag) {
            reflag = true;
            Clear();
            ui->textBrowser->setText("当前为重试模式，path对应梅林二列");
            ui->Button_path2->setStyleSheet(
                "QPushButton {"
                "    background-color: #3498db;"
                "    color: white;"
                "}"
            );
            ui->Button_R1->setEnabled(false);
            ui->Button_R2->setEnabled(false);
            ui->Button_FA->setEnabled(false);
            ui->Button_path1->setEnabled(false);
            ui->Button_path3->setEnabled(false);
            mode = 2;
            reDataBuffer.append(static_cast<char>(2));
            ui->textBrowser->append("选择走梅林第二列");
        } else {
            Clear();
            ui->textBrowser->setText("当前为三区模式，path对应九宫格er列");
            ui->Button_path2->setStyleSheet(
                "QPushButton {"
                "    background-color: #123456;"
                "    color: white;"
                "}"
            );
            ui->Button_path1->setEnabled(false);
            ui->Button_path3->setEnabled(false);
            threeAreaBuffer.append(static_cast<char>(2));
            ui->textBrowser->append("选择九宫格第二列");
            if (way_flag) ui->textBrowser->append("当前为斜着放");
            else ui->textBrowser->append("当前为竖着放");
        }
    } else {
        reflag = false;
        ui->Button_path2->setStyleSheet(
            "QPushButton {"
            "    background-color: #f0f0f0;"
            "    color: black;"
            "}"
        );
        ui->Button_R1->setEnabled(true);
        ui->Button_R2->setEnabled(true);
        ui->Button_FA->setEnabled(true);
        ui->Button_path1->setEnabled(true);
        ui->Button_path3->setEnabled(true);
        reDataBuffer.clear();
        threeAreaBuffer.clear();
        ui->textBrowser->setText("已退出三区或重试模式");
    }
}


void Widget::on_Button_path3_toggled(bool checked)
{
    if (checked) {
        if(!three_area_flag) {
            reflag = true;
            Clear();
            ui->textBrowser->setText("当前为重试模式，path对应梅林三列");
            ui->Button_path3->setStyleSheet(
                "QPushButton {"
                "    background-color: #3498db;"
                "    color: white;"
                "}"
            );
            ui->Button_R1->setEnabled(false);
            ui->Button_R2->setEnabled(false);
            ui->Button_FA->setEnabled(false);
            ui->Button_path2->setEnabled(false);
            ui->Button_path1->setEnabled(false);
            mode = 2;
            reDataBuffer.append(static_cast<char>(3));
            ui->textBrowser->append("选择走梅林第三列");
        } else {
            Clear();
            ui->textBrowser->setText("当前为三区模式，path对应九宫格三列");
            ui->Button_path3->setStyleSheet(
                "QPushButton {"
                "    background-color: #123456;"
                "    color: white;"
                "}"
            );
            ui->Button_path2->setEnabled(false);
            ui->Button_path1->setEnabled(false);
            threeAreaBuffer.append(static_cast<char>(3));
            ui->textBrowser->append("选择九宫格第三列");
            if (way_flag) ui->textBrowser->append("当前为斜着放");
            else ui->textBrowser->append("当前为竖着放");
        }
    } else {
        reflag = false;
        ui->Button_path3->setStyleSheet(
            "QPushButton {"
            "    background-color: #f0f0f0;"
            "    color: black;"
            "}"
        );
        ui->Button_R1->setEnabled(true);
        ui->Button_R2->setEnabled(true);
        ui->Button_FA->setEnabled(true);
        ui->Button_path2->setEnabled(true);
        ui->Button_path1->setEnabled(true);
        reDataBuffer.clear();
        threeAreaBuffer.clear();
        ui->textBrowser->setText("已退出三区或重试模式");
    }
}

void Widget::on_place_three_area_clicked(bool checked)
{
    if (checked){
        three_area_flag = true;
        ui->textBrowser->setText("已选择三区模式，默认斜着放");
    } else {
        three_area_flag = false;
        ui->textBrowser->setText("已退出三区模式");
    }
}


void Widget::on_way_three_area_clicked(bool checked)
{
    if (checked){
        way_flag = true;
        ui->textBrowser->append("已选择斜着放");
    } else {
        way_flag = false;
        ui->textBrowser->append("已选择竖着放");
    }
}

void Widget::onHandButtonToggled(int id, bool checked)
{
    if (checked) {
        // 取消其他所有按钮
        for (int i = 1; i <= 6; i++) {
            if (i != id) {
                QAbstractButton* btn = handGroup->button(i);
                if (btn) btn->setChecked(false);
            }
        }
        hand_mode_flag = true;
        hand_take = id;
        first_area_flag = true;
        ui->textBrowser->setText(QString("已选择一区模式，取第%1个矛头").arg(id));
    } else {
        // 检查是否还有其他按钮选中
        bool hasChecked = false;
        for (int i = 1; i <= 6; i++) {
            QAbstractButton* btn = handGroup->button(i);
            if (btn && btn->isChecked()) {
                hasChecked = true;
                break;
            }
        }
        if (!hasChecked) {
            hand_mode_flag = false;
            hand_take = 0;
            first_area_flag = false;
            ui->textBrowser->setText("已退出一区模式");
        }
    }
}


#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "udpmodule.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    //窗口设置固定尺寸
    setFixedSize(width(),height());
    //this->resize(1000, 700);

    this->setWindowIcon(QIcon(":/assist-icon/app.svg"));

    //消息列表是只能看不能改
    ui->plainTextEdit_MsgList->setReadOnly(true);

    //发消息框是需要光标
    ui->plainTextEdit_SendMsg->setFocus();

    //默认发送的测试文本消息
    ui->plainTextEdit_SendMsg->setPlainText("龙家军的朋友们，大家好!");

    //ui命令按钮设置
    ui->pushButton_ConServer->setEnabled(false);
    ui->pushButton_DisServer->setEnabled(false);

    //ui->plainTextEdit_SendMsg->setEnabled(false);
    ui->pushButton_SendMsg->setEnabled(false);

    ui->checkBox_AutoTest->setEnabled(false);
    ui->pushButton_CloseListen->setEnabled(false);
    //ui->pushButton_StartListen->setEnabled(false);

    //初始化操作
    tcpsev = new QTcpServer(this);
    connect(tcpsev,&QTcpServer::newConnection,this,&MainWindow::TcpServerConnected);

    QList<QHostAddress>addrList=QNetworkInterface::allAddresses();
    foreach(const QHostAddress &address,addrList){
        if(address.protocol()==QAbstractSocket::IPv4Protocol){
            ui->comboBox_IpAddr->addItem(address.toString());
        }
    }

    //客户端与服务器单选按钮：选择之间切换
    // 客户端单选按钮切换
    connect(ui->radioButton_Client, &QRadioButton::toggled, this, [=](bool isChecked){
        if (isChecked) {
            ClientButtonStateFunc(); // 只有当按钮被点亮时，才执行客户端 UI 切换逻辑
        }
    });

    // 服务器单选按钮切换
    connect(ui->radioButton_Server, &QRadioButton::toggled, this, [=](bool isChecked){
        if (isChecked) {
            ServerButtonStateFunc(); // 只有当按钮被点亮时，才执行服务器 UI 切换逻辑
        }
    });

    connect(&networkclient, &Network::sig_msgReceived, this, [=](QString msg){
        ui->plainTextEdit_MsgList->appendPlainText("\n[Online] 客户端收到消息: " + msg);
    });

    //客户端连接上了，处理连接后的显示信息和按钮
    connect(&networkclient, &Network::sig_connected, this, &MainWindow::HandleConnected);

    connect(&networkclient, &Network::sig_disconnected, this, &MainWindow::HandleDisconnected);

    // 2. 绑定连接失败/超时的信号，处理失败后的显示信息和按钮
    connect(&networkclient, &Network::sig_error, this, &MainWindow::HandleConnectError);

    ui->comboBox_IpAddr->setCurrentText("127.0.0.1");

}

MainWindow::~MainWindow()
{
    delete ui;
}


//检查ip地址是否合法
bool MainWindow::CheckIpAddressIsValid(QString strIpAddress)
{
    //判空
    if(strIpAddress.isEmpty()) return false;

    QStringList list = strIpAddress.split(".");
    if(list.size()!=4) return false;
    for(const auto&c:list){
        int temp = c.toInt();
        if(temp<0||temp>255) return false;
    }

    return true;
}


//如果主界面选择客户端，按钮变化
void MainWindow::ClientButtonStateFunc()
{
        ui->plainTextEdit_MsgList->clear();

        // 客户端专属控件：亮起
        ui->pushButton_ConServer->setEnabled(true);

        // 服务端专属控件：熄灭
        ui->pushButton_StartListen->setEnabled(false);
        ui->pushButton_CloseListen->setEnabled(false);

        // 初始状态下，都没连上，所以断开和发送按钮禁用
        ui->pushButton_DisServer->setEnabled(false);
        ui->pushButton_SendMsg->setEnabled(false);

        //这里先禁了，连接成功后才放开
        ui->plainTextEdit_SendMsg->setEnabled(false);

        ui->checkBox_AutoTest->setChecked(false);
        ui->checkBox_AutoTest->setEnabled(false);
}


void MainWindow::ServerButtonStateFunc()
{
    ui->plainTextEdit_MsgList->clear();

    //客户端相关 全禁
    ui->pushButton_ConServer->setEnabled(false);
    ui->pushButton_DisServer->setEnabled(false);

    //还没客户端连接，发送框和发送按钮全禁
    ui->pushButton_SendMsg->setEnabled(false);
    ui->plainTextEdit_SendMsg->setEnabled(false);
    ui->plainTextEdit_SendMsg->clear();

    //服务端相关，开一关一
    ui->pushButton_StartListen->setEnabled(true);
    ui->pushButton_CloseListen->setEnabled(false);


    //服务端不能使用这个按钮
    ui->checkBox_AutoTest->setChecked(false);
    ui->checkBox_AutoTest->setEnabled(false);

    //networkclient.DisconnectFromHost();//必然已经断开
}


//点击对应按钮，会触发哪些操作
void MainWindow::on_pushButton_StartListen_clicked()
{
    QHostAddress address = QHostAddress(ui->comboBox_IpAddr->currentText());
    int port = ui->spinBox_Port->text().toInt();

    QString strIpAdrs=ui->comboBox_IpAddr->currentText();

    //检测ip的合法性
    if(!CheckIpAddressIsValid(strIpAdrs)){
        QMessageBox::critical(this,"Error","不合法的IP地址！",QMessageBox::Yes);
        //ui->spinBox_Port->setFocus();
        ui->comboBox_IpAddr->setFocus();
        return;
    }


        if(!tcpsev->listen(address,port)){
            ui->plainTextEdit_MsgList->clear();
            ui->plainTextEdit_MsgList->appendPlainText(QString("[系统]: 服务器开启监听失败！"));
        }else{
            ui->plainTextEdit_MsgList->clear();
            ui->plainTextEdit_MsgList->appendPlainText(QString("[系统]: 服务器开启监听成功！"));

            ui->pushButton_StartListen->setEnabled(false);
            ui->pushButton_CloseListen->setEnabled(true);

            //服务端开始营业，绝对不许切回客户端！
            ui->radioButton_Client->setEnabled(false);
        }

}


void MainWindow::on_pushButton_CloseListen_clicked()
{
    if(tcpsev->isListening()){
        tcpsev->close();
        for(auto client:tcpsoclist){
            client->close();
        }
        tcpsoclist.clear();
        ui->plainTextEdit_MsgList->appendPlainText(QString("\n[系统]: 服务端关闭监听!"));
        ui->pushButton_CloseListen->setEnabled(false);
        ui->pushButton_StartListen->setEnabled(true);

        // 服务端彻底空闲，允许用户切换回客户端模式
        ui->radioButton_Client->setEnabled(true);
    }
}


//连接服务器
void MainWindow::on_pushButton_ConServer_clicked()
{
    ui->plainTextEdit_MsgList->clear();//连接服务器之前，数据信息要全部清除

    ui->plainTextEdit_MsgList->appendPlainText("[系统]: 正在连接服务器...");

    ui->pushButton_ConServer->setEnabled(false);
    ui->pushButton_DisServer->setEnabled(true);

    //获取ip和端口
    QString addr = ui->comboBox_IpAddr->currentText();
    quint16 port = ui->spinBox_Port->text().toInt();

    //检测IP地址合法性
    if(!CheckIpAddressIsValid(addr)){
        QMessageBox::critical(this,"Error","不合法的IP地址！",QMessageBox::Yes);
        ui->comboBox_IpAddr->setFocus();
        return;
    }

    //连接服务器端
    networkclient.ClientConnectToServer(addr,QString::number(port));

    //连接过程中，不允许切换 服务端
    ui->radioButton_Server->setEnabled(false);

}

//断开服务器
void MainWindow::on_pushButton_DisServer_clicked()
{

    networkclient.DisconnectFromHost();

}

//关闭应用程序
void MainWindow::on_pushButton_Exit_clicked()
{
    this->close();
}

//发送消息
void MainWindow::on_pushButton_SendMsg_clicked()
{
    QString str = ui->plainTextEdit_SendMsg->toPlainText();
    if(str.isEmpty()){
        QMessageBox::critical(this,"Error","发送的消息不能为空!",QMessageBox::Ok);
        ui->plainTextEdit_SendMsg->setFocus();
        return;
    }else{
        networkclient.ClientSendMsgToServer(str);
    }

    //处理当前日期
    QString strtemp = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");

    QString strTemps;

    bool isClient = ui->radioButton_Client->isChecked();
    if(isClient)
        strTemps=("\n["+strtemp+"]"+"\n客户端发送消息:"+str);
    else
        strTemps=("\n["+strtemp+"]"+"\n服务端发送消息:"+str);

    ui->plainTextEdit_MsgList->appendPlainText(strTemps);
    ui->plainTextEdit_SendMsg->setFocus();

    if(tcpsoclist.size()>1||tcpsoclist.size()<=0) return;

    QTcpSocket* so = tcpsoclist.first();
    so->write(strTemps.toUtf8());

}

//调用udp窗口模块
void MainWindow::on_pushButton_UdpTest_clicked()
{
    UDPModule* udp = new UDPModule(this);
    udp->exec();
}


//有心客户端连接上来了，就执行该槽函数
void MainWindow::TcpServerConnected()
{
    //获取一个连接上来的客户端socket
    tcpsoc = tcpsev->nextPendingConnection();

    // 保护性防御：万一拿到的是空指针，直接退出
    if (!tcpsoc) return;

    //放入客户端的大群
    if(!tcpsoclist.contains(tcpsoc))
        tcpsoclist.append(tcpsoc);

    connect(tcpsoc,&QTcpSocket::readyRead,this,&MainWindow::ReadAllData);
    connect(tcpsoc,&QTcpSocket::disconnected,this,&MainWindow::ClientDisconnected);

    QString strPort = QString::number(tcpsoc->peerPort());
    ui->plainTextEdit_MsgList->clear();
    ui->plainTextEdit_MsgList->appendPlainText("\n[Online]: 新的客户端连接: "+tcpsoc->peerAddress().toString()+":"+strPort+".");

    //iCountReceiveMsg=0;//有新的客户端连接进来
}



void MainWindow::ClientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if(client) {
            QString strMsg = QString("\n[Offline]: 客户端断开连接:(%1:%2)").arg(client->peerAddress().toString()).arg(client->peerPort());
            ui->plainTextEdit_MsgList->appendPlainText(strMsg);

            tcpsoclist.removeOne(client); // 从列表中移除
            client->deleteLater();        // 安全释放内存
        }
}


//读取客户端发来的消息，且原样回复
void MainWindow::ReadAllData()
{
    //++iCountReceiveMsg;
    //获取客户端套接字
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());

    if (!client) {
        return; // 如果强转失败，直接退出，绝不往下走！
    }

    QByteArray buff = client->readAll();
    QString str = QString::fromUtf8(buff);

    //处理当前日期
    QString strtemp = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");

    QString strTemps;
    strTemps="\n["+strtemp+"] "+"收到客户端消息:"+str;
    ui->plainTextEdit_MsgList->appendPlainText(strTemps);

    //读取客户端信息，且原样直接回复
    QString strReturnBackTemp = "[Immediate reply] Server message: "+str;
    QByteArray qbtReturnBackTemp = QByteArray::fromStdString(strReturnBackTemp.toStdString());
    client->write(qbtReturnBackTemp);

    if(tcpsoclist.size()>1) return;

    ui->plainTextEdit_SendMsg->setEnabled(true);
    ui->plainTextEdit_SendMsg->setFocus();
    ui->pushButton_SendMsg->setEnabled(true);
}


//当界面选择客户端，点击自动化测试按钮，点一次开始，点一次结束
void MainWindow::on_checkBox_AutoTest_clicked()
{
    bool cbxStatus=ui->checkBox_AutoTest->isChecked();

    //用户选择自动化测试控件
    if(cbxStatus){
        networkclient.startAutoTest();
        ui->plainTextEdit_SendMsg->setEnabled(false);
        ui->pushButton_SendMsg->setEnabled(false);
    }else{
        networkclient.stopTimerOutFunc();
        ui->plainTextEdit_SendMsg->setEnabled(true);
        ui->pushButton_SendMsg->setEnabled(true);
    }
}


// 当收到 networkclient 转发的 connected 信号时触发
void MainWindow::HandleConnected()
{
    //客户端连接成功
    ui->plainTextEdit_MsgList->appendPlainText("[系统]: 连接服务器成功!");
    ui->pushButton_DisServer->setEnabled(true);

    // 启用发送按钮等...
    ui->plainTextEdit_SendMsg->setEnabled(true);
    ui->plainTextEdit_SendMsg->setFocus();

    ui->pushButton_SendMsg->setEnabled(true);
    ui->checkBox_AutoTest->setEnabled(true);
}

void MainWindow::HandleDisconnected()
{
    ui->plainTextEdit_MsgList->appendPlainText("[系统]: 与服务器断开连接!");
    ui->pushButton_ConServer->setEnabled(true);
    ui->pushButton_DisServer->setEnabled(false);
    // 启用发送按钮等...
    ui->plainTextEdit_SendMsg->setEnabled(false);
    ui->pushButton_SendMsg->setEnabled(false);
    ui->checkBox_AutoTest->setEnabled(false);

    ui->radioButton_Server->setEnabled(true);
}



// 可以额外绑定一个 socket 的 errorOccurred 信号来处理失败
void MainWindow::HandleConnectError(QString error)
{
    ui->plainTextEdit_MsgList->appendPlainText("[系统]: 连接失败或超时: "+error+"!");
    ui->pushButton_ConServer->setEnabled(true); // 恢复连接按钮，允许重试
    ui->pushButton_SendMsg->setEnabled(false);
    ui->plainTextEdit_SendMsg->setEnabled(false);

    ui->radioButton_Server->setEnabled(true);
}

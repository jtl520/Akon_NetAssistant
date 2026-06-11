#include "udpmodule.h"
#include "ui_udpmodule.h"

UDPModule::UDPModule(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UDPModule)
{
    ui->setupUi(this);

    //固定窗口
    setFixedSize(width(),height());

    //new 一个udp
    udpserverobject = new UdpServerClient(this);

    // 【修改点】：整个生命周期只 new 这一次套接字！
    udpserverobject->udp = new QUdpSocket(this);

    //默认测试数据信息
    ui->plainTextEdit_UdpSendMsg->setPlainText("hello udp protocol.");
    ui->plainTextEdit_UdpSendMsg->setEnabled(true);



}

UDPModule::~UDPModule()
{
    delete ui;
}

//启动监听
void UDPModule::on_pushButton_UdpStartListen_clicked()
{
    ui->plainTextEdit_UdpMsgList->clear();

    //获取组合列表框控件IP地址
    QString strIPAddress = ui->comboBox_UdpIpAddr->currentText();
    udpserverobject->udpaddr.setAddress(strIPAddress);

    //绑定本地IP和端口
    int int_port = ui->spinBox_UdpPort->text().toInt();
    udpserverobject->udp->bind(int_port);

    //显示消息
    ui->plainTextEdit_UdpMsgList->appendPlainText("[Prompt:Start listenning.]\n");

    // 先断开之前可能绑定的所有接收信号，防止重复
    udpserverobject->udp->disconnect();
    connect(udpserverobject->udp,&QUdpSocket::readyRead,this,[=]{ReadDatagramInfoFunc(strIPAddress,int_port);});

    //命令按钮切换
    ui->pushButton_UdpStartListen->setEnabled(false);
    ui->pushButton_UdpCloseListen->setEnabled(true);
    ui->pushButton_UdpConServer->setEnabled(false);
}

//关闭监听
void UDPModule::on_pushButton_UdpCloseListen_clicked()
{
    //关闭udp套接字
    // 【修改点】：不再 close/delete，而是释放端口并断开信号
    udpserverobject->udp->abort();
    udpserverobject->udp->disconnect();
    ui->plainTextEdit_UdpMsgList->appendPlainText("[Prompt:close listenning.]\n");

    //命令按钮切换
    ui->pushButton_UdpStartListen->setEnabled(true);
    ui->pushButton_UdpCloseListen->setEnabled(false);
    ui->pushButton_UdpConServer->setEnabled(true);
}


//连接服务
void UDPModule::on_pushButton_UdpConServer_clicked()
{
    if(udpserverobject==nullptr) return;

    ui->plainTextEdit_UdpMsgList->clear();

    //初始化套接字，设置组播地址
    // 【修改点】：清理套接字状态，不再 new
    udpserverobject->udp->abort();
    udpserverobject->udp->disconnect();

    QString strIPAddress = ui->comboBox_UdpIpAddr->currentText();
    quint16 int_port = ui->spinBox_UdpPort->text().toInt();

    // 绑定作为“客户端”的处理槽函数
    connect(udpserverobject->udp, &QUdpSocket::readyRead, this, [=]{ ReadServerDatagramFunc(strIPAddress, int_port); });

    ui->plainTextEdit_UdpMsgList->appendPlainText("[Prompt:Server connection successfully.]\n");

    //命令按钮切换
    ui->pushButton_UdpStartListen->setEnabled(false);
    ui->pushButton_UdpCloseListen->setEnabled(false);
    ui->pushButton_UdpDisServer->setEnabled(true);
    ui->pushButton_UdpSendMsg->setEnabled(true);
    ui->plainTextEdit_UdpSendMsg->setEnabled(true);
}

//断开服务
void UDPModule::on_pushButton_UdpDisServer_clicked()
{
    // 【修改点】：只重置状态，不销毁对象
    udpserverobject->udp->abort();
    udpserverobject->udp->disconnect();

    ui->plainTextEdit_UdpMsgList->appendPlainText("[Prompt:Disconnect from server.]\n");

    //命令按钮切换
    ui->pushButton_UdpStartListen->setEnabled(true);
    ui->pushButton_UdpCloseListen->setEnabled(true);
    ui->pushButton_UdpDisServer->setEnabled(false);
    ui->pushButton_UdpSendMsg->setEnabled(false);
    ui->pushButton_UdpConServer->setEnabled(true);
    ui->plainTextEdit_UdpSendMsg->setEnabled(false);


}

//发送消息
void UDPModule::on_pushButton_UdpSendMsg_clicked()
{
    //处理当前日期
    QString strtemp = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");

    //IP
     QString strIPAddress = ui->comboBox_UdpIpAddr->currentText();
     udpserverobject->udpaddr.setAddress(strIPAddress);
     QHostAddress hostAddress(strIPAddress);

    //端口
    int i_port = ui->spinBox_UdpPort->text().toInt();
    quint16 int_port = i_port;

    //将消息回发给客户端
    QString strtemps = ui->plainTextEdit_UdpSendMsg->toPlainText();
    QByteArray qbtMsg = strtemps.toUtf8();
    udpserverobject->udp->writeDatagram(qbtMsg,hostAddress,int_port);

    ui->plainTextEdit_UdpMsgList->appendPlainText("\n"+strtemp+"\nSending:"+qbtMsg);

}

//退出程序
void UDPModule::on_pushButton_UdpExit_clicked()
{
    this->close();
}

void UDPModule::ReadDatagramInfoFunc(QString strIp, int iport)
{
    //处理当前日期
    QString strtemp = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");

    QByteArray qba_data;
    qba_data.resize(udpserverobject->udp->pendingDatagramSize());

    QHostAddress *hostaddress = new QHostAddress(strIp);
    quint16 int_port=iport;

    while(udpserverobject->udp->hasPendingDatagrams()){
        udpserverobject->udp->readDatagram(qba_data.data(),qba_data.size(),hostaddress,&int_port);
        ui->plainTextEdit_UdpMsgList->appendPlainText("\n"+strtemp+"\nReceive:"+QString::fromLatin1(qba_data));

        //将读取到的数据信息回发给客户端
        QString strtemps = "[Prompt:Server reply Message]:";
        QByteArray qbtMsg = strtemps.toUtf8()+qba_data;

        //将收到的数据报回复到客户端
        udpserverobject->udp->writeDatagram(qbtMsg,*hostaddress,int_port);
        ui->plainTextEdit_UdpMsgList->appendPlainText("send:"+qbtMsg);
    }


}

void UDPModule::ReadServerDatagramFunc(QString strIp, int iport)
{
    QByteArray qba_data;
    qba_data.resize(udpserverobject->udp->pendingDatagramSize());

    QHostAddress *hostaddress = new QHostAddress(strIp);
    quint16 int_port=iport;

    while(udpserverobject->udp->hasPendingDatagrams()){
        udpserverobject->udp->readDatagram(qba_data.data(),qba_data.size(),hostaddress,&int_port);
        ui->plainTextEdit_UdpMsgList->appendPlainText("Receive:"+QString::fromLatin1(qba_data));
    }
}

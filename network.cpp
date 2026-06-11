#include "network.h"


//构造函数
Network::Network(QObject *parent) : QObject(parent)
{
    //初始化这两个成员变量
    socket = new QTcpSocket(this);
    timer = new QTimer(this);

    //关联槽函数 连接 和 断开
    connect(socket,&QTcpSocket::connected,this,&Network::ClientConnectedFunc);
    connect(socket,&QTcpSocket::disconnected,this,&Network::ClientDisconnectedFunc);

    //有数据发来 和 定时器设置的时间到了
    connect(socket,&QTcpSocket::readyRead,this,&Network::ReadServerMsg);
    connect(timer,&QTimer::timeout,this,&Network::startTimerOutFunc);

    // IP 不通、服务器没开）：底层 socket 发出 errorOccurred 信号
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error), this, [=](QAbstractSocket::SocketError err){
        QString errorDetail = socket->errorString();
        emit sig_error(errorDetail);
    });
}

Network::~Network()
{

}

//客户端连接服务器
void Network::ClientConnectToServer(QString ServerIpAddress, QString ServerPort)
{
    quint16 port = ServerPort.toUInt();

        // 如果当前已经连着，先断开重置
        if (socket->state() == QAbstractSocket::ConnectedState) {
            socket->abort();
        }

        // 发起连接动作，瞬间返回，绝不阻塞 UI
        socket->connectToHost(ServerIpAddress, port);
}

//客户端像服务器发送消息
void Network::ClientSendMsgToServer(const QString& data)
{
    //将data的类型转换成QByteArray
    if(socket && socket->state()==QAbstractSocket::ConnectedState){
        socket->write(data.toUtf8());
    }

}

void Network::startAutoTest()
{
    if (!timer->isActive()) {
         timer->start(400); // 启动定时器，每 400 毫秒触发一次
    }
}



//客户端与服务器建立连接
void Network::ClientConnectedFunc()
{
    iCountTestMsg = 0; // 连上时重置计数器
    // 【核心桥梁】：发射自定义信号，通知 MainWindow 界面连上了

    emit sig_connected();
}

void Network::ClientDisconnectedFunc()
{
    //客户端断开，就把定时器也停了
    if (timer->isActive()) {
        timer->stop();
    }
    // 【核心桥梁】：发射自定义信号，通知 MainWindow 界面断开了
    emit sig_disconnected();
}

//主动断开与服务器(远程主机)的连接
void Network::DisconnectFromHost()
{
    if (socket && socket->state() == QAbstractSocket::ConnectedState) {
        socket->disconnectFromHost();
    }
}

//读取服务器发来的消息
void Network::ReadServerMsg()
{
    QByteArray data=socket->readAll();
    QString msg=QString::fromUtf8(data);
    emit sig_msgReceived(msg);
}

//启动定时器自动向服务器发送消息
void Network::startTimerOutFunc()
{
    QString strTemp=QString("\n[Online]: Client automatic testing(%1)").arg(iCountTestMsg);
    ClientSendMsgToServer(strTemp);
    ++iCountTestMsg;
}

void Network::stopTimerOutFunc()
{
    if (timer->isActive()) {
         timer->stop();
    }

}

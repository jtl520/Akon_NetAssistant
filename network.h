#ifndef NETWORK_H
#define NETWORK_H
#include<QObject>
#include<QTcpSocket>
#include<QTimer>
#include<QHostAddress>

#pragma execution_character_set("utf-8")


//这个类充当的是客户端
class Network : public QObject
{
    Q_OBJECT
public:
    explicit Network(QObject *parent = nullptr);

    ~Network();

    //客户端连接服务器函数：ip+port
    void ClientConnectToServer(QString ServerIpAddress,QString ServerPort);

    //客户端向服务器发送消息函数
    void ClientSendMsgToServer(const QString& data);

    // 新增：给外部调用启动定时器用的
    void startAutoTest();

private:
    //客户端的socket套接字
    QTcpSocket *socket=nullptr;

    //定时器
    QTimer *timer=nullptr;

    //统计自动测试发送消息次数
    int iCountTestMsg=0;

public slots:
    //客户端与服务器之间，断开操作消息回馈，即一些槽函数
    //连接成功
    void ClientConnectedFunc();

    //断开
    void ClientDisconnectedFunc();

    //断开与服务器(远程主机)的连接
    void DisconnectFromHost();

    //读取服务器发来的消息
    void ReadServerMsg();

    //启动定时器自动向服务器发送消息
    void startTimerOutFunc();

    //设置停止定时器自动发送消息
    void stopTimerOutFunc();

signals:
    //告诉界面，连上了
    void sig_connected();

    //告诉界面，断开了
    void sig_disconnected();

    //告诉界面，收到新消息了
    void sig_msgReceived(QString msg);

    // 【新增】：告诉界面，连接出错了
    void sig_error(QString error);

};

#endif // NETWORK_H

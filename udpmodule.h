#ifndef UDPMODULE_H
#define UDPMODULE_H
#pragma execution_character_set("utf-8")
#include <QDialog>
#include<QUdpSocket>
#include<QMessageBox>
#include<QDateTime>
#include"udpserverclient.h"

namespace Ui {
class UDPModule;
}

class UDPModule : public QDialog
{
    Q_OBJECT

public:
    explicit UDPModule(QWidget *parent = nullptr);
    ~UDPModule();

private slots:
    void on_pushButton_UdpStartListen_clicked();

    void on_pushButton_UdpCloseListen_clicked();

    void on_pushButton_UdpConServer_clicked();

    void on_pushButton_UdpDisServer_clicked();

    void on_pushButton_UdpSendMsg_clicked();

    void on_pushButton_UdpExit_clicked();

private:
    Ui::UDPModule *ui;

public:
    //UDP服务器
    UdpServerClient * udpserverobject;

public slots:
    //只管启动监听读取消息---服务器
    void ReadDatagramInfoFunc(QString strIp,int iport);

    //连接服务器，读取服务器回复消息---客户端
    void ReadServerDatagramFunc(QString strIp,int iport);

};

#endif // UDPMODULE_H

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#pragma execution_character_set("utf-8")

//TCP Server
#include <QMainWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QNetworkConfigurationManager>
#include <QNetworkInterface>
#include <QMessageBox>
#include <QDateTime>
#include <iostream>
#include <QString>
#include <string>

//TCP Client
#include <QThread>
#include "network.h"

//统计接收消息次数
//static int iCountReceiveMsg=0;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    //检测合法的ip，端口已在控件中进行了限定
    bool CheckIpAddressIsValid(QString strIpAddress);


    //控制客户端与服务器按钮切换
    void ClientButtonStateFunc();
    void ServerButtonStateFunc();

private slots:
    void on_pushButton_StartListen_clicked();

    void on_pushButton_CloseListen_clicked();

    void on_pushButton_ConServer_clicked();

    void on_pushButton_DisServer_clicked();

    void on_pushButton_Exit_clicked();

    void on_pushButton_SendMsg_clicked();

    void on_pushButton_UdpTest_clicked();

    void on_checkBox_AutoTest_clicked();

private:
    Ui::MainWindow *ui;

public:
    //TCP server，用于监听
    QTcpServer* tcpsev=nullptr;

    //用于保存最新连接进来的客户端通信套接字
    QTcpSocket* tcpsoc=nullptr;

    //TCP server上连接的所有的套接字，服务器可以同时连接多个客户端
    QList<QTcpSocket*> tcpsoclist;

    //当用户切换到“客户端”模式时，主要靠它去连接别人的服务器
    Network networkclient;

public slots:
    void TcpServerConnected();
    void ClientDisconnected();
    void ReadAllData();

    void HandleConnected();
    void HandleDisconnected();  // 【新增】专门处理客户端自身断开（无论是主动还是被动）
    void HandleConnectError(QString error);

};
#endif // MAINWINDOW_H

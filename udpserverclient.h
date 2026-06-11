#ifndef UDPSERVERCLIENT_H
#define UDPSERVERCLIENT_H
#include<QObject>
#pragma execution_character_set("utf-8")
#include<QUdpSocket>
#include<QMessageBox>
#include<QHostAddress>


class UdpServerClient : public QObject
{
    Q_OBJECT
public:
    explicit UdpServerClient(QObject *parent = nullptr);

signals:

public:
    QUdpSocket* udp;
    QHostAddress udpaddr;//组播地址
};

#endif // UDPSERVERCLIENT_H

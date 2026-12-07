#ifndef MYTCPSERVER_H
#define MYTCPSERVER_H

#include <QTcpServer>
#include "clientthread.h"

class MyTcpServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit MyTcpServer(QObject *parent = nullptr);

protected:
    // 重写底层函数，直接接管新连接
    void incomingConnection(qintptr socketDescriptor) override;

signals:
    void newClientThread(ClientThread *thread);
};

#endif // MYTCPSERVER_H

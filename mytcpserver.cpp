#include "mytcpserver.h"

MyTcpServer::MyTcpServer(QObject *parent) : QTcpServer(parent)
{
}

void MyTcpServer::incomingConnection(qintptr socketDescriptor)
{
    // 新连接到来，直接创建子线程
    ClientThread *thread = new ClientThread(socketDescriptor);
    // 抛出信号让主窗口处理后续逻辑
    emit newClientThread(thread);
    // 启动子线程
    thread->start();
}

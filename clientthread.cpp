#include "clientthread.h"
#include <QJsonDocument>
#include <QDebug>

ClientThread::ClientThread(qintptr ID, QObject *parent) : QThread(parent)
{
    this->socketDescriptor = ID;
}

void ClientThread::run()
{
    socket = new QTcpSocket();
    if(!socket->setSocketDescriptor(this->socketDescriptor)) {
        qDebug() << "子线程接管 Socket 失败!";
        return;
    }

    // 接收数据（按行读取，完美解决 TCP 粘包/半包问题）
    connect(socket, &QTcpSocket::readyRead, this, [=](){
        while(socket->canReadLine()) {
            QByteArray data = socket->readLine().trimmed();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            if(!doc.isNull() && doc.isObject()) {
                emit jsonReceived(doc.object(), this);
            }
        }
    }, Qt::DirectConnection);

    // 客户端断开连接
    connect(socket, &QTcpSocket::disconnected, this, [=](){
        socket->deleteLater();
        emit clientDisconnected(this);
        exit(0);
    }, Qt::DirectConnection);

    exec();
}

void ClientThread::sendJson(const QJsonObject &json)
{
    if(socket && socket->isOpen()) {
        QJsonDocument doc(json);
        // 发送时加上 \n 作为分隔符
        socket->write(doc.toJson(QJsonDocument::Compact) + "\n");
        socket->flush();
    }
}

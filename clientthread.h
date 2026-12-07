#ifndef CLIENTTHREAD_H
#define CLIENTTHREAD_H

#include <QThread>
#include <QTcpSocket>
#include <QJsonObject>

class ClientThread : public QThread
{
    Q_OBJECT
public:
    explicit ClientThread(qintptr ID, QObject *parent = nullptr);
    void sendJson(const QJsonObject &json);
    QString username;

signals:
    void jsonReceived(const QJsonObject &json, ClientThread *senderThread);
    void clientDisconnected(ClientThread *senderThread);

protected:
    void run() override;

private:
    qintptr socketDescriptor;
    QTcpSocket *socket;
};

#endif // CLIENTTHREAD_H

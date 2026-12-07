#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QLineEdit>
#include <QTextBrowser>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include <QTcpSocket>
#include <QJsonObject>
#include <QJsonArray>
#include <QList>
#include "clientthread.h"
#include "mytcpserver.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    QStackedWidget *stackedWidget;

    // 页面指针
    QWidget *loginPage;
    QWidget *clientPage;
    QWidget *serverPage;

    // 登录页控件
    QLineEdit *ipEdit;
    QLineEdit *nameEdit;

    // 客户端控件
    QTextBrowser *chatBrowser;
    QListWidget *userListWidget;
    QLineEdit *messageEdit;

    // 服务器端控件
    QTextBrowser *serverBrowser;

    // --- 网络与多线程变量 ---
    MyTcpServer *tcpServer = nullptr;
    QList<ClientThread*> clients; // 服务端维护的客户端线程列表

    QTcpSocket *clientSocket = nullptr; // 客户端Socket
    QString myName; // 自己的昵称

    // --- UI 初始化 ---
    QWidget* createLoginPage();
    QWidget* createClientPage();
    QWidget* createServerPage();

    // 服务器端功能
    void processServerMessage(const QJsonObject &json, ClientThread *senderThread);
    void broadcastJson(const QJsonObject &json);
    void broadcastUserList();
    void appendServerLog(const QString &msg);

    // 客户端功能
    void processClientMessage(const QJsonObject &json);

private slots:
    void onLoginClicked();
    void onSendClicked();
    void onExitClicked();
};

#endif // MAINWINDOW_H

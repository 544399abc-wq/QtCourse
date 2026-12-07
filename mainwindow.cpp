#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QJsonDocument>
#include <QDateTime>
#include <QDebug>
#include <QTextCursor>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("袁光宇的聊天室 - 实验4");
    resize(800, 600);

    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);

    loginPage = createLoginPage();
    clientPage = createClientPage();
    serverPage = createServerPage();

    stackedWidget->addWidget(loginPage);   // 0
    stackedWidget->addWidget(clientPage);  // 1
    stackedWidget->addWidget(serverPage);  // 2
    stackedWidget->setCurrentIndex(0);

    // 初始化服务器逻辑
    tcpServer = new MyTcpServer(this);
    connect(tcpServer, &MyTcpServer::newClientThread, this, [=](ClientThread *thread){
        clients.append(thread);
        appendServerLog(QString("新客户端连接，当前总连接数: %1").arg(clients.size()));

        connect(thread, &ClientThread::jsonReceived, this, &MainWindow::processServerMessage);

        connect(thread, &ClientThread::clientDisconnected, this, [=](ClientThread *t){
            appendServerLog(QString("客户端断开: %1").arg(t->username));
            clients.removeOne(t);
            t->deleteLater();
            broadcastUserList();
        });
    });
}

MainWindow::~MainWindow() {}

QWidget* MainWindow::createLoginPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(page);

    QLabel *titleLabel = new QLabel("袁光宇的聊天室 (2024414300123)");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("background-color: #009966; color: white; font-weight: bold; font-size: 20px; padding: 10px;");
    mainLayout->addWidget(titleLabel);

    QWidget *centerWidget = new QWidget;
    QFormLayout *formLayout = new QFormLayout(centerWidget);

    ipEdit = new QLineEdit("127.0.0.1");
    nameEdit = new QLineEdit("shiqi");
    formLayout->addRow("服务器IP地址:", ipEdit);
    formLayout->addRow("昵称:", nameEdit);

    QPushButton *btnLogin = new QPushButton("登录聊天室");
    formLayout->addRow(btnLogin);

    mainLayout->addStretch();
    mainLayout->addWidget(centerWidget, Qt::AlignCenter);
    mainLayout->addStretch();

    QPushButton *btnToServer = new QPushButton("切换至服务器端页面");
    btnToServer->setStyleSheet("color: gray; border: none; text-decoration: underline;");
    mainLayout->addWidget(btnToServer, 0, Qt::AlignBottom | Qt::AlignRight);

    connect(btnLogin, &QPushButton::clicked, this, &MainWindow::onLoginClicked);
    connect(btnToServer, &QPushButton::clicked, [=](){ stackedWidget->setCurrentIndex(2); });

    return page;
}

QWidget* MainWindow::createClientPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *titleLabel = new QLabel("聊天室大厅");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("background-color: #009966; color: white; font-weight: bold; font-size: 20px; padding: 10px;");
    mainLayout->addWidget(titleLabel);

    QHBoxLayout *centerLayout = new QHBoxLayout;
    chatBrowser = new QTextBrowser;
    chatBrowser->setStyleSheet("font-size: 14px;");

    userListWidget = new QListWidget;
    userListWidget->setFixedWidth(150);

    centerLayout->addWidget(chatBrowser);
    centerLayout->addWidget(userListWidget);

    QHBoxLayout *bottomLayout = new QHBoxLayout;
    messageEdit = new QLineEdit;
    messageEdit->setPlaceholderText("输入消息，选中右侧用户可私聊...");
    QPushButton *btnSend = new QPushButton("发送");
    QPushButton *btnExit = new QPushButton("退出");

    bottomLayout->addWidget(messageEdit);
    bottomLayout->addWidget(btnSend);
    bottomLayout->addWidget(btnExit);

    mainLayout->addLayout(centerLayout, 1);
    mainLayout->addLayout(bottomLayout);

    connect(btnSend, &QPushButton::clicked, this, &MainWindow::onSendClicked);
    connect(btnExit, &QPushButton::clicked, this, &MainWindow::onExitClicked);
    connect(messageEdit, &QLineEdit::returnPressed, this, &MainWindow::onSendClicked);

    return page;
}

QWidget* MainWindow::createServerPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(page);

    QLabel *titleLabel = new QLabel("服务器日志");
    titleLabel->setStyleSheet("font-weight: bold; font-size: 16px;");
    mainLayout->addWidget(titleLabel);

    serverBrowser = new QTextBrowser;
    serverBrowser->setStyleSheet("background-color: #F5F5F5; color: black; font-family: Consolas;");
    mainLayout->addWidget(serverBrowser);

    QHBoxLayout *btnLayout = new QHBoxLayout;
    QPushButton *btnStart = new QPushButton("启动服务器");
    QPushButton *btnStop = new QPushButton("停止服务器");
    QPushButton *btnBack = new QPushButton("返回主页");

    btnLayout->addStretch();
    btnLayout->addWidget(btnStart);
    btnLayout->addWidget(btnStop);
    btnLayout->addWidget(btnBack);

    mainLayout->addLayout(btnLayout);

    connect(btnStart, &QPushButton::clicked, [=](){
        if(!tcpServer->isListening()) {
            if(tcpServer->listen(QHostAddress::Any, 8888)) {
                appendServerLog("服务器已启动，监听端口 8888");
                btnStart->setEnabled(false);
                btnStop->setEnabled(true);
            } else {
                appendServerLog("服务器启动失败！端口可能被占用。");
            }
        }
    });

    connect(btnStop, &QPushButton::clicked, [=](){
        if(tcpServer->isListening()) {
            tcpServer->close();
            appendServerLog("服务器已停止。");
            btnStart->setEnabled(true);
            btnStop->setEnabled(false);
        }
    });

    connect(btnBack, &QPushButton::clicked, [=](){ stackedWidget->setCurrentIndex(0); });
    btnStop->setEnabled(false);

    return page;
}

void MainWindow::onLoginClicked() {
    if(clientSocket && clientSocket->state() == QAbstractSocket::ConnectedState) return;

    if(!clientSocket) {
        clientSocket = new QTcpSocket(this);

        connect(clientSocket, &QTcpSocket::connected, this, [=](){
            myName = nameEdit->text().trimmed();
            if(myName.isEmpty()) myName = "匿名用户";

            QJsonObject obj;
            obj["type"] = "login";
            obj["username"] = myName;
            QJsonDocument doc(obj);
            clientSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");

            chatBrowser->append("系统: 已成功连接服务器。");
            stackedWidget->setCurrentIndex(1);
        });

        connect(clientSocket, &QTcpSocket::readyRead, this, [=](){
            // 客户端同样按行读取，防止粘包
            while(clientSocket->canReadLine()) {
                QByteArray data = clientSocket->readLine().trimmed();
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if(!doc.isNull() && doc.isObject()) {
                    processClientMessage(doc.object());
                }
            }
        });

        connect(clientSocket, &QTcpSocket::disconnected, this, [=](){
            QMessageBox::warning(this, "断开", "与服务器的连接已断开！");
            chatBrowser->append("系统: 与服务器断开连接。");
            userListWidget->clear();
            stackedWidget->setCurrentIndex(0);
        });
    }
    chatBrowser->append("系统: 正在连接服务器...");
    clientSocket->connectToHost(ipEdit->text(), 8888);
}

void MainWindow::onSendClicked() {
    QString text = messageEdit->text().trimmed();
    if(text.isEmpty() || !clientSocket || clientSocket->state() != QAbstractSocket::ConnectedState) return;

    QJsonObject obj;
    if(userListWidget->currentItem() != nullptr) {
        obj["type"] = "private";
        obj["receiver"] = userListWidget->currentItem()->text();
        chatBrowser->append("[私聊->" + obj["receiver"].toString() + "] 我 : " + text);
    } else {
        obj["type"] = "message";
        chatBrowser->append("我 : " + text);
    }
    obj["text"] = text;

    QJsonDocument doc(obj);
    clientSocket->write(doc.toJson(QJsonDocument::Compact) + "\n");
    messageEdit->clear();
}

void MainWindow::onExitClicked() {
    if(clientSocket) clientSocket->disconnectFromHost();
}

void MainWindow::processClientMessage(const QJsonObject &json) {
    QString type = json["type"].toString();
    if(type == "userlist") {
        userListWidget->clear();
        QJsonArray arr = json["users"].toArray();
        for(int i=0; i<arr.size(); ++i) {
            QString u = arr[i].toString();
            if(u != myName) userListWidget->addItem(u);
        }
    }
    else if(type == "message") {
        chatBrowser->append(json["sender"].toString() + " : " + json["text"].toString());
    }
    else if(type == "private") {
        chatBrowser->append("[私聊] " + json["sender"].toString() + " : " + json["text"].toString());
    }
}

void MainWindow::processServerMessage(const QJsonObject &json, ClientThread *senderThread) {
    QString type = json["type"].toString();
    if(type == "login") {
        senderThread->username = json["username"].toString();
        appendServerLog(QString("用户上线: %1").arg(senderThread->username));
        broadcastUserList();
    }
    else if(type == "message") {
        appendServerLog(QString("收到公聊消息 [发送者: %1] : %2").arg(senderThread->username).arg(json["text"].toString()));
        QJsonObject forwardObj;
        forwardObj["type"] = "message";
        forwardObj["sender"] = senderThread->username;
        forwardObj["text"] = json["text"].toString();
        appendServerLog("-> 正在将消息广播给所有在线客户端...");
        broadcastJson(forwardObj);
    }
    else if(type == "private") {
        QString receiver = json["receiver"].toString();
        appendServerLog(QString("收到私聊消息 [发送者: %1] -> [接收者: %2] : %3")
                            .arg(senderThread->username).arg(receiver).arg(json["text"].toString()));

        QJsonObject forwardObj;
        forwardObj["type"] = "private";
        forwardObj["sender"] = senderThread->username;
        forwardObj["text"] = json["text"].toString();

        for(ClientThread *client : clients) {
            if(client->username == receiver) {
                client->sendJson(forwardObj);
                appendServerLog(QString("-> 私聊消息已由服务器中转至 %1").arg(receiver));
                break;
            }
        }
    }
}

void MainWindow::broadcastJson(const QJsonObject &json) {
    for(ClientThread *client : clients) {
        client->sendJson(json);
    }
}

void MainWindow::broadcastUserList() {
    QJsonArray userArray;
    for(ClientThread *client : clients) {
        if(!client->username.isEmpty()) userArray.append(client->username);
    }
    QJsonObject obj;
    obj["type"] = "userlist";
    obj["users"] = userArray;
    broadcastJson(obj);
}

void MainWindow::appendServerLog(const QString &msg) {
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss");
    serverBrowser->append(QString("[%1] %2").arg(time).arg(msg));
    // 自动滚动到底部
    serverBrowser->moveCursor(QTextCursor::End);
}

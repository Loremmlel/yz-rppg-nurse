#include "AppController.h"

#include <QMetaObject>

AppController::AppController(QObject *parent)
    : QObject(parent)
      , m_wsClient(std::make_unique<WebSocketClient>())
      , m_wsThread(std::make_unique<QThread>(this))
      , m_mainWindow(std::make_unique<MainWindow>())
      , m_wardService(std::make_unique<WardService>(this)) {
    init();
}

AppController::~AppController() {
    shutdownWebSocket();
}

void AppController::start() {
    m_mainWindow->show();
}

void AppController::init() {
    m_wsClient->moveToThread(m_wsThread.get());

    auto *home = m_mainWindow->homePage();

    // WardService → HomePage：数据就绪后更新 UI
    connect(m_wardService.get(), &WardService::wardListReady,
            home, &HomePage::onWardListReady);

    connect(m_wardService.get(), &WardService::roomsReady,
            home, &HomePage::onRoomsReady);

    connect(m_wardService.get(), &WardService::networkError,
            home, &HomePage::onNetworkError);

    // HomePage → WardService：用户切换病区时拉取对应数据
    connect(home, &HomePage::wardChanged,
            m_wardService.get(), &WardService::fetchRooms);

    // HomePage → WebSocketClient：切换病区即更新订阅
    connect(home, &HomePage::wardChanged,
            m_wsClient.get(), &WebSocketClient::setWardSubscription,
            Qt::QueuedConnection);

    // WebSocketClient → HomePage：连接状态与消息
    connect(m_wsClient.get(), &WebSocketClient::connected,
            home, &HomePage::onWsConnected,
            Qt::QueuedConnection);
    connect(m_wsClient.get(), &WebSocketClient::disconnected,
            home, &HomePage::onWsDisconnected,
            Qt::QueuedConnection);
    connect(m_wsClient.get(), &WebSocketClient::textMessageReceived,
            home, &HomePage::onWsTextMessage,
            Qt::QueuedConnection);
    connect(m_wsClient.get(), &WebSocketClient::errorOccurred,
            home, &HomePage::onNetworkError,
            Qt::QueuedConnection);

    m_wsThread->start();
    QMetaObject::invokeMethod(m_wsClient.get(), &WebSocketClient::connectToServer,
                              Qt::QueuedConnection);

    // 启动后立即获取病区列表
    m_wardService->fetchWardList();
}

void AppController::shutdownWebSocket() {
    if (!m_wsThread || !m_wsThread->isRunning()) {
        return;
    }

    QMetaObject::invokeMethod(m_wsClient.get(), &WebSocketClient::disconnectFromServer,
                              Qt::QueuedConnection);
    m_wsThread->quit();
    m_wsThread->wait();
}


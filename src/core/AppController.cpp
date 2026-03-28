#include "AppController.h"

AppController::AppController(QObject *parent)
    : QObject(parent)
      , m_wsClient(std::make_unique<WebSocketClient>())
      , m_wsThread(std::make_unique<QThread>(this))
      , m_mainWindow(std::make_unique<MainWindow>())
      , m_wardService(std::make_unique<WardService>(this)) {
    init();
}

AppController::~AppController() = default;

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

    // 启动后立即获取病区列表
    m_wardService->fetchWardList();
}

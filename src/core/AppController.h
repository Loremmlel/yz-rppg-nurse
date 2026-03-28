#pragma once
#include <QThread>
#include <memory>

#include "../service/WardService.h"
#include "../ui/MainWindow.h"
#include "../ui/pages/HomePage.h"
#include "../service/WebSocketClient.h"

/**
 * @brief 应用控制器
 *
 * 职责：
 *  - 组装并管理 Service / UI 生命周期
 *  - 将服务层信号连接到 UI 层槽函数
 *  - 作为中介者，隔离各 Service 之间的直接依赖
 */
class AppController : public QObject {
    Q_OBJECT

public:
    explicit AppController(QObject *parent = nullptr);

    ~AppController() override;

    /**
     * @brief 启动应用：建立信号连接并展示主窗口
     */
    void start();

private:
    void init();
    void shutdownWebSocket();

    std::unique_ptr<WebSocketClient> m_wsClient;

    std::unique_ptr<MainWindow>  m_mainWindow;
    std::unique_ptr<WardService> m_wardService;

    std::unique_ptr<QThread> m_wsThread;
};


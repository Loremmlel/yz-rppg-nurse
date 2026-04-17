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
 * 负责在应用启动时装配 UI 与服务层，并维护它们的生命周期。
 *
 * 设计目标：
 * - 将页面层与数据/通信层通过信号槽解耦
 * - 集中管理 WebSocket 子线程，避免界面线程被网络 I/O 阻塞
 * - 统一入口，保证启动顺序与销毁顺序可控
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
    /**
     * @brief 初始化依赖与信号槽绑定。
     *
     * 该方法会将 `WebSocketClient` 移动到独立线程，并打通
     * HomePage -> Service -> HomePage 的数据闭环。
     */
    void init();

    /**
     * @brief 停止 WebSocket 子线程并等待退出。
     *
     * 先在子线程中排队执行主动断连，再退出事件循环，
     * 可以避免对象析构期间残留异步回调。
     */
    void shutdownWebSocket();

    std::unique_ptr<WebSocketClient> m_wsClient;

    std::unique_ptr<MainWindow>  m_mainWindow;
    std::unique_ptr<WardService> m_wardService;

    std::unique_ptr<QThread> m_wsThread;
};


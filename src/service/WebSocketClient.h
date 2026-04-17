#pragma once

#include <QWebSocket>
#include <QTimer>
#include <QUrl>
#include <QJsonObject>
#include "../model/AppConfig.h"

/**
 * @brief 护士站 WebSocket 通信客户端
 *
 * 封装连接生命周期、断线重连、病区订阅与 JSON 消息发送。
 * 上层只需关注业务事件（连接状态/文本消息），无需处理底层 socket 状态机。
 *
 * 线程模型：
 * - 推荐通过 `moveToThread` 运行在专属线程
 * - 外部跨线程调用槽函数时使用 `Qt::QueuedConnection`
 * - 所有状态变量仅在对象线程读写，不额外引入锁
 *
 * 协议约定示例：
 * @code
 * {
 *   "type": "subscribe",
 *   "requestId": "req-12",
 *   "wardCode": "WARD-A"
 * }
 * @endcode
 */
class WebSocketClient : public QObject {
    Q_OBJECT

public:
    explicit WebSocketClient(QObject *parent = nullptr);

    ~WebSocketClient() override;

    /**
     * @brief 当前是否处于已连接状态。
     */
    [[nodiscard]] bool isConnected() const;

public slots:
    /**
     * @brief 建立到服务端的连接。
     *
     * 幂等：若当前正在连接或已连接，则直接返回。
     */
    void connectToServer();

    /**
     * @brief 主动断开连接并停止自动重连。
     */
    void disconnectFromServer();

    /**
     * @brief 发送文本消息。
     * @param message 序列化后的文本帧（通常为 JSON）
     */
    void sendTextMessage(const QString &message) const;

    /**
     * @brief 更新病区订阅目标。
     * @param wardCode 目标病区编码
     *
     * 若当前已连接，会自动发送 `unsubscribe(old)` 与 `subscribe(new)`。
     */
    void setWardSubscription(const QString &wardCode);

    /**
     * @brief 发送应用层心跳（可选）。
     * @param ts 毫秒时间戳
     */
    void sendPing(qint64 ts);

    /**
     * @brief 响应配置变化并在必要时重连。
     */
    void onConfigChanged(const AppConfig &config);

signals:
    /**
     * @brief WebSocket 已连接。
     */
    void connected();

    /**
     * @brief WebSocket 已断开。
     */
    void disconnected();

    /**
     * @brief 收到服务端文本帧。
     */
    void textMessageReceived(const QString &message);

    /**
     * @brief 底层网络错误。
     */
    void errorOccurred(const QString &errorString);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString &message);
    void onError(QAbstractSocket::SocketError error);

    /**
     * @brief 退避定时器触发时尝试重连。
     */
    void attemptReconnect();

private:
    /** @brief 依据当前 host/port 构建 ws/wss 地址。 */
    [[nodiscard]] QUrl buildUrl() const;

    /** @brief 发送 JSON 对象（内部统一序列化入口）。 */
    void sendJsonObject(const QJsonObject &obj) const;

    /** @brief 生成单调递增 requestId（req-1, req-2...）。 */
    [[nodiscard]] QString nextRequestId();

    /** @brief 发送 subscribe 消息。 */
    void sendSubscribe(const QString &wardCode);

    /** @brief 发送 unsubscribe 消息。 */
    void sendUnsubscribe(const QString &wardCode);

    void logDropped(const QString &what) const; ///< 限速日志：未连接时丢弃消息

    QWebSocket *m_socket{nullptr};
    QTimer *m_reconnectTimer{nullptr};

    QString m_host;
    quint16 m_port{0};
    mutable int m_dropLogSuppressed{0}; ///< 被抑制的丢弃日志计数
    mutable qint64 m_lastDropLogMs{0}; ///< 上次打印丢弃日志的时间戳（ms）
    static constexpr int k_dropLogIntervalMs{5000}; ///< 丢弃日志最小打印间隔

    bool m_userDisconnected{false}; ///< 区分主动断开与意外掉线，避免主动断开后触发重连
    bool m_connectingInProgress{false}; ///< 防止连接尝试期间重复 open()
    int m_reconnectAttempts{0}; ///< 连续重连次数，用于指数退避
    QString m_targetWardCode;
    qint64 m_requestSeq{0};
    static constexpr int k_reconnectBaseMs{2000}; ///< 基础重连间隔（毫秒）
    static constexpr int k_reconnectMaxMs{60000}; ///< 最大重连间隔（毫秒）
};
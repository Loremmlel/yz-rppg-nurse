#pragma once
#include <QWidget>
#include <QComboBox>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QFrame>
#include <QGridLayout>
#include <QTimer>
#include <QVector>
#include <QHash>
#include <QJsonObject>

#include "../../model/Room.h"
#include "AlarmStateStore.h"
#include "../widgets/AlertCard.h"
#include "../widgets/BedCard.h"

class QResizeEvent;

/**
 * @brief 主页
 *
 * 护士站核心页面，负责承载病区监视、实时生命体征展示与警报面板。
 *
 * 页面采用“静态基线 + 实时覆盖”模式：
 * - 静态基线来自 REST 的 `Room/Bed` 数据
 * - 实时覆盖来自 WS 的 `snapshot` / `vitals.batch_update`
 *
 * 消息流示例：
 * @code
 * HomePage::wardChanged("WARD-A")
 *   -> WardService::fetchRooms("WARD-A")
 *   -> WebSocketClient::setWardSubscription("WARD-A")
 * @endcode
 */
class HomePage : public QWidget {
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);

public slots:
    /**
     * @brief 更新病区下拉列表
     * @param wardCodes 病区代码列表
     */
    void onWardListReady(const QStringList &wardCodes);

    /**
     * @brief 更新病房卡片
     * @param wardCode 病区代码（用于校验是否为当前选中病区）
     * @param rooms 病房数据
     */
    void onRoomsReady(const QString &wardCode, const QVector<Room> &rooms);

    /**
     * @brief 显示网络错误提示
     */
    void onNetworkError(const QString &message);

    /** @brief WS 连接建立后刷新顶部状态。 */
    void onWsConnected();

    /** @brief WS 断开后刷新状态并清空当前病区警报。 */
    void onWsDisconnected();

    /**
     * @brief 处理服务端文本消息分发。
     * @param message JSON 文本帧
     */
    void onWsTextMessage(const QString &message);

signals:
    /**
     * @brief 用户切换病区时发出
     */
    void wardChanged(const QString &wardCode);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void initUI();
    void updateClock();

    /**
     * @brief 设置 WS 状态文案与状态属性并刷新样式。
     */
    void setWsStatus(const QString &text, const QString &state);

    /**
     * @brief 使用当前病房数据重建床位卡片网格。
     */
    void renderBedCards(const QVector<Room> &rooms);

    /** @brief 构建单张床位卡片并应用实时覆盖值。 */
    BedCard *buildBedCard(const QString &roomNo, const Bed &bed);

    /**
     * @brief 将实时缓存覆盖到基线床位对象。
     */
    [[nodiscard]] Bed mergeRealtime(const Bed &baseBed) const;

    /**
     * @brief 仅刷新可见且受影响的床位卡片。
     */
    void applyRealtimeToVisibleBeds(const QVector<long long> &changedBedIds) const;

    /** @brief 处理全量快照并重建实时缓存版本。 */
    void handleSnapshot(const QJsonObject &obj);

    /**
     * @brief 处理增量批更新并校验版本连续性。
     *
     * 当检测到版本断档时会重新触发 `wardChanged` 以走重订阅与重拉链路。
     */
    void handleBatchUpdate(const QJsonObject &obj);

    /** @brief 基于 `AlarmStateStore` 当前状态渲染警报面板。 */
    void renderAlarmCards();
    void clearAlertCards();

    /** @brief 清空警报状态并刷新 UI。 */
    void resetAlarmState();

    QComboBox *m_wardSelector = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_wsStatusLabel = nullptr;
    QLabel *m_bellLabel = nullptr;

    QScrollArea *m_monitorScrollArea = nullptr;
    QWidget *m_monitorContent = nullptr;
    QGridLayout *m_monitorGrid = nullptr;
    QLabel *m_emptyHint = nullptr;

    QWidget *m_alertListContainer = nullptr;
    QVBoxLayout *m_alertListLayout = nullptr;

    QTimer *m_clockTimer = nullptr;
    QVector<BedCard *> m_monitorCards;
    QVector<AlertCard *> m_alertCards;
    QVector<Room> m_currentRooms;
    QHash<long long, BedCard *> m_bedCardsById;
    QHash<long long, Bed> m_baseBedsById;
    QHash<long long, QString> m_bedDisplayById;

    struct RealtimeVitals {
        double hr = -1.0;
        double sqi = -1.0;
        QString eventTime;
    };

    QString m_currentWardCode;
    qint64 m_currentWardVersion = -1;
    QHash<long long, RealtimeVitals> m_realtimeByBedId;
    AlarmStateStore m_alarmState;
};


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
#include <QSet>
#include <QJsonObject>

#include "../../model/Room.h"
#include "../widgets/AlertCard.h"
#include "../widgets/BedCard.h"

class QResizeEvent;

/**
 * @brief 主页
 *
 * 职责：
 *  - 顶部状态栏：Logo / 病区切换 / 时钟 / 连接状态 / 警报提示
 *  - 主体区：左侧床位监视卡片网格 + 右侧警报面板
 *
 * 数据由 AppController 通过槽函数推入。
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

    void onWsConnected();
    void onWsDisconnected();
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
    void setWsStatus(const QString &text, const QString &state);
    void renderBedCards(const QVector<Room> &rooms);
    BedCard *buildBedCard(const QString &roomNo, const Bed &bed);
    [[nodiscard]] Bed mergeRealtime(const Bed &baseBed) const;
    void applyRealtimeToVisibleBeds(const QVector<long long> &changedBedIds) const;
    void handleSnapshot(const QJsonObject &obj);
    void handleBatchUpdate(const QJsonObject &obj);
    void handleAlarmTrigger(const QJsonObject &obj);
    void handleAlarmResolve(const QJsonObject &obj);
    void renderAlarmCards();
    void clearAlertCards();
    void clearActiveAlarms();
    QString buildAlarmKey(const QJsonObject &obj) const;
    QString buildAlarmFingerprint(const QString &key, const QString &type, const QString &timestamp) const;
    QString alarmLevelForType(const QString &type, const QString &alarmType) const;
    QString alarmTypeDisplayName(const QString &alarmType) const;
    QString bedDisplayCode(long long bedId) const;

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

    struct AlarmItem {
        QString key;
        QString type;
        QString wardCode;
        long long bedId = 0;
        QString alarmType;
        QString message;
        QString timestamp;
    };

    QHash<QString, AlarmItem> m_activeAlarmsByKey;
    QSet<QString> m_seenAlarmFingerprints;
};


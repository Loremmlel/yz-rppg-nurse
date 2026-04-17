#pragma once

#include <QHash>
#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QVector>
#include <QtGlobal>

struct AlarmDisplayItem {
    QString level;
    QString title;
    QString detail;
    QString timestamp;
};

/**
 * @brief 警报状态聚合器（纯内存状态）。
 *
 * 用于承接 WS 推送的 `alarm.trigger` / `alarm.resolve` 事件，维护当前病区的活跃警报。
 *
 * 去重策略：
 * - 主键优先使用 `alarmEventId`
 * - 无事件 ID 时回退到 `bedId + alarmType`
 * - 再叠加 `key|type|timestamp` 指纹避免重复消费同一条事件
 */
class AlarmStateStore {
public:
    /**
     * @brief 切换当前病区并清空旧病区状态。
     */
    void setCurrentWard(const QString &wardCode);

    /**
     * @brief 设置床位显示文案映射（如 1203-2）。
     */
    void setBedDisplayMap(const QHash<long long, QString> &bedDisplayById);

    /**
     * @brief 消费一条警报事件。
     * @return 当活跃警报集合发生变化时返回 true（UI 需要重绘）
     */
    bool ingestEvent(const QJsonObject &obj);

    /** @brief 清空活跃警报与去重指纹。 */
    void clear();

    /** @brief 当前活跃警报数量。 */
    [[nodiscard]] qsizetype activeCount() const;

    /**
     * @brief 构建用于 UI 展示的警报列表（按时间倒序）。
     */
    [[nodiscard]] QVector<AlarmDisplayItem> buildDisplayItems() const;

private:
    struct AlarmItem {
        QString key;
        QString type;
        QString wardCode;
        long long bedId = 0;
        QString alarmType;
        QString message;
        QString timestamp;
    };

    /**
     * @brief 生成警报业务 key。
     *
     * 示例：
     * - 有 alarmEventId: `id:10086`
     * - 无 alarmEventId: `fallback:bedId:alarmType`
     */
    [[nodiscard]] static QString buildAlarmKey(const QJsonObject &obj);

    /** @brief 将业务类型映射为 UI 级别。 */
    [[nodiscard]] static QString alarmLevelForType(const QString &type, const QString &alarmType);

    /** @brief 将 alarmType 转换为用户可读文本。 */
    [[nodiscard]] static QString alarmTypeDisplayName(const QString &alarmType);

    /** @brief 获取床位显示码，缺失时降级为“{id}床”。 */
    [[nodiscard]] QString bedDisplayCode(long long bedId) const;

    QString m_currentWardCode;
    QHash<long long, QString> m_bedDisplayById;
    QHash<QString, AlarmItem> m_activeAlarmsByKey;
    QSet<QString> m_seenAlarmFingerprints;
};


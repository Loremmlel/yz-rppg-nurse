#pragma once

#include <QHash>
#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QVector>

struct AlarmDisplayItem {
    QString level;
    QString title;
    QString detail;
    QString timestamp;
};

class AlarmStateStore {
public:
    void setCurrentWard(const QString &wardCode);
    void setBedDisplayMap(const QHash<long long, QString> &bedDisplayById);

    // Returns true when active alarm state changed and UI should re-render.
    bool ingestEvent(const QJsonObject &obj);

    void clear();
    [[nodiscard]] int activeCount() const;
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

    [[nodiscard]] QString buildAlarmKey(const QJsonObject &obj) const;
    [[nodiscard]] QString buildAlarmFingerprint(const QString &key,
                                                const QString &type,
                                                const QString &timestamp) const;
    [[nodiscard]] QString alarmLevelForType(const QString &type, const QString &alarmType) const;
    [[nodiscard]] QString alarmTypeDisplayName(const QString &alarmType) const;
    [[nodiscard]] QString bedDisplayCode(long long bedId) const;

    QString m_currentWardCode;
    QHash<long long, QString> m_bedDisplayById;
    QHash<QString, AlarmItem> m_activeAlarmsByKey;
    QSet<QString> m_seenAlarmFingerprints;
};


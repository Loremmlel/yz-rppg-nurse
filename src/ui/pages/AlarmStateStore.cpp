#include "AlarmStateStore.h"

#include <algorithm>

#include "../../util/TimeFormatUtil.h"

void AlarmStateStore::setCurrentWard(const QString &wardCode) {
    if (m_currentWardCode == wardCode) {
        return;
    }
    m_currentWardCode = wardCode;
    clear();
}

void AlarmStateStore::setBedDisplayMap(const QHash<long long, QString> &bedDisplayById) {
    m_bedDisplayById = bedDisplayById;
}

bool AlarmStateStore::ingestEvent(const QJsonObject &obj) {
    const QString wardCode = obj.value(QStringLiteral("wardCode")).toString();
    if (wardCode != m_currentWardCode || wardCode.isEmpty()) {
        return false;
    }

    const QString type = obj.value(QStringLiteral("type")).toString();
    if (type != QStringLiteral("alarm.trigger") && type != QStringLiteral("alarm.resolve")) {
        return false;
    }

    const QString key = buildAlarmKey(obj);
    const QString timestamp = obj.value(QStringLiteral("timestamp")).toString();
    if (key.isEmpty() || timestamp.isEmpty()) {
        return false;
    }

    const QString fingerprint = buildAlarmFingerprint(key, type, timestamp);
    if (m_seenAlarmFingerprints.contains(fingerprint)) {
        return false;
    }
    m_seenAlarmFingerprints.insert(fingerprint);

    if (type == QStringLiteral("alarm.resolve")) {
        return m_activeAlarmsByKey.remove(key) > 0;
    }

    AlarmItem item;
    item.key = key;
    item.type = type;
    item.wardCode = wardCode;
    item.bedId = static_cast<long long>(obj.value(QStringLiteral("bedId")).toDouble());
    item.alarmType = obj.value(QStringLiteral("alarmType")).toString();
    item.message = obj.value(QStringLiteral("message")).toString();
    item.timestamp = timestamp;

    m_activeAlarmsByKey.insert(key, item);
    return true;
}

void AlarmStateStore::clear() {
    m_activeAlarmsByKey.clear();
    m_seenAlarmFingerprints.clear();
}

int AlarmStateStore::activeCount() const {
    return m_activeAlarmsByKey.size();
}

QVector<AlarmDisplayItem> AlarmStateStore::buildDisplayItems() const {
    QVector<AlarmItem> alarms = m_activeAlarmsByKey.values();
    std::sort(alarms.begin(), alarms.end(), [](const AlarmItem &lhs, const AlarmItem &rhs) {
        return lhs.timestamp > rhs.timestamp;
    });

    QVector<AlarmDisplayItem> items;
    items.reserve(alarms.size());
    for (const AlarmItem &alarm : alarms) {
        AlarmDisplayItem item;
        item.level = alarmLevelForType(alarm.type, alarm.alarmType);
        item.title = QStringLiteral("%1 | %2")
            .arg(bedDisplayCode(alarm.bedId), alarmTypeDisplayName(alarm.alarmType));
        item.detail = QStringLiteral("%1 | %2")
            .arg(util::formatIso8601ToLocalTime(alarm.timestamp, QStringLiteral("yyyy-MM-dd HH:mm:ss")),
                 alarm.message);
        item.timestamp = alarm.timestamp;
        items.append(item);
    }
    return items;
}

QString AlarmStateStore::buildAlarmKey(const QJsonObject &obj) const {
    if (obj.contains(QStringLiteral("alarmEventId")) && !obj.value(QStringLiteral("alarmEventId")).isNull()) {
        return QStringLiteral("id:%1")
            .arg(static_cast<qlonglong>(obj.value(QStringLiteral("alarmEventId")).toDouble()));
    }

    const QString alarmType = obj.value(QStringLiteral("alarmType")).toString();
    if (alarmType.isEmpty()) {
        return {};
    }

    if (!obj.contains(QStringLiteral("bedId")) || obj.value(QStringLiteral("bedId")).isNull()) {
        return {};
    }

    const qlonglong bedId = static_cast<qlonglong>(obj.value(QStringLiteral("bedId")).toDouble(-1));
    if (bedId < 0) {
        return {};
    }

    return QStringLiteral("fallback:%1:%2").arg(bedId).arg(alarmType);
}

QString AlarmStateStore::buildAlarmFingerprint(const QString &key,
                                               const QString &type,
                                               const QString &timestamp) const {
    return QStringLiteral("%1|%2|%3").arg(key, type, timestamp);
}

QString AlarmStateStore::alarmLevelForType(const QString &type, const QString &alarmType) const {
    if (type == QStringLiteral("alarm.resolve")) {
        return QStringLiteral("info");
    }
    if (alarmType == QStringLiteral("LOW_SQI")) {
        return QStringLiteral("warning");
    }
    return QStringLiteral("critical");
}

QString AlarmStateStore::alarmTypeDisplayName(const QString &alarmType) const {
    if (alarmType == QStringLiteral("TACHYCARDIA")) {
        return QStringLiteral("心动过速");
    }
    if (alarmType == QStringLiteral("BRADYCARDIA")) {
        return QStringLiteral("心动过缓");
    }
    if (alarmType == QStringLiteral("LOW_SQI")) {
        return QStringLiteral("信号质量差");
    }
    if (alarmType == QStringLiteral("DEVICE_OFFLINE")) {
        return QStringLiteral("设备离线");
    }
    return alarmType;
}

QString AlarmStateStore::bedDisplayCode(long long bedId) const {
    const auto it = m_bedDisplayById.constFind(bedId);
    if (it != m_bedDisplayById.constEnd()) {
        return it.value();
    }
    return QStringLiteral("%1床").arg(bedId);
}


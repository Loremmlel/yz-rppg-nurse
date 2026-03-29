#pragma once

#include <QDateTime>
#include <QString>

namespace util {

inline QString formatIso8601ToLocalTime(const QString &isoTime,
                                        const QString &pattern = QStringLiteral("HH:mm:ss")) {
    QDateTime eventTime = QDateTime::fromString(isoTime, Qt::ISODateWithMs);
    if (!eventTime.isValid()) {
        eventTime = QDateTime::fromString(isoTime, Qt::ISODate);
    }
    if (!eventTime.isValid()) {
        return isoTime;
    }
    return eventTime.toLocalTime().toString(pattern);
}

} // namespace util


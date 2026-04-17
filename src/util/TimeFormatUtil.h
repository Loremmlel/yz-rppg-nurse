#pragma once

#include <QDateTime>
#include <QString>

namespace util {

/**
 * @brief 将 ISO8601 时间字符串格式化为本地时间文本。
 * @param isoTime ISO8601 时间（支持带毫秒与不带毫秒）
 * @param pattern 输出格式，默认 `HH:mm:ss`
 * @return 格式化后的本地时间；解析失败时返回原始字符串
 */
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


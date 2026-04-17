#pragma once
#include <QString>
#include <QJsonObject>
#include <optional>

#include "Patient.h"

/**
 * @brief 床位状态枚举，与服务端 status 字段对应
 */
enum class BedStatus {
    Empty,
    Occupied,
    Online,
    Maintaining,
    Reserved,
    Unknown
};

/**
 * @brief 将服务端字符串转为枚举
 *
 * 说明：保留 Unknown 分支，兼容后端新增状态值时的前向兼容。
 */
inline BedStatus bedStatusFromString(const QString &s) {
    if (s == "EMPTY")       return BedStatus::Empty;
    if (s == "OCCUPIED")    return BedStatus::Occupied;
    if (s == "ONLINE")      return BedStatus::Online;
    if (s == "MAINTAINING") return BedStatus::Maintaining;
    if (s == "RESERVED")    return BedStatus::Reserved;
    return BedStatus::Unknown;
}

/**
 * @brief 将枚举转为用于显示的中文文本
 */
inline QString bedStatusDisplayText(BedStatus status) {
    switch (status) {
        case BedStatus::Empty:       return QStringLiteral("空床");
        case BedStatus::Occupied:    return QStringLiteral("在住");
        case BedStatus::Online:      return QStringLiteral("在线");
        case BedStatus::Maintaining: return QStringLiteral("维护中");
        case BedStatus::Reserved:    return QStringLiteral("已预约");
        default:                     return QStringLiteral("未知");
    }
}

/**
 * @brief 床位信息，对应服务端 BedDetailDto
 *
 * rPPG 指标 (hr / sqi) 由实时推送填充，
 * 默认 -1 表示尚无数据。
 */
struct Bed {
    long long               id = 0;
    QString                 bedNo;
    QString                 deviceSn;
    BedStatus               status = BedStatus::Unknown;
    std::optional<Patient>  currentPatient;

    // rPPG 指标占位 —— 后续由实时推送填充
    double hr  = -1.0;
    double sqi = -1.0;
    double hrv = -1.0; // 兼容旧逻辑，逐步迁移到 sqi

    /**
     * @brief 从 JSON 对象构造
     *
     * 指标字段缺失或为 null 时，统一回退到 -1，表示暂无可用数据。
     */
    static Bed fromJson(const QJsonObject &obj) {
        Bed b;
        // 统一处理“字段缺失/null”的情况，避免每个指标重复写判空逻辑。
        const auto readMetricOrDefault = [&obj](const char *key, double fallback) {
            if (!obj.contains(key) || obj.value(key).isNull()) {
                return fallback;
            }
            return obj.value(key).toDouble(fallback);
        };

        b.id       = static_cast<long long>(obj.value("id").toDouble());
        b.bedNo    = obj.value("bedNo").toString();
        b.deviceSn = obj.value("deviceSn").toString();
        b.status   = bedStatusFromString(obj.value("status").toString());
        b.hr       = readMetricOrDefault("hr", -1.0);
        b.sqi      = readMetricOrDefault("sqi", -1.0);
        b.hrv      = readMetricOrDefault("hrv", b.sqi);

        if (obj.contains("currentPatient") && !obj.value("currentPatient").isNull()) {
            b.currentPatient = Patient::fromJson(obj.value("currentPatient").toObject());
        }
        return b;
    }
};


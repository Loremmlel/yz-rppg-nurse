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
    Maintaining,
    Reserved,
    Unknown
};

/**
 * @brief 将服务端字符串转为枚举
 */
inline BedStatus bedStatusFromString(const QString &s) {
    if (s == "EMPTY")       return BedStatus::Empty;
    if (s == "OCCUPIED")    return BedStatus::Occupied;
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
    double rr  = -1.0;
    double hrv = -1.0; // 兼容旧逻辑，逐步迁移到 sqi

    /**
     * @brief 从 JSON 对象构造
     */
    static Bed fromJson(const QJsonObject &obj) {
        Bed b;
        b.id       = static_cast<long long>(obj.value("id").toDouble());
        b.bedNo    = obj.value("bedNo").toString();
        b.deviceSn = obj.value("deviceSn").toString();
        b.status   = bedStatusFromString(obj.value("status").toString());

        if (obj.contains("currentPatient") && !obj.value("currentPatient").isNull()) {
            b.currentPatient = Patient::fromJson(obj.value("currentPatient").toObject());
        }
        return b;
    }
};


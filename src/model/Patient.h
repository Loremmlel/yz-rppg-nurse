#pragma once
#include <QString>
#include <QJsonObject>

/**
 * @brief 患者简要信息，对应服务端 PatientBriefDto
 */
struct Patient {
    long long id = 0;
    QString   name;
    QString   gender;

    /**
     * @brief 从 JSON 对象构造
     * @param obj 服务端患者 JSON
     * @return 解析后的 Patient
     */
    static Patient fromJson(const QJsonObject &obj) {
        Patient p;
        p.id     = static_cast<long long>(obj.value("id").toDouble());
        p.name   = obj.value("name").toString();
        p.gender = obj.value("gender").toString();
        return p;
    }
};


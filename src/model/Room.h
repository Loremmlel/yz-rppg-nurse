#pragma once
#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>

#include "Bed.h"

/**
 * @brief 病房信息，对应服务端 RoomDto
 */
struct Room {
    QString      roomNo;
    QVector<Bed> beds;

    /**
     * @brief 从 JSON 对象构造
     */
    static Room fromJson(const QJsonObject &obj) {
        Room r;
        r.roomNo = obj.value("roomNo").toString();

        const auto bedsArr = obj.value("beds").toArray();
        r.beds.reserve(bedsArr.size());
        for (const auto &val : bedsArr) {
            r.beds.append(Bed::fromJson(val.toObject()));
        }
        return r;
    }
};


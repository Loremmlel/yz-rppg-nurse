#pragma once
#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>

#include "Room.h"

/**
 * @brief 病区信息，对应服务端 WardDto
 */
struct Ward {
    QString       wardCode;
    QVector<Room> rooms;

    /**
     * @brief 从 JSON 对象构造
     * @param obj 服务端病区 JSON
     * @return 解析后的 Ward
     */
    static Ward fromJson(const QJsonObject &obj) {
        Ward w;
        w.wardCode = obj.value("wardCode").toString();

        const auto roomsArr = obj.value("rooms").toArray();
        // 预分配容量可减少 append 时的扩容开销。
        w.rooms.reserve(roomsArr.size());
        for (const auto &val : roomsArr) {
            w.rooms.append(Room::fromJson(val.toObject()));
        }
        return w;
    }
};


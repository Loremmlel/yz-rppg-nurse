#include "WardService.h"
#include "ApiClient.h"

#include <QJsonDocument>
#include <QJsonObject>

WardService::WardService(QObject *parent)
    : QObject(parent)
    , m_apiClient(ApiClient::instance()) {
}

void WardService::fetchWardList() {
    m_apiClient->getJson(
        QStringLiteral("/api/wards/list"),
        [this](const QJsonDocument &doc) {
        QStringList codes;
        // 列表接口只关心 wardCode，按轻量模型解析可降低耦合。
        for (const auto &val : doc.array()) {
            // 每个元素是 WardBriefDto { wardCode }
            codes.append(val.toObject().value("wardCode").toString());
        }
        emit wardListReady(codes);
    },
        [this](const QString &errorMessage) {
            emit networkError(QStringLiteral("获取病区列表失败: %1").arg(errorMessage));
        });
}

void WardService::fetchRooms(const QString &wardCode) {
    m_apiClient->getJson(
        QStringLiteral("/api/wards/%1/rooms").arg(wardCode),
        [this, wardCode](const QJsonDocument &doc) {
        QVector<Room> rooms;
        for (const auto &val : doc.array()) {
            rooms.append(Room::fromJson(val.toObject()));
        }
        emit roomsReady(wardCode, rooms);
    },
        [this, wardCode](const QString &errorMessage) {
            // 保留 wardCode，便于 UI 在错误提示中定位失败病区。
            emit networkError(QStringLiteral("获取病房数据失败 [%1]: %2")
                                  .arg(wardCode, errorMessage));
        });
}


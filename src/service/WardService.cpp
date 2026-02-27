#include "WardService.h"
#include "ConfigService.h"

#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

WardService::WardService(QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent), m_nam(nam) {}

void WardService::fetchWardList() {
    const auto url = ConfigService::instance()->config().baseUrl()
                     + QStringLiteral("/api/wards/list");

    auto *reply = m_nam->get(QNetworkRequest(QUrl(url)));

    // 请求完成后解析 JSON 数组 → QStringList
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(
                QStringLiteral("获取病区列表失败: %1").arg(reply->errorString()));
            return;
        }

        const auto doc = QJsonDocument::fromJson(reply->readAll());
        QStringList codes;
        for (const auto &val : doc.array()) {
            // 每个元素是 WardBriefDto { wardCode }
            codes.append(val.toObject().value("wardCode").toString());
        }
        emit wardListReady(codes);
    });
}

void WardService::fetchRooms(const QString &wardCode) {
    const auto url = ConfigService::instance()->config().baseUrl()
                     + QStringLiteral("/api/wards/%1/rooms").arg(wardCode);

    auto *reply = m_nam->get(QNetworkRequest(QUrl(url)));

    // 捕获 wardCode 以便在信号中回传
    connect(reply, &QNetworkReply::finished, this, [this, reply, wardCode]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit networkError(
                QStringLiteral("获取病房数据失败 [%1]: %2")
                    .arg(wardCode, reply->errorString()));
            return;
        }

        const auto doc = QJsonDocument::fromJson(reply->readAll());
        QVector<Room> rooms;
        for (const auto &val : doc.array()) {
            rooms.append(Room::fromJson(val.toObject()));
        }
        emit roomsReady(wardCode, rooms);
    });
}


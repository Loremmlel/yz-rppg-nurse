#include "ApiClient.h"

#include "ConfigService.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this)) {
    onConfigChanged();

    // 监听配置变化并刷新 Base URL，避免页面层感知网络地址更新细节。
    connect(ConfigService::instance(), &ConfigService::configChanged,
            this, [this](const AppConfig &) {
                onConfigChanged();
            });
}

ApiClient *ApiClient::instance() {
    static ApiClient s_instance;
    return &s_instance;
}

QUrl ApiClient::buildUrl(const QString &path) const {
    const auto normalizedPath = path.startsWith('/') ? path : QStringLiteral("/") + path;
    return {m_baseUrl + normalizedPath};
}

void ApiClient::getJson(const QString &path,
                        const SuccessCallback &onSuccess,
                        const ErrorCallback &onError) {
    const QUrl url = buildUrl(path);
    auto *reply = m_nam->get(QNetworkRequest(url));

    connect(reply, &QNetworkReply::finished, this, [reply, onSuccess, onError]() {
        // finished 后统一 deleteLater，避免同步删除触发重入问题。
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            if (onError) {
                onError(reply->errorString());
            }
            return;
        }

        const auto doc = QJsonDocument::fromJson(reply->readAll());
        if (onSuccess) {
            onSuccess(doc);
        }
    });
}

void ApiClient::postJson(const QString &path,
                         const QJsonObject &body,
                         const SuccessCallback &onSuccess,
                         const ErrorCallback &onError) {
    const QUrl url = buildUrl(path);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    auto *reply = m_nam->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(reply, &QNetworkReply::finished, this, [reply, onSuccess, onError]() {
        // 与 GET 保持一致的生命周期策略，减少回调路径差异。
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            if (onError) {
                onError(reply->errorString());
            }
            return;
        }

        const auto doc = QJsonDocument::fromJson(reply->readAll());
        if (onSuccess) {
            onSuccess(doc);
        }
    });
}

void ApiClient::onConfigChanged() {
    m_baseUrl = ConfigService::instance()->config().baseUrl();
    qInfo() << "[ApiClient] Base URL updated:" << m_baseUrl;
}


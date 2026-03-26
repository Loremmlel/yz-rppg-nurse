#pragma once

#include <QObject>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QJsonObject>

#include <functional>

class QUrl;

/**
 * @brief HTTP REST 客户端（单例）
 *
 * 统一封装 QNetworkAccessManager，并对外暴露 JSON 请求回调接口。
 * Base URL 来自 ConfigService，当配置更新后自动同步。
 */
class ApiClient : public QObject {
    Q_OBJECT

public:
    static ApiClient *instance();

    using SuccessCallback = std::function<void(const QJsonDocument &)>;
    using ErrorCallback = std::function<void(const QString &)>;

    void getJson(const QString &path,
                 const SuccessCallback &onSuccess,
                 const ErrorCallback &onError = nullptr);

    void postJson(const QString &path,
                  const QJsonObject &body,
                  const SuccessCallback &onSuccess,
                  const ErrorCallback &onError = nullptr);

private slots:
    void onConfigChanged();

private:
    explicit ApiClient(QObject *parent = nullptr);

    [[nodiscard]] QUrl buildUrl(const QString &path) const;

    QNetworkAccessManager *m_nam = nullptr;
    QString m_baseUrl;
};


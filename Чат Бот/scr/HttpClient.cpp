#include "../include/HttpClient.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QSslConfiguration>
#include <QSslCertificate>

namespace {
const QUrl apiBaseUrl(QStringLiteral("https://platform-api2.max.ru"));
}

HttpClient::HttpClient(QObject *parent)
    : QObject(parent), network_(new QNetworkAccessManager(this)) {
  QSslConfiguration sslConfig = QSslConfiguration::defaultConfiguration();
  sslConfig.addCaCertificates(QSslCertificate::fromPath(
      QStringLiteral(":/certs/certs/russian_trusted_root_ca.pem")));
  sslConfig.addCaCertificates(QSslCertificate::fromPath(
      QStringLiteral(":/certs/certs/russian_trusted_sub_ca.pem")));
  QSslConfiguration::setDefaultConfiguration(sslConfig);
}

void HttpClient::getChatId(const QString &token, ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/updates"));
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("limit"), QStringLiteral("10"));
  url.setQuery(query);
  // forceClose = false, чтобы не рвать соединение зря
  sendRequest(QStringLiteral("GET"), url, {}, token, std::move(handler), false);
}

void HttpClient::sendMessage(const QString &token, qint64 chatId,
                             const QJsonObject &message, ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/messages"));
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("chat_id"), QString::number(chatId));
  url.setQuery(query);
  sendRequest(QStringLiteral("POST"), url,
              QJsonDocument(message).toJson(QJsonDocument::Compact), token,
              std::move(handler), false);
}

void HttpClient::getUpdates(const QString &token, bool hasMarker, qint64 marker,
                            ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/updates"));
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("timeout"), QStringLiteral("30"));
  query.addQueryItem(QStringLiteral("limit"), QStringLiteral("100"));
  
  // УБРАНЫ ПАРАМЕТРЫ types, чтобы приходили ВСЕ обновления (включая message_created)
  
  if (hasMarker)
    query.addQueryItem(QStringLiteral("marker"), QString::number(marker));
  url.setQuery(query);
  
  // forceClose = TRUE только для Long Polling, чтобы избежать ошибок HTTP/2
  sendRequest(QStringLiteral("GET"), url, {}, token, std::move(handler), true);
}

void HttpClient::answerCallback(const QString &token, const QString &callbackId,
                                const QString &notification,
                                ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/answers"));
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("callback_id"), callbackId);
  url.setQuery(query);

  QJsonObject payload;
  payload.insert("notification", notification.isEmpty() ? "✓" : notification);

  sendRequest(QStringLiteral("POST"), url,
              QJsonDocument(payload).toJson(QJsonDocument::Compact), token,
              std::move(handler), false);
}

void HttpClient::getMessages(const QString &token, qint64 chatId,
                             ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/messages"));
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("chat_id"), QString::number(chatId));
  query.addQueryItem(QStringLiteral("count"), QStringLiteral("100"));
  url.setQuery(query);
  sendRequest(QStringLiteral("GET"), url, {}, token, std::move(handler), false);
}

void HttpClient::deleteMessage(const QString &token, qint64 chatId,
                               const QString &messageId, ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/messages"));
  QUrlQuery query;
  query.addQueryItem(QStringLiteral("chat_id"), QString::number(chatId));
  query.addQueryItem(QStringLiteral("message_id"), messageId);
  url.setQuery(query);

  QNetworkRequest request(url);
  request.setRawHeader("Authorization", token.toUtf8());
  request.setHeader(QNetworkRequest::ContentTypeHeader,
                    QStringLiteral("application/json"));
  request.setTransferTimeout(100000);
  
  request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
  // БЕЗ Connection: close, чтобы не тратить время на новое TLS-рукопожатие

  QNetworkReply *reply = network_->deleteResource(request);
  QObject::connect(
      reply, &QNetworkReply::finished, this,
      [reply, handler = std::move(handler)]() mutable {
        const QByteArray responseBody = reply->readAll();
        const int statusCode =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        reply->deleteLater();

        QJsonParseError parseError;
        const QJsonDocument document =
            QJsonDocument::fromJson(responseBody, &parseError);
        const QJsonObject response = document.object();
        const bool apiRejected =
            response.contains(QStringLiteral("success")) &&
            !response.value(QStringLiteral("success")).toBool();
        const bool success = networkError == QNetworkReply::NoError &&
                             statusCode >= 200 && statusCode < 300 &&
                             !apiRejected;

        QString error;
        if (!success) {
          error = response.value(QStringLiteral("message")).toString();
          if (error.isEmpty())
            error = response.value(QStringLiteral("code")).toString();
          if (error.isEmpty() && networkError != QNetworkReply::NoError)
            error = networkErrorText;
          if (error.isEmpty())
            error = QStringLiteral("MAX API вернул HTTP %1").arg(statusCode);
        }
        handler(success, response, error);
      });
}

void HttpClient::cancelPendingRequests() {
  const auto replies = network_->findChildren<QNetworkReply *>();
  for (QNetworkReply *reply : replies)
    reply->abort();
}

void HttpClient::sendRequest(const QString &method, const QUrl &url,
                             const QByteArray &body, const QString &token,
                             ReplyHandler handler, bool forceClose) {
  QNetworkRequest request(url);
  request.setRawHeader("Authorization", token.toUtf8());
  request.setHeader(QNetworkRequest::ContentTypeHeader,
                    QStringLiteral("application/json"));
  request.setTransferTimeout(100000);
  
  request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
  
  // Закрываем соединение ТОЛЬКО если forceClose == true
  if (forceClose) {
    request.setRawHeader("Connection", "close");
  }

  QNetworkReply *reply = nullptr;
  if (method == QStringLiteral("GET"))
    reply = network_->get(request);
  else
    reply = network_->post(request, body);

  QObject::connect(
      reply, &QNetworkReply::finished, this,
      [reply, handler = std::move(handler)]() mutable {
        const QByteArray responseBody = reply->readAll();
        const int statusCode =
            reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        reply->deleteLater();

        QJsonParseError parseError;
        const QJsonDocument document =
            QJsonDocument::fromJson(responseBody, &parseError);
        const QJsonObject response = document.object();
        const bool apiRejected =
            response.contains(QStringLiteral("success")) &&
            !response.value(QStringLiteral("success")).toBool();
        const bool success = networkError == QNetworkReply::NoError &&
                             statusCode >= 200 && statusCode < 300 &&
                             !apiRejected;

        QString error;
        if (!success) {
          error = response.value(QStringLiteral("message")).toString();
          if (error.isEmpty())
            error = response.value(QStringLiteral("code")).toString();
          if (error.isEmpty() && networkError != QNetworkReply::NoError)
            error = networkErrorText;
          if (error.isEmpty())
            error = QStringLiteral("MAX API вернул HTTP %1").arg(statusCode);
          if (parseError.error != QJsonParseError::NoError &&
              networkError == QNetworkReply::NoError)
            error += QStringLiteral(" (%1)").arg(parseError.errorString());
        }
        handler(success, response, error);
      });
}

void HttpClient::setBotCommands(const QString &token, const QJsonArray &commands, ReplyHandler handler) {
  QUrl url = apiBaseUrl;
  url.setPath(QStringLiteral("/me/commands"));
  
  QJsonObject payload;
  payload.insert("commands", commands);
  
  // Используем PATCH (в Qt нет прямого метода, поэтому шлём через sendRequest)
  QNetworkRequest request(url);
  request.setRawHeader("Authorization", token.toUtf8());
  request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
  request.setTransferTimeout(10000);
  request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
  
  // Qt не имеет network_->patch(), поэтому делаем вручную
  QNetworkReply *reply = network_->sendCustomRequest(
      request, "PATCH", QJsonDocument(payload).toJson(QJsonDocument::Compact));
      
  QObject::connect(reply, &QNetworkReply::finished, this,
      [reply, handler = std::move(handler)]() mutable {
        const QByteArray responseBody = reply->readAll();
        const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        reply->deleteLater();

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(responseBody, &parseError);
        const QJsonObject response = document.object();
        const bool success = networkError == QNetworkReply::NoError &&
                             statusCode >= 200 && statusCode < 300;

        QString error;
        if (!success) {
          error = response.value("message").toString();
          if (error.isEmpty()) error = networkErrorText;
          if (error.isEmpty()) error = QStringLiteral("HTTP %1").arg(statusCode);
        }
        handler(success, response, error);
      });
}
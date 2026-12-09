#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;

class HttpClient final : public QObject {
  Q_OBJECT

public:
  using ReplyHandler = std::function<void(bool, QJsonObject, QString)>;

  explicit HttpClient(QObject *parent = nullptr);

  void getChatId(const QString &token, ReplyHandler handler);

  void sendMessage(const QString &token, qint64 chatId,
                   const QJsonObject &message, ReplyHandler handler);
				   
  void getUpdates(const QString &token, bool hasMarker, qint64 marker,
                  ReplyHandler handler);

  void answerCallback(const QString &token, const QString &callbackId,
                      const QString &notification, ReplyHandler handler);

  void getMessages(const QString &token, qint64 chatId, ReplyHandler handler);

  void deleteMessage(const QString &token, qint64 chatId,
                     const QString &messageId, ReplyHandler handler);

  void cancelPendingRequests();

  void setBotCommands(const QString &token, const QJsonArray &commands,
                      ReplyHandler handler);

private:
  void sendRequest(const QString &method, const QUrl &url,
                   const QByteArray &body, const QString &token,
                   ReplyHandler handler, bool forceClose = false);

  QNetworkAccessManager *network_ = nullptr;
};
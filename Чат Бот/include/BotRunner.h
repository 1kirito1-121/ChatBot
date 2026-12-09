#pragma once

#include "../include/HttpClient.h"
#include "../include/Scenario.h"
#include <QObject>
#include <QVector>
#include <QHash>
#include <functional>

class BotRunner : public QObject {
  Q_OBJECT
public:
  explicit BotRunner(QObject *parent = nullptr);

  bool start(const QString &token, qint64 adminChatId, const Scenario &scenario, QString *error = nullptr);
  void stop();
  bool isRunning() const;

signals:
  void statusChanged(const QString &status);
  void errorOccurred(const QString &error);
  void stopped();

private:
  struct UserSession {
    qsizetype currentQuestion = -1;
    int correctAnswersCount = 0;
    bool isProcessing = false;
    QString userName;
  };

  void sendGreeting(qint64 chatId, qsizetype index);
  void sendQuestion(qint64 chatId, qsizetype index);
  void sendConclusion(qint64 chatId, qsizetype index);
  void beginPolling();
  void processUpdate(const QJsonObject &update);
  void clearChat(qint64 chatId, std::function<void()> onFinished);

  HttpClient http_;
  QString token_;
  qint64 adminChatId_ = 0;
  Scenario scenario_;
  bool running_ = false;
  bool hasMarker_ = false;
  qint64 marker_ = 0;
  bool isPolling_ = false;
  qint64 lastUpdateId_ = -1;

  QHash<qint64, UserSession> sessions_;
};
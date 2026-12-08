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

  bool start(const QString &token, const Scenario &scenario, QString *error = nullptr);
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
  };

  void sendGreeting(qint64 chatId, qsizetype index);
  void sendQuestion(qint64 chatId, qsizetype index);
  void sendConclusion(qint64 chatId, qsizetype index);
  void beginPolling();
  void processUpdate(const QJsonObject &update);
  void clearChat(qint64 chatId, std::function<void()> onFinished);

  HttpClient http_;
  QString token_;
  Scenario scenario_;
  bool running_ = false;
  bool hasMarker_ = false;
  qint64 marker_ = 0;
  bool isPolling_ = false;
  
  // ВОТ ЭТО ПОЛЕ НУЖНО ДОБАВИТЬ:
  qint64 lastUpdateId_ = -1;

  QHash<qint64, UserSession> sessions_;
};
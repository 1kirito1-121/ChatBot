#pragma once

#include "HttpClient.h"
#include "Scenario.h"

#include <QObject>

class BotRunner final : public QObject {
  Q_OBJECT

public:
  explicit BotRunner(QObject *parent = nullptr);

  bool start(const QString &token, qint64 chatId, const Scenario &scenario,
             QString *error = nullptr);
  void stop();
  bool isRunning() const;

signals:
  void statusChanged(const QString &status);
  void errorOccurred(const QString &error);
  void stopped();

private:
  void sendGreeting(qsizetype index);
  void sendQuestion(qsizetype index);
  void sendConclusion(qsizetype index);
  void beginPolling();
  void processUpdate(const QJsonObject &update);
  void fail(const QString &error);

  HttpClient http_;
  QString token_;
  qint64 chatId_ = 0;
  Scenario scenario_;
  bool running_ = false;
  bool hasMarker_ = false;
  qint64 marker_ = 0;
  qsizetype currentQuestion_ = -1;
  QVector<QString> sentMessageIds_;
};
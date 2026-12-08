#include "../include/BotRunner.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

BotRunner::BotRunner(QObject *parent) : QObject(parent), http_(this) {}

bool BotRunner::start(const QString &token, qint64 chatId,
                      const Scenario &scenario, QString *error) {
  if (token.trimmed().isEmpty() || chatId <= 0) {
    if (error)
      *error = QStringLiteral("Нужны токен MAX и положительный ID чата");
    return false;
  }
  if (running_)
    stop();

  token_ = token.trimmed();
  chatId_ = chatId;
  scenario_ = scenario;
  running_ = true;
  hasMarker_ = false;
  currentQuestion_ = -1;
  
  sentMessageIds_.clear();

  emit statusChanged(QStringLiteral("Отправка приветствия…"));
  sendGreeting(0);
  return true;
}

void BotRunner::stop() {
  if (!running_)
    return;
  running_ = false;
  http_.cancelPendingRequests();
  emit statusChanged(QStringLiteral("Бот остановлен"));
  emit stopped();
}

bool BotRunner::isRunning() const { return running_; }

void BotRunner::sendGreeting(qsizetype index) {
  if (!running_)
    return;
  if (index >= scenario_.greetings.size()) {
    // Больше НЕ переходим к вопросу автоматически:
    // ждём нажатия кнопки «Начать опрос».
    emit statusChanged(
        QStringLiteral("Ожидание нажатия кнопки «Начать опрос»"));
    beginPolling();
    return;
  }

  const QString text = scenario_.greetings.at(index).trimmed();
  if (text.isEmpty()) {
    sendGreeting(index + 1);
    return;
  }

  QJsonObject message{{"text", text}};

  if (index + 1 == scenario_.greetings.size()) {
    QJsonObject startButton{{"type", "callback"},
                            {"text", QStringLiteral("Начать опрос")},
                            {"payload", QStringLiteral("start")}};
    QJsonArray rows;
    rows.append(QJsonArray{startButton});
    message.insert(
        "attachments",
        QJsonArray{QJsonObject{{"type", "inline_keyboard"},
                               {"payload", QJsonObject{{"buttons", rows}}}}});
  }

  http_.sendMessage(token_, chatId_, message,
                    [this, index](bool success, QJsonObject, QString error) {
                      if (!running_)
                        return;
                      if (!success) {
                        fail(error);
                        return;
                      }
                      QTimer::singleShot(550, this, [this, index] {
                        sendGreeting(index + 1);
                      });
                    });
}

void BotRunner::sendQuestion(qsizetype index) {
  if (!running_)
    return;
  if (index >= scenario_.questions.size()) {
    sendConclusion(0);
    return;
  }

  const ScenarioQuestion &question = scenario_.questions.at(index);
  QJsonObject message{{"text", question.prompt}};
  if (!question.answers.isEmpty()) {
    QJsonArray rows;
    for (qsizetype answerIndex = 0; answerIndex < question.answers.size();
         ++answerIndex) {
      const QString payload = QStringLiteral("%1:%2:%3")
                                  .arg(scenario_.id)
                                  .arg(index)
                                  .arg(answerIndex);
      rows.append(
          QJsonArray{QJsonObject{{"type", "callback"},
                                 {"text", question.answers.at(answerIndex)},
                                 {"payload", payload}}});
    }
    message.insert(
        "attachments",
        QJsonArray{QJsonObject{{"type", "inline_keyboard"},
                               {"payload", QJsonObject{{"buttons", rows}}}}});
  }

  http_.sendMessage(
      token_, chatId_, message,
      [this, index](bool success, QJsonObject, QString error) {
        if (!running_)
          return;
        if (!success) {
          fail(error);
          return;
        }
        currentQuestion_ = index;
        emit statusChanged(
            QStringLiteral("Ожидание ответа на вопрос %1").arg(index + 1));
        beginPolling();
      });
}

void BotRunner::sendConclusion(qsizetype index) {
  if (!running_)
    return;
  if (index >= scenario_.conclusions.size()) {
    currentQuestion_ = -1;
    emit statusChanged(
        QStringLiteral("Сценарий завершён. Бот ожидает команду «начать»."));
    beginPolling();
    return;
  }

  const QString text = scenario_.conclusions.at(index).trimmed();
  if (text.isEmpty()) {
    sendConclusion(index + 1);
    return;
  }
  http_.sendMessage(token_, chatId_, {{"text", text}},
                    [this, index](bool success, QJsonObject, QString error) {
                      if (!running_)
                        return;
                      if (!success) {
                        fail(error);
                        return;
                      }
                      QTimer::singleShot(550, this, [this, index] {
                        sendConclusion(index + 1);
                      });
                    });
}

void BotRunner::beginPolling() {
  if (!running_)
    return;
  http_.getUpdates(
      token_, hasMarker_, marker_,
      [this](bool success, QJsonObject response, QString error) {
        if (!running_)
          return;
        if (!success) {
          fail(error);
          return;
        }
        if (response.value("marker").isDouble()) {
          marker_ = static_cast<qint64>(response.value("marker").toDouble());
          hasMarker_ = true;
        }
        for (const QJsonValue &value : response.value("updates").toArray()) {
          processUpdate(value.toObject());
          if (!running_)
            return;
        }
        beginPolling();
      });
}

void BotRunner::processUpdate(const QJsonObject &update) {
  const QString updateType = update.value("update_type").toString();

  if (updateType == QStringLiteral("message_callback")) {
    const QJsonObject message = update.value("message").toObject();
    const qint64 updateChatId = static_cast<qint64>(
        message.value("recipient").toObject().value("chat_id").toDouble());
    const QJsonObject callback = update.value("callback").toObject();
    const QString payload = callback.value("payload").toString();

    if (updateChatId != chatId_)
      return;

    // --- Кнопка «Начать опрос» ---
    if (payload == QStringLiteral("start")) {
      const QString callbackId = callback.value("callback_id").toString();
      if (callbackId.isEmpty())
        return;
      http_.answerCallback(token_, callbackId,
                           [this](bool success, QJsonObject, QString error) {
                             if (!running_)
                               return;
                             if (!success) {
                               fail(error);
                               return;
                             }
                             sendQuestion(0);
                           });
      return;
    }

    // --- Ответ на вопрос ---
    const QStringList parts = payload.split(':');
    if (parts.size() != 3 || parts.at(0) != scenario_.id ||
        currentQuestion_ < 0)
      return;

    bool questionIndexValid = false;
    bool answerIndexValid = false;
    const qsizetype questionIndex = parts.at(1).toLongLong(&questionIndexValid);
    const qsizetype answerIndex = parts.at(2).toLongLong(&answerIndexValid);
    if (!questionIndexValid || !answerIndexValid ||
        questionIndex != currentQuestion_ ||
        questionIndex >= scenario_.questions.size() || answerIndex < 0 ||
        answerIndex >= scenario_.questions.at(questionIndex).answers.size())
      return;

    const QString callbackId = callback.value("callback_id").toString();
    if (callbackId.isEmpty())
      return;
    emit statusChanged(QStringLiteral("Ответ принят"));
    http_.answerCallback(
        token_, callbackId,
        [this, questionIndex](bool success, QJsonObject, QString error) {
          if (!running_)
            return;
          if (!success) {
            fail(error);
            return;
          }
          sendQuestion(questionIndex + 1);
        });
    return;
  }

  if (updateType == QStringLiteral("message_created") && currentQuestion_ < 0) {
    const QJsonObject message = update.value("message").toObject();
    const qint64 updateChatId = static_cast<qint64>(
        message.value("recipient").toObject().value("chat_id").toDouble());
    const QString text = message.value("body")
                             .toObject()
                             .value("text")
                             .toString()
                             .trimmed()
                             .toLower();
    if (updateChatId == chatId_ && (text == QStringLiteral("начать") ||
                                    text == QStringLiteral("/start"))) {
      emit statusChanged(QStringLiteral("Новый запуск сценария"));
      sendGreeting(0);
    }
  }
}

void BotRunner::fail(const QString &error) {
  emit errorOccurred(error);
  stop();
}

#include "../include/BotRunner.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>  
#include <QTimer>
#include <memory>

BotRunner::BotRunner(QObject *parent) : QObject(parent), http_(this) {}

bool BotRunner::start(const QString &token, qint64 adminChatId,
                      const Scenario &scenario, QString *error) {
  if (token.trimmed().isEmpty()) {
    if (error)
      *error = QStringLiteral("Нужен токен MAX");
    return false;
  }
  if (running_)
    stop();

  token_ = token.trimmed();
  adminChatId_ = adminChatId;
  scenario_ = scenario;
  running_ = true;
  hasMarker_ = false;
  isPolling_ = false;
  lastUpdateId_ = -1;
  marker_ = 0;
  sessions_.clear();
  // === РЕГИСТРАЦИЯ КОМАНД ===

  QJsonArray commands;

  QJsonObject startCmd;
  startCmd.insert("name", "start");
  startCmd.insert("description", "Запустить опрос заново");
  commands.append(startCmd);

  QJsonObject helpCmd;
  helpCmd.insert("name", "help");
  helpCmd.insert("description", "Показать справку");
  commands.append(helpCmd);

  QJsonObject myIdCmd;
  myIdCmd.insert("name", "myid");
  myIdCmd.insert("description", "Узнать ваш ID чата для настроек");
  commands.append(myIdCmd);

  http_.setBotCommands(token_, commands, [](bool ok, QJsonObject, QString err) {
    if (!ok)
      qDebug() << "Не удалось зарегистрировать команды:" << err;
    else
      qDebug() << "Команды успешно зарегистрированы в MAX";
  });

  emit statusChanged(QStringLiteral("Бот запущен. Ожидание пользователей..."));
  beginPolling();
  return true;
}

void BotRunner::stop() {
  if (!running_)
    return;
  running_ = false;
  isPolling_ = false;
  http_.cancelPendingRequests();
  emit statusChanged(QStringLiteral("Бот остановлен вручную"));
  emit stopped();
}

bool BotRunner::isRunning() const { return running_; }

// --- Очистка чата ---
void BotRunner::clearChat(qint64 chatId, std::function<void()> onFinished) {
  http_.getMessages(
      token_, chatId,
      [this, chatId, onFinished](bool success, QJsonObject response, QString) {
        if (!running_)
          return;
        if (!success) {
          onFinished();
          return;
        }

        QJsonArray messages = response.value("messages").toArray();
        if (messages.isEmpty()) {
          onFinished();
          return;
        }

        auto pendingDeletes = std::make_shared<int>(messages.size());
        auto finishedFlag = std::make_shared<bool>(false);

        for (const QJsonValue &val : messages) {
          QString msgId =
              val.toObject().value("body").toObject().value("mid").toString();
          if (msgId.isEmpty()) {
            (*pendingDeletes)--;
            if (*pendingDeletes == 0 && !(*finishedFlag)) {
              *finishedFlag = true;
              onFinished();
            }
            continue;
          }

          http_.deleteMessage(
              token_, chatId, msgId,
              [this, pendingDeletes, onFinished,
               finishedFlag](bool, QJsonObject, QString) {
                (*pendingDeletes)--;
                if (*pendingDeletes == 0 && !(*finishedFlag) && running_) {
                  *finishedFlag = true;
                  QTimer::singleShot(200, this,
                                     [onFinished]() { onFinished(); });
                }
              });
        }
      });
}

// --- Приветствие ---
void BotRunner::sendGreeting(qint64 chatId, qsizetype index) {
  if (!running_)
    return;

  if (index >= scenario_.greetings.size()) {
    sessions_[chatId].currentQuestion = -1;
    sessions_[chatId].isProcessing = false;
    emit statusChanged(
        QStringLiteral("Ожидание нажатия кнопки «Начать опрос»"));
    return;
  }

  const QString text = scenario_.greetings.at(index).trimmed();
  if (text.isEmpty()) {
    sendGreeting(chatId, index + 1);
    return;
  }

  QJsonObject message{{"text", text}};
  // В sendGreeting, там где добавляется кнопка "Начать опрос":
  if (index + 1 == scenario_.greetings.size()) {
    QJsonArray rows;

    // Кнопка 1: Начать опрос
    QJsonObject startButton{{"type", "callback"},
                            {"text", QStringLiteral("▶ Начать опрос")},
                            {"payload", QStringLiteral("start")}};
    rows.append(QJsonArray{startButton});

    // Кнопка 2: Помощь (если хочешь)
    QJsonObject helpButton{{"type", "callback"},
                           {"text", QStringLiteral("❓ Помощь")},
                           {"payload", QStringLiteral("help")}};
    rows.append(QJsonArray{helpButton});

    message.insert(
        "attachments",
        QJsonArray{QJsonObject{{"type", "inline_keyboard"},
                               {"payload", QJsonObject{{"buttons", rows}}}}});
  }

  http_.sendMessage(
      token_, chatId, message,
      [this, chatId, index](bool success, QJsonObject, QString error) {
        if (!running_)
          return;
        if (!success) {
          emit errorOccurred("Ошибка отправки приветствия: " + error);
          return;
        }
        QTimer::singleShot(550, this, [this, chatId, index] {
          sendGreeting(chatId, index + 1);
        });
      });
}

// --- Вопросы ---
void BotRunner::sendQuestion(qint64 chatId, qsizetype index) {
  if (!running_)
    return;
  if (index >= scenario_.questions.size()) {
    sendConclusion(chatId, 0);
    return;
  }

  sessions_[chatId].isProcessing = true;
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
      token_, chatId, message,
      [this, chatId, index](bool success, QJsonObject, QString error) {
        if (!running_)
          return;
        if (!success) {
          emit errorOccurred("Ошибка отправки вопроса: " + error);
          return;
        }

        sessions_[chatId].currentQuestion = index;
        sessions_[chatId].isProcessing = false;
        emit statusChanged(
            QStringLiteral("Пользователь %1 отвечает на вопрос %2")
                .arg(chatId)
                .arg(index + 1));
      });
}

// --- Заключение ---
void BotRunner::sendConclusion(qint64 chatId, qsizetype index) {
  if (!running_)
    return;
  if (index >= scenario_.conclusions.size()) {
    sessions_[chatId].currentQuestion = -1;
    sessions_[chatId].isProcessing = false;

    if (adminChatId_ > 0) {
      const QString userName = sessions_[chatId].userName.isEmpty()
                                   ? QStringLiteral("Неизвестный")
                                   : sessions_[chatId].userName;
      const int correct = sessions_[chatId].correctAnswersCount;
      const int total = scenario_.questions.size();

      QString report = QStringLiteral("📊 **Новый результат опроса**\n\n"
                                      "👤 Пользователь: %1\n"
                                      "✅ Правильных ответов: %2 из %3")
                           .arg(userName)
                           .arg(correct)
                           .arg(total);

      http_.sendMessage(token_, adminChatId_, {{"text", report}},
                        [](bool success, QJsonObject, QString err) {
                          if (!success)
                            qDebug()
                                << "Не удалось отправить отчет админу:" << err;
                        });
    }

    emit statusChanged(
        QStringLiteral("Сценарий для чата %1 завершён.").arg(chatId));
    return;
  }

  QString text = scenario_.conclusions.at(index).trimmed();
  // Добавляем результаты в последнее сообщение заключения
  if (index + 1 == scenario_.conclusions.size()) {
    if (!text.isEmpty())
      text += QStringLiteral("\n\n");
    text += QStringLiteral("Правильных ответов — %1 из %2")
                .arg(sessions_[chatId].correctAnswersCount)
                .arg(scenario_.questions.size());
  }

  if (text.isEmpty()) {
    sendConclusion(chatId, index + 1);
    return;
  }

  http_.sendMessage(
      token_, chatId, {{"text", text}},
      [this, chatId, index](bool success, QJsonObject, QString error) {
        if (!running_)
          return;
        if (!success) {
          emit errorOccurred("Ошибка отправки заключения: " + error);
          return;
        }
        QTimer::singleShot(550, this, [this, chatId, index] {
          sendConclusion(chatId, index + 1);
        });
      });
}

// --- Опрос ---
void BotRunner::beginPolling() {
  if (!running_ || isPolling_)
    return;
  isPolling_ = true;

  http_.getUpdates(
      token_, hasMarker_, marker_,
      [this](bool success, QJsonObject response, QString error) {
        isPolling_ = false;
        if (!running_)
          return;

        if (!success) {
          qDebug() << "Переподключение (ожидание новых сообщений)... Ошибка:"
                   << error;
          QTimer::singleShot(500, this, [this]() { beginPolling(); });
          return;
        }

        if (response.value("marker").isDouble()) {
          marker_ = static_cast<qint64>(response.value("marker").toDouble());
          hasMarker_ = true;
        }

        QJsonArray updates = response.value("updates").toArray();
        if (!updates.isEmpty()) {
          qDebug() << "Получено обновлений:" << updates.size();
        }

        for (const QJsonValue &value : updates) {
          qDebug()
              << "Update JSON:"
              << QJsonDocument(value.toObject()).toJson(QJsonDocument::Compact);
          processUpdate(value.toObject());
          if (!running_)
            return;
        }

        beginPolling();
      });
}

void BotRunner::processUpdate(const QJsonObject &update) {
  qint64 updateId = static_cast<qint64>(update.value("update_id").toDouble());
  if (updateId > 0) {
    if (updateId <= lastUpdateId_) return;
    lastUpdateId_ = updateId;
  }

  const QString updateType = update.value("update_type").toString();
  qDebug() << "Получено обновление типа:" << updateType;

  // ================== CALLBACK (нажатие кнопок) ==================
  if (updateType == QStringLiteral("message_callback")) {
    const QJsonObject callback = update.value("callback").toObject();
    const QString callbackId = callback.value("callback_id").toString();
    const QString payload = callback.value("payload").toString();

    const QJsonObject message = update.value("message").toObject();
    const qint64 chatId = static_cast<qint64>(
        message.value("recipient").toObject().value("chat_id").toDouble());

    // --- НАДЕЖНОЕ ИЗВЛЕЧЕНИЕ ИМЕНИ ---
    // В MAX имя может быть в callback.user или в message.sender
    QJsonObject userObj = callback.value("user").toObject();
    if (userObj.isEmpty()) {
        userObj = message.value("sender").toObject();
    }
    
    QString userName = userObj.value("name").toString();
    if (userName.isEmpty()) {
        userName = userObj.value("first_name").toString();
    }
    if (userName.isEmpty()) {
        userName = QStringLiteral("Неизвестный");
    }

    qDebug() << "Callback: chatId=" << chatId << " payload=" << payload << " user=" << userName;

    // 1. Обязательно отвечаем на callback, чтобы убрать "часики"
    http_.answerCallback(token_, callbackId, QStringLiteral("✓"),
        [](bool ok, QJsonObject, QString err) {
          if (!ok) qDebug() << "answerCallback error:" << err;
        });

    if (chatId <= 0) return;
    if (!sessions_.contains(chatId)) sessions_[chatId] = UserSession();
    auto &session = sessions_[chatId];
    session.userName = userName; // СОХРАНЯЕМ ИМЯ В СЕССИЮ

    // 2. Кнопка "Начать опрос" — СРАЗУ ПЕРЕХОДИМ К ВОПРОСАМ
    if (payload == QStringLiteral("start")) {
      if (session.currentQuestion < 0 && !session.isProcessing) {
        session.isProcessing = true;
        session.correctAnswersCount = 0;
        emit statusChanged(QStringLiteral("Начало опроса для %1").arg(chatId));
        sendQuestion(chatId, 0);
      }
      return;
    }

    // 3. Кнопка "Помощь"
    if (payload == QStringLiteral("help")) {
      QJsonObject helpMsg;
      helpMsg.insert("text", QStringLiteral("Этот бот проводит опрос. Нажмите «Начать опрос», чтобы приступить."));
      http_.sendMessage(token_, chatId, helpMsg, [](bool, QJsonObject, QString){});
      return;
    }

    // 4. Кнопки с ответами (payload = "scenarioId:questionIndex:answerIndex")
    if (payload.contains(':') && !session.isProcessing) {
      const QStringList parts = payload.split(':');
      if (parts.size() < 3) return;
      const int questionIndex = parts.at(1).toInt();
      const int answerIndex = parts.at(2).toInt();

      if (questionIndex != session.currentQuestion) return;
      if (questionIndex < 0 || questionIndex >= scenario_.questions.size()) return;

      const ScenarioQuestion &q = scenario_.questions.at(questionIndex);
      if (q.correctAnswerIndex == answerIndex) {
        session.correctAnswersCount++;
      }

      session.currentQuestion = -1;
      session.isProcessing = true;
      sendQuestion(chatId, questionIndex + 1);
    }
    return;
  }

  // ================== НОВОЕ СООБЩЕНИЕ (/start, /myid) ==================
  if (updateType == QStringLiteral("message_created")) {
    const QJsonObject message = update.value("message").toObject();
    const qint64 chatId = static_cast<qint64>(message.value("recipient").toObject().value("chat_id").toDouble());
    
    // Извлекаем ID пользователя и его имя
    const QJsonObject sender = message.value("sender").toObject();
    const qint64 userId = static_cast<qint64>(sender.value("user_id").toDouble());
    
    QString userName = sender.value("name").toString();
    if (userName.isEmpty()) {
        userName = sender.value("first_name").toString();
    }
    if (userName.isEmpty()) {
        userName = QStringLiteral("Неизвестный");
    }

    const QString text = message.value("body").toObject().value("text").toString().trimmed().toLower();

    qDebug() << "Текстовое сообщение от" << chatId << "(" << userName << "):" << text;

    if (chatId <= 0) return;

    // --- КОМАНДА /myid ---
    if (text == QStringLiteral("/myid")) {
      QString reply = QStringLiteral("🆔 Ваши идентификаторы:\n\n"
                                     "ID чата (chat_id): `%1`\n"
                                     "ID пользователя (user_id): `%2`\n\n"
                                     "Скопируйте ID чата и вставьте его в настройках программы.")
                          .arg(chatId).arg(userId);
      http_.sendMessage(token_, chatId, {{"text", reply}}, [](bool, QJsonObject, QString){});
      return;
    }

    // --- КОМАНДА /start ---
    if (text == QStringLiteral("начать") || text == QStringLiteral("/start")) {
      if (!sessions_.contains(chatId)) sessions_[chatId] = UserSession();
      auto &session = sessions_[chatId];
      session.userName = userName; // СОХРАНЯЕМ ИМЯ В СЕССИЮ

      if (session.isProcessing || session.currentQuestion >= 0) {
        qDebug() << "Сессия уже активна, /start проигнорирован";
        return;
      }

      qDebug() << "Запуск сценария для чата" << chatId;
      session.isProcessing = true;
      session.correctAnswersCount = 0;
      emit statusChanged(QStringLiteral("Новый запуск сценария для %1").arg(chatId));

      clearChat(chatId, [this, chatId]() {
        if (!sessions_.contains(chatId)) return;
        qDebug() << "Чат очищен, отправляем приветствие для" << chatId;
        sessions_[chatId].isProcessing = false;
        sendGreeting(chatId, 0);
      });
    }
  }
}
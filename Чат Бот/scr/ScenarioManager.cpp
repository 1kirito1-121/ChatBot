#include "../include/ScenarioManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QUuid>

namespace {
QJsonObject scenarioToJson(const Scenario &scenario) {
  QJsonArray greetings;
  for (const QString &message : scenario.greetings)
    greetings.append(message);

  QJsonArray questions;
  for (const ScenarioQuestion &question : scenario.questions) {
    QJsonArray answers;
    for (const QString &answer : question.answers)
      answers.append(answer);
    // ВАЖНО: только ОДИН append на вопрос (раньше был дубль)
    questions.append(
        QJsonObject{{"prompt", question.prompt},
                    {"answers", answers},
                    {"correctAnswerIndex", question.correctAnswerIndex}});
  }

  QJsonArray conclusions;
  for (const QString &message : scenario.conclusions)
    conclusions.append(message);

  return {{"id", scenario.id},
          {"name", scenario.name},
          {"greetings", greetings},
          {"questions", questions},
          {"conclusions", conclusions}};
}

Scenario scenarioFromJson(const QJsonObject &object) {
  Scenario scenario;
  scenario.id = object.value("id").toString();
  scenario.name = object.value("name").toString();
  for (const QJsonValue &value : object.value("greetings").toArray())
    scenario.greetings.append(value.toString());

  QSet<QString> seen;
  for (const QJsonValue &value : object.value("questions").toArray()) {
    const QJsonObject questionObject = value.toObject();
    // Дедупликация на случай уже повреждённых файлов
    const QString key = questionObject.value("prompt").toString() + "|" +
        QString::fromUtf8(QJsonDocument(questionObject.value("answers").toArray()).toJson(QJsonDocument::Compact));
    if (seen.contains(key)) continue;
    seen.insert(key);

    ScenarioQuestion question;
    question.prompt = questionObject.value("prompt").toString();
    for (const QJsonValue &answer : questionObject.value("answers").toArray())
      question.answers.append(answer.toString());
    question.correctAnswerIndex = questionObject.value("correctAnswerIndex").toInt(-1);
    scenario.questions.append(question);
  }

  for (const QJsonValue &value : object.value("conclusions").toArray())
    scenario.conclusions.append(value.toString());
  return scenario;
}

QJsonObject maxMessage(const QString &text) { return {{"text", text}}; }

QJsonArray maxMessages(const Scenario &scenario) {
  QJsonArray messages;
  for (const QString &greeting : scenario.greetings)
    messages.append(maxMessage(greeting));

  for (qsizetype questionIndex = 0; questionIndex < scenario.questions.size();
       ++questionIndex) {
    const ScenarioQuestion &question = scenario.questions.at(questionIndex);
    QJsonObject message = maxMessage(question.prompt);
    if (!question.answers.isEmpty()) {
      QJsonArray buttonRows;
      QJsonArray row;
      for (qsizetype answerIndex = 0; answerIndex < question.answers.size();
           ++answerIndex) {
        const QString callback = QStringLiteral("%1:%2:%3")
                                     .arg(scenario.id)
                                     .arg(questionIndex)
                                     .arg(answerIndex);
        QJsonObject button{{"type", "callback"},
                           {"text", question.answers.at(answerIndex)},
                           {"payload", callback}};
        row.append(button);
        if (row.size() == 7) {
          buttonRows.append(row);
          row = QJsonArray{};
        }
      }
      if (!row.isEmpty())
        buttonRows.append(row);
      QJsonObject keyboardPayload{{"buttons", buttonRows}};
      QJsonObject keyboard{{"type", "inline_keyboard"},
                           {"payload", keyboardPayload}};
      message.insert("attachments", QJsonArray{keyboard});
    }
    messages.append(message);
  }

  for (const QString &conclusion : scenario.conclusions)
    messages.append(maxMessage(conclusion));
  return messages;
}

bool validateScenario(const Scenario &scenario, QString *error) {
  for (const QString &message : scenario.greetings) {
    if (message.size() > 4000) {
      if (error)
        *error =
            QStringLiteral("Сообщение MAX не должно превышать 4000 символов");
      return false;
    }
  }
  for (const QString &message : scenario.conclusions) {
    if (message.size() > 4000) {
      if (error)
        *error =
            QStringLiteral("Сообщение MAX не должно превышать 4000 символов");
      return false;
    }
  }
  for (const ScenarioQuestion &question : scenario.questions) {
    if (question.prompt.size() > 4000) {
      if (error)
        *error = QStringLiteral("Вопрос MAX не должен превышать 4000 символов");
      return false;
    }
    if (question.answers.size() > 210) {
      if (error)
        *error =
            QStringLiteral("У вопроса MAX может быть не больше 210 вариантов");
      return false;
    }
    for (const QString &answer : question.answers) {
      if (answer.isEmpty() || answer.size() > 128) {
        if (error)
          *error = QStringLiteral(
              "Текст кнопки должен содержать от 1 до 128 символов");
        return false;
      }
    }
  }
  return true;
}

bool writeScenarioFile(const QString &path, const Scenario &scenario,
                       QString *error) {
  QJsonObject document{{"format", "max_bot_scenario"},
                       {"version", 1},
                       {"scenario", scenarioToJson(scenario)},
                       {"max_messages", maxMessages(scenario)}};
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly)) {
    if (error)
      *error = file.errorString();
    return false;
  }
  file.write(QJsonDocument(document).toJson(QJsonDocument::Indented));
  if (!file.commit()) {
    if (error)
      *error = file.errorString();
    return false;
  }
  return true;
}
} // namespace

ScenarioManager::ScenarioManager(QString directory)
    : directory_(std::move(directory)) {
  QDir().mkpath(directory_);
}

QString ScenarioManager::scenarioFilePath(const QString &id) const {
  return QDir(directory_).filePath(id + QStringLiteral(".json"));
}

QVector<Scenario> ScenarioManager::loadScenarios(QString *error) const {
  QVector<Scenario> scenarios;
  const QDir directory(directory_);
  if (!directory.exists())
    return scenarios;

  const QStringList files =
      directory.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
  bool legacyMigrationSucceeded = true;
  const QString legacyFilePath =
      directory.filePath(QStringLiteral("scenarios.json"));
  for (const QString &fileName : files) {
    QFile file(directory.filePath(fileName));
    if (!file.open(QIODevice::ReadOnly)) {
      if (error)
        *error = file.errorString();
      continue;
    }

    QJsonParseError parseError;
    const QByteArray contents = file.readAll();
    file.close();
    const QJsonDocument document =
        QJsonDocument::fromJson(contents, &parseError);
    if (parseError.error != QJsonParseError::NoError)
      continue;

    if (document.isObject()) {
      const QJsonObject root = document.object();
      const QJsonObject scenarioObject = root.value("scenario").isObject()
                                             ? root.value("scenario").toObject()
                                             : root;
      Scenario scenario = scenarioFromJson(scenarioObject);
      if (scenario.id.isEmpty())
        scenario.id = QFileInfo(fileName).completeBaseName();
      scenarios.append(scenario);
    } else if (document.isArray()) {
      for (const QJsonValue &value : document.array()) {
        Scenario scenario = scenarioFromJson(value.toObject());
        if (scenario.id.isEmpty())
          scenario.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        if (fileName == QStringLiteral("scenarios.json")) {
          QString migrationError;
          if (!saveScenario(&scenario, &migrationError)) {
            legacyMigrationSucceeded = false;
            if (error)
              *error = migrationError;
          }
        }
        scenarios.append(scenario);
      }
    }
  }
  if (legacyMigrationSucceeded &&
      files.contains(QStringLiteral("scenarios.json")))
    QFile::remove(legacyFilePath);
  return scenarios;
}

bool ScenarioManager::saveScenario(Scenario *scenario, QString *error) const {
  if (!scenario) {
    if (error)
      *error = QStringLiteral("Сценарий не задан");
    return false;
  }
  if (!validateScenario(*scenario, error))
    return false;
  if (!QDir().mkpath(directory_)) {
    if (error)
      *error = QStringLiteral("Не удалось создать каталог сценариев");
    return false;
  }
  if (scenario->id.isEmpty())
    scenario->id = QUuid::createUuid().toString(QUuid::WithoutBraces);
  return writeScenarioFile(scenarioFilePath(scenario->id), *scenario, error);
}

bool ScenarioManager::removeScenario(const Scenario &scenario,
                                     QString *error) const {
  if (scenario.id.isEmpty()) {
    if (error)
      *error = QStringLiteral("У сценария отсутствует идентификатор");
    return false;
  }
  QFile file(scenarioFilePath(scenario.id));
  if (!file.exists())
    return true;
  if (!file.remove()) {
    if (error)
      *error = file.errorString();
    return false;
  }
  return true;
}
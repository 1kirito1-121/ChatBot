#include "ScenarioManager.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

class ScenarioManagerTests final : public QObject {
  Q_OBJECT

private slots:
  void savesEachScenarioAsMaxJson();
  void migratesLegacyScenarioList();
  void rejectsUnsupportedMaxButtonCount();
};

void ScenarioManagerTests::savesEachScenarioAsMaxJson() {
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  ScenarioManager manager(directory.path());

  Scenario first;
  first.name = QStringLiteral("Бронирование");
  first.greetings = {QStringLiteral("Здравствуйте")};
  first.questions = {
      {QStringLiteral("Нужна запись?"),
       {QStringLiteral("Да"), QStringLiteral("Нет"), QStringLiteral("Позже"),
        QStringLiteral("Вариант 4"), QStringLiteral("Вариант 5"),
        QStringLiteral("Вариант 6"), QStringLiteral("Вариант 7"),
        QStringLiteral("Вариант 8")}}};
  first.conclusions = {QStringLiteral("Спасибо")};
  QVERIFY(manager.saveScenario(&first));
  QVERIFY(!first.id.isEmpty());

  Scenario second;
  second.name = QStringLiteral("Поддержка");
  QVERIFY(manager.saveScenario(&second));
  QVERIFY(first.id != second.id);
  QCOMPARE(QDir(directory.path())
               .entryList({QStringLiteral("*.json")}, QDir::Files)
               .size(),
           2);

  QFile file(
      QDir(directory.path()).filePath(first.id + QStringLiteral(".json")));
  QVERIFY(file.open(QIODevice::ReadOnly));
  const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
  QCOMPARE(root.value("format").toString(), QStringLiteral("max_bot_scenario"));
  const QJsonArray messages = root.value("max_messages").toArray();
  QCOMPARE(messages.size(), 3);
  const QJsonArray attachments =
      messages.at(1).toObject().value("attachments").toArray();
  const QJsonObject keyboard = attachments.first().toObject();
  QCOMPARE(keyboard.value("type").toString(),
           QStringLiteral("inline_keyboard"));
  const QJsonArray rows =
      keyboard.value("payload").toObject().value("buttons").toArray();
  QCOMPARE(rows.size(), 2);
  QCOMPARE(rows.at(0).toArray().size(), 7);
  QCOMPARE(rows.at(1).toArray().size(), 1);

  const QVector<Scenario> loaded = manager.loadScenarios();
  QCOMPARE(loaded.size(), 2);
  const auto loadedFirst = std::find_if(
      loaded.cbegin(), loaded.cend(),
      [&first](const Scenario &scenario) { return scenario.id == first.id; });
  QVERIFY(loadedFirst != loaded.cend());
  QCOMPARE(loadedFirst->name, first.name);
  QCOMPARE(loadedFirst->questions.first().answers.size(), 8);
}

void ScenarioManagerTests::migratesLegacyScenarioList() {
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  const QString legacyPath =
      QDir(directory.path()).filePath(QStringLiteral("scenarios.json"));
  QJsonArray legacyScenarios;
  legacyScenarios.append(
      QJsonObject{{"name", QStringLiteral("Старый сценарий")},
                  {"greetings", QJsonArray{QStringLiteral("Привет")}},
                  {"questions", QJsonArray{}},
                  {"conclusions", QJsonArray{}}});
  QFile legacyFile(legacyPath);
  QVERIFY(legacyFile.open(QIODevice::WriteOnly));
  legacyFile.write(QJsonDocument(legacyScenarios).toJson());
  legacyFile.close();

  ScenarioManager manager(directory.path());
  const QVector<Scenario> loaded = manager.loadScenarios();
  QCOMPARE(loaded.size(), 1);
  QCOMPARE(loaded.first().name, QStringLiteral("Старый сценарий"));
  QVERIFY(!QFile::exists(legacyPath));
  QCOMPARE(QDir(directory.path())
               .entryList({QStringLiteral("*.json")}, QDir::Files)
               .size(),
           1);
}

void ScenarioManagerTests::rejectsUnsupportedMaxButtonCount() {
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  ScenarioManager manager(directory.path());
  Scenario scenario;
  scenario.name = QStringLiteral("Слишком много кнопок");
  ScenarioQuestion question;
  question.prompt = QStringLiteral("Выберите вариант");
  for (int index = 0; index < 211; ++index)
    question.answers.append(QStringLiteral("Вариант %1").arg(index));
  scenario.questions.append(question);

  QString error;
  QVERIFY(!manager.saveScenario(&scenario, &error));
  QVERIFY(error.contains(QStringLiteral("210")));
  QCOMPARE(QDir(directory.path())
               .entryList({QStringLiteral("*.json")}, QDir::Files)
               .size(),
           0);
}

QTEST_MAIN(ScenarioManagerTests)
#include "ScenarioManagerTests.moc"
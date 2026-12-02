#include "BotCredentials.h"
#include "FileManager.h"

#include <QTemporaryDir>
#include <QtTest>

class UtilityTests final : public QObject {
  Q_OBJECT

private slots:
  void fileManagerReadsAndOverwrites();
  void validatesMaxCredentials();
};

void UtilityTests::fileManagerReadsAndOverwrites() {
  QTemporaryDir directory;
  QVERIFY(directory.isValid());

  const std::string path =
      (directory.path() + QStringLiteral("/lines.txt")).toUtf8().toStdString();
  FileManager manager;
  manager.writeFile(path, {"first", "second"});
  QCOMPARE(manager.readFile(path),
           (std::vector<std::string>{"first", "second"}));
  QCOMPARE(manager.readFile(path + ".missing"), std::vector<std::string>{});

  manager.writeFile(path, {"replacement"});
  QCOMPARE(manager.readFile(path), std::vector<std::string>{"replacement"});
}

void UtilityTests::validatesMaxCredentials() {
  BotCredentials credentials;
  QString error;
  QVERIFY(parseBotCredentials(QStringLiteral(" token "), QStringLiteral(" 42 "),
                              &credentials, &error));
  QCOMPARE(credentials.token, QStringLiteral("token"));
  QCOMPARE(credentials.chatId, qint64(42));

  QVERIFY(!parseBotCredentials(QString(), QStringLiteral("42"), &credentials,
                               &error));
  QVERIFY(!error.isEmpty());
  QVERIFY(!parseBotCredentials(QStringLiteral("token"), QStringLiteral("-1"),
                               &credentials, &error));
}

QTEST_APPLESS_MAIN(UtilityTests)
#include "UtilityTests.moc"
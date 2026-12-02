#include "UiScenario.h"

#include <QGroupBox>
#include <QPushButton>
#include <QtTest>

class ScenarioEditorTests final : public QObject {
  Q_OBJECT

private slots:
  void preservesDynamicallyAddedQuestions();
};

void ScenarioEditorTests::preservesDynamicallyAddedQuestions() {
  Scenario savedScenario;
  bool wasSaved = false;
  ScenarioEditorWidget editor(
      {},
      [&savedScenario, &wasSaved](Scenario scenario) {
        savedScenario = std::move(scenario);
        wasSaved = true;
      },
      [] {});

  QPushButton *addQuestion = nullptr;
  for (QPushButton *button : editor.findChildren<QPushButton *>()) {
    if (button->text() == QStringLiteral("+ Добавить вопрос")) {
      addQuestion = button;
      break;
    }
  }
  QVERIFY(addQuestion);

  for (int index = 0; index < 12; ++index)
    addQuestion->click();

  const QList<QGroupBox *> questionGroups =
      editor.findChildren<QGroupBox *>("scenarioQuestion");
  QCOMPARE(questionGroups.size(), 12);
  for (int index = 0; index < questionGroups.size(); ++index) {
    const QList<QLineEdit *> prompts =
        questionGroups.at(index)->findChildren<QLineEdit *>("questionPrompt");
    QCOMPARE(prompts.size(), 1);
    prompts.first()->setText(QStringLiteral("Вопрос %1").arg(index + 1));
  }

  QPushButton *addAnswer = nullptr;
  for (QPushButton *button :
       questionGroups.first()->findChildren<QPushButton *>()) {
    if (button->text() == QStringLiteral("+ Добавить вариант ответа")) {
      addAnswer = button;
      break;
    }
  }
  QVERIFY(addAnswer);
  addAnswer->click();

  const QList<QLineEdit *> firstAnswers =
      questionGroups.first()->findChildren<QLineEdit *>("answerOption");
  QCOMPARE(firstAnswers.size(), 2);
  firstAnswers.at(0)->setText(QStringLiteral("Да"));
  firstAnswers.at(1)->setText(QStringLiteral("Нет"));

  QPushButton *saveButton = nullptr;
  for (QPushButton *button : editor.findChildren<QPushButton *>()) {
    if (button->text() == QStringLiteral("Сохранить сценарий")) {
      saveButton = button;
      break;
    }
  }
  QVERIFY(saveButton);
  saveButton->click();

  QVERIFY(wasSaved);
  QCOMPARE(savedScenario.questions.size(), 12);
  QCOMPARE(savedScenario.questions.first().answers.size(), 2);
  QCOMPARE(savedScenario.questions.last().answers.size(), 0);
}

QTEST_MAIN(ScenarioEditorTests)
#include "ScenarioEditorTests.moc"
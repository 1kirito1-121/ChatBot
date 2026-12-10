#pragma once

#include "../include/Scenario.h"

#include <QLineEdit>
#include <QVector>
#include <QWidget>

#include <functional>

class QRadioButton;
class QVBoxLayout;

class ScenarioEditorWidget final : public QWidget {
public:
  using SaveHandler = std::function<void(Scenario)>;
  using CancelHandler = std::function<void()>;

  ScenarioEditorWidget(const Scenario &scenario, SaveHandler onSave,
                       CancelHandler onCancel, QWidget *parent = nullptr);

private:
  struct MessageField {
    QWidget *row = nullptr;
    QLineEdit *input = nullptr;
  };

  struct AnswerField {
    QLineEdit *input = nullptr;
    QRadioButton *radio = nullptr;
  };

  struct QuestionField {
    QWidget *group = nullptr;
    QLineEdit *prompt = nullptr;
    QVector<AnswerField> answers;
  };

  struct FinalField {
    QWidget *row = nullptr;
    QLineEdit *minInput = nullptr;
    QLineEdit *maxInput = nullptr;
    QLineEdit *textInput = nullptr;
  };

  void addMessageField(QVBoxLayout *layout, QVector<MessageField> *fields,
                       const QString &text);
  void addQuestionField(const ScenarioQuestion &question = {});
  void addAnswerField(QuestionField *question, QVBoxLayout *layout,
                      const QString &text, bool isCorrect);
  void addFinalField(QVBoxLayout *layout, const FinalBlock &block);
  void importFromText();
  Scenario collectScenario() const;

  QLineEdit *nameInput_ = nullptr;
  QLineEdit *conclusionInput_ = nullptr;
  QVBoxLayout *greetingsLayout_ = nullptr;
  QVBoxLayout *questionsLayout_ = nullptr;
  QVBoxLayout *finalsLayout_ = nullptr;
  QVector<MessageField> greetings_;
  QVector<QuestionField> questions_;
  QVector<FinalField> finals_;
  QString scenarioId_;
  SaveHandler onSave_;
  CancelHandler onCancel_;
};
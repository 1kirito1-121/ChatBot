#pragma once

#include "../include/Scenario.h"

#include <QLineEdit>
#include <QVector>
#include <QWidget>

#include <functional>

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

  struct QuestionField {
    QWidget *group = nullptr;
    QLineEdit *prompt = nullptr;
    QVector<QLineEdit *> answers;
  };

  void addMessageField(QVBoxLayout *layout, QVector<MessageField> *fields,
                       const QString &text);
  void addQuestionField(const ScenarioQuestion &question = {});
  void addAnswerField(QuestionField *question, QVBoxLayout *layout,
                      const QString &text);
  Scenario collectScenario() const;

  QLineEdit *nameInput_ = nullptr;
  QVBoxLayout *greetingsLayout_ = nullptr;
  QVBoxLayout *questionsLayout_ = nullptr;
  QVBoxLayout *conclusionsLayout_ = nullptr;
  QVector<MessageField> greetings_;
  QVector<QuestionField> questions_;
  QVector<MessageField> conclusions_;
  SaveHandler onSave_;
  CancelHandler onCancel_;
};

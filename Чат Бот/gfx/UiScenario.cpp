#include "UiScenario.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

ScenarioEditorWidget::ScenarioEditorWidget(const Scenario &scenario,
                                           SaveHandler onSave,
                                           CancelHandler onCancel,
                                           QWidget *parent)
    : QWidget(parent), onSave_(std::move(onSave)),
      onCancel_(std::move(onCancel)) {
  auto *outerLayout = new QHBoxLayout(this);
  outerLayout->setContentsMargins(24, 16, 24, 16);
  outerLayout->addStretch();

  auto *editorContent = new QWidget;
  editorContent->setMaximumWidth(780);
  editorContent->setMinimumWidth(560);
  auto *pageLayout = new QVBoxLayout(editorContent);
  pageLayout->setContentsMargins(0, 0, 0, 0);
  pageLayout->setSpacing(14);
  outerLayout->addWidget(editorContent);
  outerLayout->addStretch();

  auto *heading = new QLabel(scenario.name.isEmpty()
                                 ? QStringLiteral("Новый сценарий")
                                 : QStringLiteral("Редактирование сценария"));
  heading->setObjectName("pageTitle");
  heading->setAlignment(Qt::AlignCenter);
  pageLayout->addWidget(heading);

  auto *scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);
  scrollArea->setFrameShape(QFrame::NoFrame);
  pageLayout->addWidget(scrollArea, 1);

  auto *content = new QWidget;
  auto *contentLayout = new QVBoxLayout(content);
  contentLayout->setContentsMargins(2, 2, 8, 8);
  contentLayout->setSpacing(14);
  scrollArea->setWidget(content);

  auto *nameGroup = new QGroupBox(QStringLiteral("Название сценария"));
  auto *nameLayout = new QVBoxLayout(nameGroup);
  nameInput_ = new QLineEdit(scenario.name);
  nameInput_->setPlaceholderText(
      QStringLiteral("Например, запись на консультацию"));
  nameLayout->addWidget(nameInput_);
  contentLayout->addWidget(nameGroup);

  auto *greetingGroup =
      new QGroupBox(QStringLiteral("Приветственные сообщения"));
  greetingsLayout_ = new QVBoxLayout(greetingGroup);
  for (const QString &message : scenario.greetings)
    addMessageField(greetingsLayout_, &greetings_, message);
  if (greetings_.isEmpty())
    addMessageField(greetingsLayout_, &greetings_, {});
  auto *addGreeting = new QPushButton(QStringLiteral("+ Добавить приветствие"));
  addGreeting->setObjectName("addContentButton");
  addGreeting->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  addGreeting->setMinimumHeight(40);
  QObject::connect(addGreeting, &QPushButton::clicked, this, [this] {
    addMessageField(greetingsLayout_, &greetings_, {});
  });
  greetingsLayout_->addWidget(addGreeting);
  contentLayout->addWidget(greetingGroup);

  auto *questionsGroup =
      new QGroupBox(QStringLiteral("Вопросы и варианты ответа"));
  questionsLayout_ = new QVBoxLayout(questionsGroup);
  for (const ScenarioQuestion &question : scenario.questions)
    addQuestionField(question);
  auto *addQuestion = new QPushButton(QStringLiteral("+ Добавить вопрос"));
  addQuestion->setObjectName("addContentButton");
  addQuestion->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  addQuestion->setMinimumHeight(40);
  QObject::connect(addQuestion, &QPushButton::clicked, this,
                   [this] { addQuestionField(); });
  questionsLayout_->addWidget(addQuestion);
  contentLayout->addWidget(questionsGroup);

  auto *conclusionGroup =
      new QGroupBox(QStringLiteral("Заключительные сообщения"));
  conclusionsLayout_ = new QVBoxLayout(conclusionGroup);
  for (const QString &message : scenario.conclusions)
    addMessageField(conclusionsLayout_, &conclusions_, message);
  if (conclusions_.isEmpty())
    addMessageField(conclusionsLayout_, &conclusions_, {});
  auto *addConclusion =
      new QPushButton(QStringLiteral("+ Добавить заключительное сообщение"));
  addConclusion->setObjectName("addContentButton");
  addConclusion->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  addConclusion->setMinimumHeight(40);
  QObject::connect(addConclusion, &QPushButton::clicked, this, [this] {
    addMessageField(conclusionsLayout_, &conclusions_, {});
  });
  conclusionsLayout_->addWidget(addConclusion);
  contentLayout->addWidget(conclusionGroup);
  contentLayout->addStretch();

  auto *actions = new QHBoxLayout;
  actions->addStretch();
  auto *cancelButton = new QPushButton(QStringLiteral("Отмена"));
  auto *saveButton = new QPushButton(QStringLiteral("Сохранить сценарий"));
  saveButton->setObjectName("primaryButton");
  actions->addWidget(cancelButton);
  actions->addWidget(saveButton);
  actions->addStretch();
  pageLayout->addLayout(actions);

  QObject::connect(cancelButton, &QPushButton::clicked, this, [this] {
    if (onCancel_)
      onCancel_();
  });
  QObject::connect(saveButton, &QPushButton::clicked, this, [this] {
    if (onSave_)
      onSave_(collectScenario());
  });
}

void ScenarioEditorWidget::addMessageField(QVBoxLayout *layout,
                                           QVector<MessageField> *fields,
                                           const QString &text) {
  auto *row = new QWidget;
  auto *rowLayout = new QHBoxLayout(row);
  rowLayout->setContentsMargins(0, 0, 0, 0);
  auto *input = new QLineEdit(text);
  input->setPlaceholderText(QStringLiteral("Текст сообщения для чат-бота"));
  auto *removeButton = new QPushButton(QStringLiteral("Удалить"));
  rowLayout->addWidget(input, 1);
  rowLayout->addWidget(removeButton);
  layout->addWidget(row);
  fields->append({row, input});

  QObject::connect(
      removeButton, &QPushButton::clicked, this, [layout, fields, row] {
        for (qsizetype index = 0; index < fields->size(); ++index) {
          if (fields->at(index).row == row) {
            fields->removeAt(index);
            break;
          }
        }
        layout->removeWidget(row);
        row->deleteLater();
      });
}

void ScenarioEditorWidget::addQuestionField(const ScenarioQuestion &question) {
  auto *group =
      new QGroupBox(QStringLiteral("Вопрос %1").arg(questions_.size() + 1));
  group->setObjectName("scenarioQuestion");
  auto *groupLayout = new QVBoxLayout(group);
  auto *questionRow = new QHBoxLayout;
  auto *prompt = new QLineEdit(question.prompt);
  prompt->setObjectName("questionPrompt");
  prompt->setPlaceholderText(QStringLiteral("Введите вопрос чат-бота"));
  auto *removeQuestion = new QPushButton(QStringLiteral("Удалить вопрос"));
  questionRow->addWidget(prompt, 1);
  questionRow->addWidget(removeQuestion);
  groupLayout->addLayout(questionRow);

  auto *answerLayout = new QVBoxLayout;
  groupLayout->addLayout(answerLayout);
  QuestionField field{group, prompt, {}};
  for (const QString &answer : question.answers)
    addAnswerField(&field, answerLayout, answer);
  if (field.answers.isEmpty())
    addAnswerField(&field, answerLayout, {});

  auto *addAnswer =
      new QPushButton(QStringLiteral("+ Добавить вариант ответа"));
  QObject::connect(addAnswer, &QPushButton::clicked, this,
                   [this, group, answerLayout] {
                     for (QuestionField &current : questions_) {
                       if (current.group == group) {
                         addAnswerField(&current, answerLayout, {});
                         break;
                       }
                     }
                   });
  groupLayout->addWidget(addAnswer);
  questionsLayout_->addWidget(group);
  questions_.append(field);

  QObject::connect(removeQuestion, &QPushButton::clicked, this, [this, group] {
    for (qsizetype index = 0; index < questions_.size(); ++index) {
      if (questions_.at(index).group == group) {
        questions_.removeAt(index);
        break;
      }
    }
    questionsLayout_->removeWidget(group);
    group->deleteLater();
  });
}

void ScenarioEditorWidget::addAnswerField(QuestionField *question,
                                          QVBoxLayout *layout,
                                          const QString &text) {
  auto *row = new QWidget;
  auto *rowLayout = new QHBoxLayout(row);
  rowLayout->setContentsMargins(18, 0, 0, 0);
  auto *input = new QLineEdit(text);
  input->setObjectName("answerOption");
  input->setPlaceholderText(QStringLiteral("Вариант ответа"));
  auto *removeButton = new QPushButton(QStringLiteral("Удалить"));
  rowLayout->addWidget(input, 1);
  rowLayout->addWidget(removeButton);
  layout->addWidget(row);
  question->answers.append(input);

  QObject::connect(removeButton, &QPushButton::clicked, this,
                   [this, questionGroup = question->group, layout, row, input] {
                     for (QuestionField &current : questions_) {
                       if (current.group == questionGroup) {
                         current.answers.removeOne(input);
                         break;
                       }
                     }
                     layout->removeWidget(row);
                     row->deleteLater();
                   });
}

Scenario ScenarioEditorWidget::collectScenario() const {
  Scenario scenario;
  scenario.name = nameInput_->text().trimmed();
  for (const MessageField &field : greetings_) {
    if (!field.input->text().trimmed().isEmpty())
      scenario.greetings.append(field.input->text().trimmed());
  }
  for (const QuestionField &field : questions_) {
    ScenarioQuestion question;
    question.prompt = field.prompt->text().trimmed();
    for (QLineEdit *answer : field.answers) {
      if (!answer->text().trimmed().isEmpty())
        question.answers.append(answer->text().trimmed());
    }
    if (!question.prompt.isEmpty() || !question.answers.isEmpty())
      scenario.questions.append(question);
  }
  for (const MessageField &field : conclusions_) {
    if (!field.input->text().trimmed().isEmpty())
      scenario.conclusions.append(field.input->text().trimmed());
  }
  return scenario;
}
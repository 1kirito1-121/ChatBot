#include "UiScenario.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QRadioButton>
#include <QButtonGroup>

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

  // --- Название ---
  auto *nameGroup = new QGroupBox(QStringLiteral("Название сценария"));
  auto *nameLayout = new QVBoxLayout(nameGroup);
  nameInput_ = new QLineEdit(scenario.name);
  nameInput_->setPlaceholderText(
      QStringLiteral("Например, запись на консультацию"));
  nameLayout->addWidget(nameInput_);
  contentLayout->addWidget(nameGroup);

  // --- Приветствие (ровно 1) ---
  auto *greetingGroup =
      new QGroupBox(QStringLiteral("Приветственное сообщение"));
  greetingsLayout_ = new QVBoxLayout(greetingGroup);
  addMessageField(greetingsLayout_, &greetings_, 
                  scenario.greetings.isEmpty() ? "" : scenario.greetings.first());
  contentLayout->addWidget(greetingGroup);

  // --- Вопросы ---
  auto *questionsGroup =
      new QGroupBox(QStringLiteral("Вопросы и варианты ответа"));
  questionsLayout_ = new QVBoxLayout(questionsGroup);
  for (const ScenarioQuestion &question : scenario.questions)
    addQuestionField(question);
  contentLayout->addWidget(questionsGroup);

  // Кнопка добавления вопроса
  auto *addQuestion = new QPushButton(QStringLiteral("+ Добавить вопрос"));
  addQuestion->setObjectName("addContentButton");
  addQuestion->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  addQuestion->setMinimumHeight(40);
  QObject::connect(addQuestion, &QPushButton::clicked, this,
                   [this] { addQuestionField(); });
  contentLayout->addWidget(addQuestion);

  // --- Заключение (ровно 1) ---
  auto *conclusionGroup =
      new QGroupBox(QStringLiteral("Заключительное сообщение"));
  conclusionsLayout_ = new QVBoxLayout(conclusionGroup);
  addMessageField(conclusionsLayout_, &conclusions_, 
                  scenario.conclusions.isEmpty() ? "" : scenario.conclusions.first());
  contentLayout->addWidget(conclusionGroup);
  
  contentLayout->addStretch();

  // --- Кнопки сохранения ---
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
  rowLayout->addWidget(input, 1);
  layout->addWidget(row);
  fields->append({row, input});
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
  
  QuestionField field;
  field.group = group;
  field.prompt = prompt;
  field.radioGroup = new QButtonGroup(group);
  
  // Определяем правильный индекс (если -1, делаем первый правильным)
  int correctIdx = question.correctAnswerIndex;
  if (correctIdx < 0 && !question.answers.isEmpty()) {
      correctIdx = 0;
  }
  
  // Загружаем существующие ответы
  for (int i = 0; i < question.answers.size(); ++i) {
    addAnswerField(&field, answerLayout, question.answers[i], i == correctIdx);
  }
  
  // Если ответов не было, создаем один пустой и делаем его правильным по умолчанию
  if (field.answers.isEmpty()) {
    addAnswerField(&field, answerLayout, "", true);
  }

  auto *addAnswer = new QPushButton(QStringLiteral("+ Добавить вариант ответа"));
  QObject::connect(addAnswer, &QPushButton::clicked, this,
                   [this, group, answerLayout] {
                     for (QuestionField &current : questions_) {
                       if (current.group == group) {
                         addAnswerField(&current, answerLayout, "", false);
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
                                          const QString &text, bool isCorrect) {
  auto *row = new QWidget;
  auto *rowLayout = new QHBoxLayout(row);
  rowLayout->setContentsMargins(18, 0, 0, 0);
  
  // Радиокнопка для выбора правильного ответа
  auto *radio = new QRadioButton;
  question->radioGroup->addButton(radio);
  radio->setChecked(isCorrect);

  auto *input = new QLineEdit(text);
  input->setObjectName("answerOption");
  input->setPlaceholderText(QStringLiteral("Вариант ответа"));
  auto *removeButton = new QPushButton(QStringLiteral("Удалить"));
  
  rowLayout->addWidget(radio);
  rowLayout->addWidget(input, 1);
  rowLayout->addWidget(removeButton);
  layout->addWidget(row);
  
  // Сохраняем пару (поле ввода + радиокнопка)
  question->answers.append({input, radio});

  QObject::connect(removeButton, &QPushButton::clicked, this,
                   [this, questionGroup = question->group, layout, row, radio] {
                     for (QuestionField &current : questions_) {
                       if (current.group == questionGroup) {
                         // Находим и удаляем пару по радиокнопке
                         for (int i = 0; i < current.answers.size(); ++i) {
                             if (current.answers[i].radio == radio) {
                                 current.answers.removeAt(i);
                                 break;
                             }
                         }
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
  
  // Приветствие
  if (!greetings_.isEmpty() && !greetings_.first().input->text().trimmed().isEmpty()) {
    scenario.greetings.append(greetings_.first().input->text().trimmed());
  }
  
  // Вопросы
  for (const QuestionField &field : questions_) {
    ScenarioQuestion question;
    question.prompt = field.prompt->text().trimmed();
    
    int correctIndex = -1;
    // Собираем только непустые ответы и сразу вычисляем правильный индекс
    for (int i = 0; i < field.answers.size(); ++i) {
      const QString text = field.answers[i].input->text().trimmed();
      if (!text.isEmpty()) {
        if (field.answers[i].radio->isChecked()) {
            correctIndex = question.answers.size(); // Индекс в новом массиве непустых ответов
        }
        question.answers.append(text);
      }
    }
    
    // Если правильный ответ не выбран, делаем первый правильным
    if (correctIndex == -1 && !question.answers.isEmpty()) {
        correctIndex = 0;
    }
    
    question.correctAnswerIndex = correctIndex;
    
    if (!question.prompt.isEmpty() || !question.answers.isEmpty())
      scenario.questions.append(question);
  }

  // Заключение
  if (!conclusions_.isEmpty() && !conclusions_.first().input->text().trimmed().isEmpty()) {
    scenario.conclusions.append(conclusions_.first().input->text().trimmed());
  }
  
  return scenario;
}
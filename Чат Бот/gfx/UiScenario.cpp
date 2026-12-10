#include "UiScenario.h"

#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QVBoxLayout>
#include <climits>

namespace {

const char *kImportInstruction =
    "Скопируйте эту инструкцию и вставьте её в ИИ вместе с просьбой "
    "сгенерировать вопросы.\n\n"
    "Формат ответа ИИ:\n"
    "  Строка без отступа — текст вопроса.\n"
    "  Строка, начинающаяся с «-», — вариант ответа.\n"
    "  Строка, начинающаяся с «*» или «[x]», — ПРАВИЛЬНЫЙ вариант.\n"
    "  Пустая строка — конец вопроса (необязательно).\n\n"
    "Пример:\n"
    "Сколько будет 2+2?\n"
    "- 3\n"
    "* 4\n"
    "- 5\n\n"
    "Какая столица России?\n"
    "- Санкт-Петербург\n"
    "* Москва\n"
    "- Казань\n\n"
    "У каждого вопроса должен быть ровно один правильный вариант.\n";

} // namespace

ScenarioEditorWidget::ScenarioEditorWidget(const Scenario &scenario,
                                           SaveHandler onSave,
                                           CancelHandler onCancel,
                                           QWidget *parent)
    : QWidget(parent), onSave_(std::move(onSave)),
      onCancel_(std::move(onCancel)) {
  scenarioId_ = scenario.id;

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

  auto *headerRow = new QHBoxLayout;
  auto *heading = new QLabel(scenario.name.isEmpty()
                                 ? QStringLiteral("Новый сценарий")
                                 : QStringLiteral("Редактирование сценария"));
  heading->setObjectName("pageTitle");
  heading->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  headerRow->addWidget(heading, 1);

  auto *importButton =
      new QPushButton(QStringLiteral("📋 Вставить из текста"));
  importButton->setObjectName("importButton");
  importButton->setToolTip(
      QStringLiteral("Вставить вопросы и ответы из текста (например, из ИИ)"));
  importButton->setCursor(Qt::PointingHandCursor);
  headerRow->addWidget(importButton, 0, Qt::AlignRight | Qt::AlignVCenter);

  pageLayout->addLayout(headerRow);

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
      new QGroupBox(QStringLiteral("Приветственное сообщение"));
  greetingsLayout_ = new QVBoxLayout(greetingGroup);
  addMessageField(greetingsLayout_, &greetings_,
                  scenario.greetings.isEmpty() ? QString()
                                               : scenario.greetings.first());
  contentLayout->addWidget(greetingGroup);

  auto *questionsGroup =
      new QGroupBox(QStringLiteral("Вопросы и варианты ответа"));
  questionsLayout_ = new QVBoxLayout(questionsGroup);
  for (const ScenarioQuestion &question : scenario.questions)
    addQuestionField(question);
  contentLayout->addWidget(questionsGroup);

  auto *addQuestion = new QPushButton(QStringLiteral("+ Добавить вопрос"));
  addQuestion->setObjectName("addContentButton");
  addQuestion->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  addQuestion->setMinimumHeight(40);
  QObject::connect(addQuestion, &QPushButton::clicked, this,
                   [this] { addQuestionField(); });
  contentLayout->addWidget(addQuestion);

  auto *finalsGroup =
      new QGroupBox(QStringLiteral("Финальные сообщения по баллам"));
  finalsLayout_ = new QVBoxLayout(finalsGroup);
  if (!scenario.finals.isEmpty()) {
    for (const FinalBlock &block : scenario.finals)
      addFinalField(finalsLayout_, block);
  } else if (!scenario.conclusions.isEmpty()) {
    FinalBlock legacy;
    legacy.minScore = 0;
    legacy.maxScore = scenario.maxScore();
    legacy.text = scenario.conclusions.first();
    addFinalField(finalsLayout_, legacy);
  } else {
    addFinalField(finalsLayout_,
                  FinalBlock{0, scenario.maxScore(), QString()});
  }
  contentLayout->addWidget(finalsGroup);

  auto *addFinal = new QPushButton(QStringLiteral("+ Добавить финальный блок"));
  addFinal->setObjectName("addContentButton");
  addFinal->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  addFinal->setMinimumHeight(40);
  QObject::connect(addFinal, &QPushButton::clicked, this, [this] {
    FinalBlock block;
    block.minScore = 0;
    block.maxScore = INT_MAX;
    addFinalField(finalsLayout_, block);
  });
  contentLayout->addWidget(addFinal);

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

  QObject::connect(importButton, &QPushButton::clicked, this,
                   [this] { importFromText(); });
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
  groupLayout->setSpacing(8);

  auto *questionRow = new QHBoxLayout;
  auto *prompt = new QLineEdit(question.prompt);
  prompt->setObjectName("questionPrompt");
  prompt->setPlaceholderText(QStringLiteral("Введите вопрос чат-бота"));
  auto *removeQuestion = new QPushButton(QStringLiteral("Удалить вопрос"));
  removeQuestion->setObjectName("dangerButton");
  removeQuestion->setCursor(Qt::PointingHandCursor);
  questionRow->addWidget(prompt, 1);
  questionRow->addWidget(removeQuestion);
  groupLayout->addLayout(questionRow);

  auto *answerLayout = new QVBoxLayout;
  answerLayout->setSpacing(6);
  groupLayout->addLayout(answerLayout);

  QuestionField field;
  field.group = group;
  field.prompt = prompt;

  int correctIdx = question.correctAnswerIndex;
  if (correctIdx < 0 && !question.answers.isEmpty())
    correctIdx = 0;

  for (int i = 0; i < question.answers.size(); ++i)
    addAnswerField(&field, answerLayout, question.answers[i], i == correctIdx);

  if (field.answers.isEmpty())
    addAnswerField(&field, answerLayout, QString(), true);

  auto *addAnswer =
      new QPushButton(QStringLiteral("+ Добавить вариант ответа"));
  addAnswer->setObjectName("addAnswerButton");
  addAnswer->setCursor(Qt::PointingHandCursor);
  QObject::connect(addAnswer, &QPushButton::clicked, this,
                   [this, group, answerLayout] {
                     for (QuestionField &current : questions_) {
                       if (current.group == group) {
                         addAnswerField(&current, answerLayout, QString(),
                                        false);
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
  rowLayout->setSpacing(8);

  auto *radio = new QRadioButton;
  radio->setChecked(isCorrect);
  radio->setToolTip(QStringLiteral("Отметьте правильный вариант ответа"));

  auto *input = new QLineEdit(text);
  input->setObjectName("answerOption");
  input->setPlaceholderText(QStringLiteral("Вариант ответа"));

  auto *removeButton = new QPushButton(QStringLiteral("Удалить"));
  removeButton->setObjectName("dangerButton");
  removeButton->setCursor(Qt::PointingHandCursor);

  rowLayout->addWidget(radio);
  rowLayout->addWidget(input, 1);
  rowLayout->addWidget(removeButton);
  layout->addWidget(row);

  question->answers.append({input, radio});

  QObject::connect(
      removeButton, &QPushButton::clicked, this,
      [this, questionGroup = question->group, layout, row, radio] {
        for (QuestionField &current : questions_) {
          if (current.group == questionGroup) {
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

void ScenarioEditorWidget::addFinalField(QVBoxLayout *layout,
                                         const FinalBlock &block) {
  auto *row = new QWidget;
  auto *rowLayout = new QHBoxLayout(row);
  rowLayout->setContentsMargins(0, 0, 0, 0);
  rowLayout->setSpacing(8);

  auto *minInput = new QLineEdit(QString::number(block.minScore));
  minInput->setPlaceholderText(QStringLiteral("от"));
  minInput->setMaximumWidth(60);

  auto *maxInput = new QLineEdit(block.maxScore == INT_MAX
                                     ? QStringLiteral("∞")
                                     : QString::number(block.maxScore));
  maxInput->setPlaceholderText(QStringLiteral("до"));
  maxInput->setMaximumWidth(60);

  auto *textInput = new QLineEdit(block.text);
  textInput->setPlaceholderText(
      QStringLiteral("Текст финального сообщения для этого диапазона"));

  auto *removeButton = new QPushButton(QStringLiteral("Удалить"));
  removeButton->setObjectName("dangerButton");
  removeButton->setCursor(Qt::PointingHandCursor);

  rowLayout->addWidget(new QLabel(QStringLiteral("Баллы:")));
  rowLayout->addWidget(minInput);
  rowLayout->addWidget(new QLabel(QStringLiteral("—")));
  rowLayout->addWidget(maxInput);
  rowLayout->addWidget(textInput, 1);
  rowLayout->addWidget(removeButton);
  layout->addWidget(row);

  finals_.append({row, minInput, maxInput, textInput});

  QObject::connect(removeButton, &QPushButton::clicked, this,
                   [this, row, minInput] {
                     for (int i = 0; i < finals_.size(); ++i) {
                       if (finals_[i].minInput == minInput) {
                         finals_.removeAt(i);
                         break;
                       }
                     }
                     finalsLayout_->removeWidget(row);
                     row->deleteLater();
                   });
}

void ScenarioEditorWidget::importFromText() {
  QDialog dialog(this);
  dialog.setWindowTitle(QStringLiteral("Вставить из текста"));
  dialog.resize(680, 620);
  auto *layout = new QVBoxLayout(&dialog);

  auto *helpRow = new QHBoxLayout;
  helpRow->addWidget(new QLabel(QStringLiteral("Инструкция для ИИ:")));
  helpRow->addStretch();
  auto *helpButton =
      new QPushButton(QStringLiteral("📋 Скопировать инструкцию"));
  helpButton->setObjectName("addContentButton");
  helpButton->setCursor(Qt::PointingHandCursor);
  helpRow->addWidget(helpButton);
  layout->addLayout(helpRow);

  auto *instruction = new QPlainTextEdit;
  instruction->setReadOnly(true);
  instruction->setPlainText(QString::fromUtf8(kImportInstruction));
  instruction->setMaximumHeight(180);
  layout->addWidget(instruction);

  layout->addWidget(new QLabel(QStringLiteral("Вставьте ответ ИИ сюда:")));

  auto *editor = new QPlainTextEdit;
  editor->setPlaceholderText(QStringLiteral(
      "Строка без отступа — вопрос\n"
      "- вариант\n"
      "* правильный вариант"));
  layout->addWidget(editor, 1);

  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok |
                                       QDialogButtonBox::Cancel);
  layout->addWidget(buttons);

  QObject::connect(helpButton, &QPushButton::clicked, &dialog, [this] {
    QApplication::clipboard()->setText(QString::fromUtf8(kImportInstruction));
    QMessageBox::information(
        this, QStringLiteral("Скопировано"),
        QStringLiteral("Инструкция скопирована в буфер обмена."));
  });

  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);

  if (dialog.exec() != QDialog::Accepted)
    return;

  const QString text = editor->toPlainText();
  if (text.trimmed().isEmpty())
    return;

  static const QRegularExpression answerRe(
      QStringLiteral("^\\s*([-*]|\\[x\\]|\\[X\\])\\s+(.*)$"));

  QString currentPrompt;
  QVector<QString> currentAnswers;
  int currentCorrect = -1;

  auto flushQuestion = [&]() {
    if (currentPrompt.trimmed().isEmpty() && currentAnswers.isEmpty())
      return;
    ScenarioQuestion q;
    q.prompt = currentPrompt.trimmed();
    q.answers = currentAnswers;
    q.correctAnswerIndex = currentCorrect;
    addQuestionField(q);
    currentPrompt.clear();
    currentAnswers.clear();
    currentCorrect = -1;
  };

  const QStringList lines = text.split('\n');
  for (const QString &line : lines) {
    if (line.trimmed().isEmpty())
      continue;

    const QRegularExpressionMatch match = answerRe.match(line);
    if (match.hasMatch()) {
      const QString marker = match.captured(1);
      const QString content = match.captured(2).trimmed();
      if (content.isEmpty())
        continue;
      const bool isCorrect =
          (marker == QStringLiteral("*") ||
           marker.compare(QStringLiteral("[x]"), Qt::CaseInsensitive) == 0);
      if (isCorrect && currentCorrect < 0)
        currentCorrect = currentAnswers.size();
      currentAnswers.append(content);
    } else {
      flushQuestion();
      currentPrompt = line;
    }
  }
  flushQuestion();

  QMessageBox::information(this, QStringLiteral("Импорт"),
                           QStringLiteral("Вопросы добавлены в редактор."));
}

Scenario ScenarioEditorWidget::collectScenario() const {
  Scenario scenario;
  scenario.id = scenarioId_;
  scenario.name = nameInput_->text().trimmed();

  if (!greetings_.isEmpty() &&
      !greetings_.first().input->text().trimmed().isEmpty()) {
    scenario.greetings.append(greetings_.first().input->text().trimmed());
  }

  for (const QuestionField &field : questions_) {
    ScenarioQuestion question;
    question.prompt = field.prompt->text().trimmed();

    for (int i = 0; i < field.answers.size(); ++i) {
      const QString text = field.answers[i].input->text().trimmed();
      if (text.isEmpty())
        continue;
      const int newIndex = question.answers.size();
      question.answers.append(text);
      if (field.answers[i].radio->isChecked())
        question.correctAnswerIndex = newIndex;
    }

    if (question.correctAnswerIndex < 0 && !question.answers.isEmpty())
      question.correctAnswerIndex = 0;

    if (!question.prompt.isEmpty() || !question.answers.isEmpty())
      scenario.questions.append(question);
  }

  for (const FinalField &field : finals_) {
    FinalBlock block;
    bool okMin = false;
    bool okMax = false;
    block.minScore = field.minInput->text().trimmed().toInt(&okMin);
    if (!okMin)
      block.minScore = 0;

    const QString maxText = field.maxInput->text().trimmed();
    if (maxText.isEmpty() || maxText == QStringLiteral("∞")) {
      block.maxScore = INT_MAX;
    } else {
      block.maxScore = maxText.toInt(&okMax);
      if (!okMax)
        block.maxScore = INT_MAX;
    }

    block.text = field.textInput->text().trimmed();
    if (!block.text.isEmpty())
      scenario.finals.append(block);
  }

  if (!scenario.finals.isEmpty())
    scenario.conclusions = {scenario.finals.first().text};

  return scenario;
}
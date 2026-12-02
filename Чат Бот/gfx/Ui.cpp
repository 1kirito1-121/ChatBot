#include "Ui.h"

#include "UiStyle.h"

#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), scenarioManager_(QStandardPaths::writableLocation(
                               QStandardPaths::AppDataLocation)) {
  setWindowTitle(QStringLiteral("Редактор чат-бота"));
  resize(920, 700);
  setMinimumSize(680, 520);
  setStyleSheet(applicationStyleSheet());

  pages_ = new QStackedWidget;
  auto *listPage = new QWidget;
  auto *outerLayout = new QHBoxLayout(listPage);
  outerLayout->setContentsMargins(24, 20, 24, 20);
  outerLayout->addStretch();

  auto *content = new QWidget;
  content->setMaximumWidth(700);
  content->setMinimumWidth(560);
  auto *pageLayout = new QVBoxLayout(content);
  pageLayout->setContentsMargins(0, 0, 0, 0);
  pageLayout->setSpacing(14);
  outerLayout->addWidget(content);
  outerLayout->addStretch();

  auto *heading = new QLabel(QStringLiteral("Сценарии чат-бота"));
  heading->setObjectName("pageTitle");
  heading->setAlignment(Qt::AlignCenter);
  pageLayout->addWidget(heading);

  auto *description = new QLabel(QStringLiteral(
      "Выберите сценарий для редактирования или создайте новый."));
  description->setAlignment(Qt::AlignCenter);
  description->setStyleSheet("color: #626a66;");
  pageLayout->addWidget(description);

  launchButton_ = new QPushButton(QStringLiteral("▶"));
  launchButton_->setObjectName("launchButton");
  launchButton_->setAccessibleName(QStringLiteral("Запустить бота"));
  launchButton_->setToolTip(QStringLiteral("Запустить бота"));
  launchButton_->setFixedSize(76, 76);
  launchButton_->setEnabled(false);
  auto *launchColumn = new QVBoxLayout;
  launchColumn->setSpacing(6);
  launchColumn->setAlignment(Qt::AlignCenter);
  launchColumn->addWidget(launchButton_, 0, Qt::AlignCenter);
  auto *launchCaption = new QLabel(QStringLiteral("Запустить бота"));
  launchCaption->setAlignment(Qt::AlignCenter);
  launchCaption->setStyleSheet("color: #545d58; font-weight: 600;");
  launchColumn->addWidget(launchCaption);
  auto *launchRow = new QHBoxLayout;
  launchRow->addStretch();
  launchRow->addLayout(launchColumn);
  launchRow->addStretch();
  pageLayout->addSpacing(10);
  pageLayout->addLayout(launchRow);
  pageLayout->addSpacing(6);

  scenarioList_ = new QListWidget;
  scenarioList_->setSpacing(5);
  pageLayout->addWidget(scenarioList_, 1);

  auto *actions = new QHBoxLayout;
  auto *addButton = new QPushButton(QStringLiteral("+ Добавить сценарий"));
  addButton->setObjectName("primaryButton");
  auto *editButton = new QPushButton(QStringLiteral("Редактировать"));
  editButton->setEnabled(false);
  auto *deleteButton = new QPushButton(QStringLiteral("Удалить сценарий"));
  deleteButton->setEnabled(false);
  actions->addWidget(addButton);
  actions->addWidget(editButton);
  actions->addWidget(deleteButton);
  actions->insertStretch(0);
  actions->addStretch();
  pageLayout->addLayout(actions);

  pages_->addWidget(listPage);
  setCentralWidget(pages_);

  QObject::connect(addButton, &QPushButton::clicked, this,
                   [this] { showEditor(); });
  QObject::connect(launchButton_, &QPushButton::clicked, this, [this] {
    if (botRunner_ && botRunner_->isRunning()) {
      botRunner_->stop();
      return;
    }

    const int row = scenarioList_->currentRow();
    if (row < 0 || row >= scenarios_.size())
      return;

    bool accepted = false;
    const QString token = QInputDialog::getText(
        this, QStringLiteral("Подключение к MAX"),
        QStringLiteral("Токен бота (можно задать MAX_BOT_TOKEN):"),
        QLineEdit::Password, qEnvironmentVariable("MAX_BOT_TOKEN"), &accepted);
    if (!accepted)
      return;
    const QString chatId = QInputDialog::getText(
        this, QStringLiteral("Подключение к MAX"),
        QStringLiteral("ID чата (можно задать MAX_CHAT_ID):"),
        QLineEdit::Normal, qEnvironmentVariable("MAX_CHAT_ID"), &accepted);
    if (!accepted)
      return;

    BotCredentials credentials;
    QString error;
    if (!parseBotCredentials(token, chatId, &credentials, &error)) {
      QMessageBox::warning(this, QStringLiteral("Проверьте настройки"), error);
      return;
    }

    botRunner_ = new BotRunner(this);
    BotRunner *runner = botRunner_;
    QObject::connect(
        runner, &BotRunner::statusChanged, this,
        [this](const QString &status) { statusBar()->showMessage(status); });
    QObject::connect(runner, &BotRunner::errorOccurred, this,
                     [this](const QString &errorMessage) {
                       QMessageBox::warning(this, QStringLiteral("Ошибка MAX"),
                                            errorMessage);
                     });
    QObject::connect(runner, &BotRunner::stopped, this, [this, runner] {
      if (botRunner_ != runner)
        return;
      botRunner_ = nullptr;
      launchButton_->setText(QStringLiteral("▶"));
      launchButton_->setAccessibleName(QStringLiteral("Запустить бота"));
      launchButton_->setToolTip(QStringLiteral("Запустить бота"));
      launchButton_->setEnabled(scenarioList_->currentRow() >= 0);
      runner->deleteLater();
    });
    if (!runner->start(credentials.token, credentials.chatId,
                       scenarios_.at(row), &error)) {
      QMessageBox::warning(this, QStringLiteral("Ошибка запуска"), error);
      botRunner_ = nullptr;
      runner->deleteLater();
      return;
    }
    launchButton_->setText(QStringLiteral("■"));
    launchButton_->setAccessibleName(QStringLiteral("Остановить бота"));
    launchButton_->setToolTip(QStringLiteral("Остановить бота"));
  });
  QObject::connect(scenarioList_, &QListWidget::currentRowChanged, this,
                   [this, editButton, deleteButton](int row) {
                     const bool hasSelection = row >= 0;
                     editButton->setEnabled(hasSelection);
                     deleteButton->setEnabled(hasSelection);
                     launchButton_->setEnabled(
                         hasSelection ||
                         (botRunner_ && botRunner_->isRunning()));
                   });
  QObject::connect(editButton, &QPushButton::clicked, this, [this] {
    const int row = scenarioList_->currentRow();
    if (row >= 0 && row < scenarios_.size())
      showEditor(row);
  });
  QObject::connect(deleteButton, &QPushButton::clicked, this, [this] {
    const int row = scenarioList_->currentRow();
    if (row < 0 || row >= scenarios_.size())
      return;
    QString error;
    if (!scenarioManager_.removeScenario(scenarios_.at(row), &error)) {
      QMessageBox::warning(this, QStringLiteral("Ошибка удаления"), error);
      return;
    }
    scenarios_.removeAt(row);
    refreshScenarioList();
  });
  QObject::connect(
      scenarioList_, &QListWidget::itemDoubleClicked, this,
      [this](QListWidgetItem *item) { showEditor(scenarioList_->row(item)); });

  QString loadError;
  scenarios_ = scenarioManager_.loadScenarios(&loadError);
  if (!loadError.isEmpty())
    QMessageBox::warning(this, QStringLiteral("Ошибка чтения сценариев"),
                         loadError);
  refreshScenarioList();
}

void MainWindow::refreshScenarioList() {
  scenarioList_->clear();
  for (const Scenario &scenario : scenarios_) {
    const QString label =
        QStringLiteral("%1   ·   %2 вопрос(ов)")
            .arg(scenario.name, QString::number(scenario.questions.size()));
    auto *item = new QListWidgetItem(label);
    item->setTextAlignment(Qt::AlignCenter);
    scenarioList_->addItem(item);
  }
}

void MainWindow::showEditor(int scenarioIndex) {
  const Scenario initial =
      scenarioIndex >= 0 && scenarioIndex < scenarios_.size()
          ? scenarios_.at(scenarioIndex)
          : Scenario{QStringLiteral("Новый сценарий"), {}, {}, {}, {}};
  if (editor_) {
    pages_->removeWidget(editor_);
    editor_->deleteLater();
  }
  editor_ = new ScenarioEditorWidget(
      initial,
      [this, scenarioIndex](Scenario scenario) {
        if (scenario.name.isEmpty())
          scenario.name = QStringLiteral("Без названия");
        QString error;
        if (!scenarioManager_.saveScenario(&scenario, &error)) {
          QMessageBox::warning(this, QStringLiteral("Ошибка сохранения"),
                               error);
          return;
        }
        if (scenarioIndex >= 0 && scenarioIndex < scenarios_.size())
          scenarios_[scenarioIndex] = scenario;
        else
          scenarios_.append(scenario);
        refreshScenarioList();
        showScenarioList();
      },
      [this] { showScenarioList(); });
  pages_->addWidget(editor_);
  pages_->setCurrentWidget(editor_);
}

void MainWindow::showScenarioList() {
  if (editor_) {
    pages_->removeWidget(editor_);
    editor_->deleteLater();
    editor_ = nullptr;
  }
  pages_->setCurrentIndex(0);
}

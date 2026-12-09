#pragma once

#include "../include/BotCredentials.h"
#include "../include/BotRunner.h"
#include "../include/HttpClient.h"
#include "../include/ScenarioManager.h"
#include "UiScenario.h"

#include <QMainWindow>

class QListWidget;
class QPushButton;
class QStackedWidget;

class MainWindow final : public QMainWindow {
public:
  explicit MainWindow(QWidget *parent = nullptr);

private:
  void refreshScenarioList();
  void showEditor(int scenarioIndex = -1);
  void showScenarioList();
  void changeToken();

  QListWidget *scenarioList_ = nullptr;
    QLineEdit *adminChatIdInput_ = nullptr;
  QPushButton *launchButton_ = nullptr;
  QPushButton *changeTokenButton_ = nullptr;
  QStackedWidget *pages_ = nullptr;
  ScenarioEditorWidget *editor_ = nullptr;
  BotRunner *botRunner_ = nullptr;
  HttpClient *httpFinder_ = nullptr;
  ScenarioManager scenarioManager_;
  QVector<Scenario> scenarios_;
};
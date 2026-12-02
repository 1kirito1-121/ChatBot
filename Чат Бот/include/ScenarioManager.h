#pragma once

#include "Scenario.h"

#include <QString>
#include <QVector>

class ScenarioManager {
public:
  explicit ScenarioManager(QString directory);

  QVector<Scenario> loadScenarios(QString *error = nullptr) const;
  bool saveScenario(Scenario *scenario, QString *error = nullptr) const;
  bool removeScenario(const Scenario &scenario, QString *error = nullptr) const;

private:
  QString scenarioFilePath(const QString &id) const;

  QString directory_;
};
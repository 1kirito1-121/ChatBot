#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct ScenarioQuestion {
  QString prompt;
  QStringList answers;
};

struct Scenario {
  QString name;
  QStringList greetings;
  QVector<ScenarioQuestion> questions;
  QStringList conclusions;
  QString id;
};
#pragma once
#include <QString>
#include <QVector>

struct ScenarioQuestion {
  QString prompt;
  QVector<QString> answers;
  int correctAnswerIndex = -1; 
};

struct Scenario {
  QString id;
  QString name;
  QVector<QString> greetings;
  QVector<ScenarioQuestion> questions;
  QVector<QString> conclusions;
};
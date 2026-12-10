#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QVector>
#include <climits>

struct ScenarioQuestion {
  QString prompt;
  QVector<QString> answers;

  int correctAnswerIndex = -1;
  QVector<int> correctIndexes;

  bool isMultiChoice() const { return correctIndexes.size() > 1; }

  QVector<int> effectiveCorrectIndexes() const {
    QVector<int> result;
    const auto inRange = [this](int i) { return i >= 0 && i < answers.size(); };
    if (!correctIndexes.isEmpty()) {
      for (int i : correctIndexes) {
        if (inRange(i) && !result.contains(i))
          result.append(i);
      }
      if (!result.isEmpty())
        return result;
    }
    if (inRange(correctAnswerIndex))
      result.append(correctAnswerIndex);
    return result;
  }

  void syncLegacyCorrectIndex() {
    correctAnswerIndex = correctIndexes.isEmpty() ? -1 : correctIndexes.first();
  }

  void setSingleCorrect(int index) {
    correctIndexes.clear();
    correctAnswerIndex = index;
    if (index >= 0)
      correctIndexes.append(index);
  }

  void setMultiCorrect(const QVector<int> &indexes) {
    correctIndexes = indexes;
    syncLegacyCorrectIndex();
  }
};

struct FinalBlock {
  int minScore = 0;
  int maxScore = INT_MAX;
  QString text;

  bool matches(int score) const {
    return score >= minScore && score <= maxScore;
  }
};

struct Scenario {
  QString id;
  QString name;
  QVector<QString> greetings;
  QVector<ScenarioQuestion> questions;
  QVector<QString> conclusions;
  QVector<FinalBlock> finals;

  QString finalTextForScore(int score) const {
    if (!finals.isEmpty()) {
      for (const FinalBlock &block : finals) {
        if (block.matches(score))
          return block.text;
      }
      const FinalBlock *best = &finals.first();
      for (const FinalBlock &block : finals) {
        if (block.maxScore > best->maxScore)
          best = &block;
      }
      return best->text;
    }
    if (!conclusions.isEmpty())
      return conclusions.first();
    return QString();
  }

  int maxScore() const { return questions.size(); }
};
#pragma once

#include <QString>

struct BotCredentials {
  QString token;
  qint64 chatId = 0;
};

bool parseBotCredentials(const QString &token, const QString &chatId,
                         BotCredentials *credentials, QString *error = nullptr);

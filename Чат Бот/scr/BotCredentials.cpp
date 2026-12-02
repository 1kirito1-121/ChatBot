#include "../include/BotCredentials.h"

bool parseBotCredentials(const QString &token, const QString &chatId,
                         BotCredentials *credentials, QString *error) {
  if (!credentials) {
    if (error)
      *error = QStringLiteral("Не удалось получить настройки бота");
    return false;
  }

  bool chatIdValid = false;
  const qint64 parsedChatId = chatId.trimmed().toLongLong(&chatIdValid);
  if (token.trimmed().isEmpty()) {
    if (error)
      *error = QStringLiteral("Введите токен бота MAX");
    return false;
  }
  if (!chatIdValid || parsedChatId <= 0) {
    if (error)
      *error = QStringLiteral("ID чата должен быть положительным числом");
    return false;
  }

  credentials->token = token.trimmed();
  credentials->chatId = parsedChatId;
  return true;
}

#include "../include/FileManager.h"

#include <QFile>
#include <QString>

std::vector<std::string>
FileManager::readFile(const std::string &directory) const {
  QFile file(
      QString::fromUtf8(directory.data(), static_cast<int>(directory.size())));
  std::vector<std::string> lines;

  if (!file.open(QIODevice::ReadOnly))
    return lines;

  while (!file.atEnd()) {
    QByteArray line = file.readLine();
    if (line.endsWith('\n'))
      line.chop(1);
    if (line.endsWith('\r'))
      line.chop(1);
    lines.emplace_back(line.constData(), static_cast<std::size_t>(line.size()));
  }

  return lines;
}

void FileManager::writeFile(const std::string &directory,
                            const std::vector<std::string> &data) const {
  QFile file(
      QString::fromUtf8(directory.data(), static_cast<int>(directory.size())));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    return;

  for (const std::string &line : data) {
    file.write(line.data(), static_cast<qint64>(line.size()));
    file.write("\n", 1);
  }
}
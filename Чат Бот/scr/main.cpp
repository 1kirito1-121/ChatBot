#include "../gfx/Ui.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[]) {
  QApplication application(argc, argv);
  QCoreApplication::setOrganizationName(QStringLiteral("ChatBotEditor"));
  QCoreApplication::setApplicationName(QStringLiteral("ChatBotEditor"));

  MainWindow window;
  window.show();
  return application.exec();
}

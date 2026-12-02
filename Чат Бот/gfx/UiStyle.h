#pragma once

#include <QString>

inline QString applicationStyleSheet() {
  return QStringLiteral(R"(
        QWidget { background: #f1f2f1; color: #26312d; font-size: 14px; }
        QLabel#pageTitle { font-size: 24px; font-weight: 700; color: #26312d; }
        QListWidget { background: #f1f2f1; border: 1px solid #c9cecb; border-radius: 4px; padding: 8px; }
        QListWidget::item { min-height: 42px; padding: 10px; border: 1px solid #d9ddda; border-radius: 4px; }
        QListWidget::item:selected { background: #dfe3e0; color: #26312d; border-color: #9da8a1; }
        QGroupBox { background: #f1f2f1; border: 1px solid #c9cecb; border-radius: 4px; margin-top: 12px; padding: 14px 10px 10px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
        QLineEdit { background: #f1f2f1; border: 1px solid #c9cecb; border-radius: 4px; padding: 9px; selection-background-color: #707a74; }
        QLineEdit:focus { border: 1px solid #707a74; }
        QPushButton { background: #f1f2f1; border: 1px solid #c9cecb; border-radius: 4px; padding: 8px 12px; }
        QPushButton:hover { background: #e5e7e5; }
        QPushButton#primaryButton { color: #f1f2f1; background: #545d58; border-color: #545d58; font-weight: 600; }
        QPushButton#primaryButton:hover { background: #424a45; }
        QPushButton#addContentButton { color: #225b48; background: #e2eee8; border: 1px solid #a9c7b7; border-radius: 4px; padding: 10px 16px; font-weight: 600; }
        QPushButton#addContentButton:hover { background: #d4e7dc; border-color: #7da990; }
        QPushButton#addContentButton:pressed { background: #c4dece; }
        QPushButton#launchButton { color: #f1f2f1; background: #545d58; border: 0; border-radius: 38px; font-weight: 700; font-size: 24px; }
        QPushButton#launchButton:hover { background: #424a45; }
        QPushButton#launchButton:pressed { background: #343b37; }
        QPushButton:disabled { color: #9da49f; background: #e6e8e6; border-color: #d5d9d6; }
        QScrollArea { background: #f1f2f1; }
    )");
}

#pragma once

#include <QString>

inline QString applicationStyleSheet() {
  return QStringLiteral(R"(
        QWidget { background: #f1f2f1; color: #26312d; font-size: 14px; }
        QLabel#pageTitle { font-size: 24px; font-weight: 700; color: #26312d; }

        QListWidget { background: #f1f2f1; border: 1px solid #c9cecb; border-radius: 6px; padding: 8px; }
        QListWidget::item { min-height: 42px; padding: 10px; border: 1px solid #d9ddda; border-radius: 6px; }
        QListWidget::item:selected { background: #dfe3e0; color: #26312d; border-color: #9da8a1; }

        QGroupBox { background: #ffffff; border: 1px solid #d5d9d6; border-radius: 8px; margin-top: 14px; padding: 16px 12px 12px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #3a433f; }

        QLineEdit { background: #ffffff; border: 1px solid #c9cecb; border-radius: 6px; padding: 9px; selection-background-color: #707a74; }
        QLineEdit:focus { border: 1px solid #707a74; }
        QLineEdit:hover { border-color: #aab3ae; }

        QPlainTextEdit { background: #ffffff; border: 1px solid #c9cecb; border-radius: 6px; padding: 9px; selection-background-color: #707a74; }
        QPlainTextEdit:focus { border: 1px solid #707a74; }

        QRadioButton { spacing: 8px; }
        QRadioButton::indicator { width: 18px; height: 18px; border: 1px solid #9da8a1; border-radius: 9px; background: #ffffff; }
        QRadioButton::indicator:hover { border-color: #707a74; }
        QRadioButton::indicator:checked { background: #545d58; border-color: #545d58; }

        QPushButton { background: #ffffff; border: 1px solid #c9cecb; border-radius: 6px; padding: 8px 14px; }
        QPushButton:hover { background: #f4f6f4; border-color: #aab3ae; }
        QPushButton:pressed { background: #e5e7e5; }

        QPushButton#primaryButton { color: #f1f2f1; background: #545d58; border-color: #545d58; font-weight: 600; }
        QPushButton#primaryButton:hover { background: #424a45; border-color: #424a45; }

        QPushButton#importButton { color: #f1f2f1; background: #545d58; border-color: #545d58; font-weight: 600; padding: 9px 16px; }
        QPushButton#importButton:hover { background: #424a45; border-color: #424a45; }

        QPushButton#addContentButton { color: #225b48; background: #e2eee8; border: 1px solid #a9c7b7; border-radius: 6px; padding: 10px 16px; font-weight: 600; }
        QPushButton#addContentButton:hover { background: #d4e7dc; border-color: #7da990; }
        QPushButton#addContentButton:pressed { background: #c4dece; }

        QPushButton#addAnswerButton { color: #225b48; background: #eef6f1; border: 1px dashed #a9c7b7; border-radius: 6px; padding: 6px 12px; font-weight: 600; }
        QPushButton#addAnswerButton:hover { background: #e2eee8; border-style: solid; }

        QPushButton#dangerButton { color: #8a3a2f; background: #ffffff; border: 1px solid #d9b7b1; border-radius: 6px; padding: 6px 12px; }
        QPushButton#dangerButton:hover { background: #fbeeeb; border-color: #c98f83; }

        QPushButton#launchButton { color: #f1f2f1; background: #545d58; border: 0; border-radius: 38px; font-weight: 700; font-size: 24px; }
        QPushButton#launchButton:hover { background: #424a45; }
        QPushButton#launchButton:pressed { background: #343b37; }

        QPushButton:disabled { color: #9da49f; background: #e6e8e6; border-color: #d5d9d6; }

        QScrollArea { background: #f1f2f1; }
        QDialog { background: #f1f2f1; }
    )");
}
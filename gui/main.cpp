#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QObject>
#include <QEvent>
#include <QWidget>
#include <QStringList>

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

#include "main_window.h"

void EnableDarkTitleBar(HWND hwnd) {
    BOOL value = TRUE;

    DwmSetWindowAttribute(
        hwnd,
        20,
        &value,
        sizeof(value)
    );
}

class DarkWindowFilter : public QObject {
protected:
    bool eventFilter(QObject* object, QEvent* event) override {
        if (event->type() == QEvent::Show) {
            auto widget = qobject_cast<QWidget*>(object);

            if (widget && widget->isWindow() &&
                (widget->windowType() == Qt::Window ||
                 widget->windowType() == Qt::Dialog)) {

                EnableDarkTitleBar(
                    reinterpret_cast<HWND>(widget->winId())
                );
            }
        }

        return QObject::eventFilter(object, event);
    }
};

int RunGui(int argc, char* argv[]) {
    QApplication app(argc, argv);

    app.setStyle("Fusion");

    QPalette palette;

    palette.setColor(QPalette::Window, QColor("#181A1F"));
    palette.setColor(QPalette::WindowText, QColor("#E4E6EB"));
    palette.setColor(QPalette::Base, QColor("#202329"));
    palette.setColor(QPalette::AlternateBase, QColor("#252830"));
    palette.setColor(QPalette::Text, QColor("#E4E6EB"));
    palette.setColor(QPalette::Button, QColor("#292D35"));
    palette.setColor(QPalette::ButtonText, QColor("#E4E6EB"));
    palette.setColor(QPalette::Highlight, QColor("#345B91"));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::ToolTipBase, QColor("#292D35"));
    palette.setColor(QPalette::ToolTipText, QColor("#E4E6EB"));

    palette.setColor(
        QPalette::Disabled,
        QPalette::ButtonText,
        QColor("#666A73")
    );

    app.setPalette(palette);

    app.setStyleSheet(R"(
        QPushButton {
            background-color: #292D35;
            border: 1px solid #393D46;
            border-radius: 6px;
            padding: 8px 14px;
        }

        QPushButton:hover {
            background-color: #373C46;
        }

        QPushButton:pressed {
            background-color: #345B91;
        }

        QPushButton:disabled {
            background-color: #202329;
            color: #666A73;
        }

        QLineEdit {
            border: 1px solid #393D46;
            border-radius: 6px;
            padding: 8px;
        }

        QTreeWidget, QTableWidget {
            border: 1px solid #393D46;
            border-radius: 6px;
            outline: none;
        }

        QTreeWidget::item, QTableWidget::item {
            padding: 6px;
        }

        QHeaderView::section {
            background-color: #292D35;
            border: none;
            padding: 8px;
        }

        QSplitter::handle {
            background-color: #181A1F;
            width: 6px;
        }

        QMenu {
            background-color: #202329;
            border: 1px solid #393D46;
            padding: 4px;
        }

        QMenu::item {
            padding: 8px 24px;
        }

        QMenu::item:selected {
            background-color: #345B91;
        }

        QToolTip {
            background-color: #292D35;
            color: #E4E6EB;
            border: 1px solid #393D46;
            padding: 4px;
        }

        QDialog {
            background-color: #181A1F;
        }

        QInputDialog {
            min-width: 360px;
        }
    )");

    DarkWindowFilter filter;
    app.installEventFilter(&filter);

    MainWindow window(app.arguments().contains("--demo"));
    window.show();

    return app.exec();
}
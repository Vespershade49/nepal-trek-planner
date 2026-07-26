#include <QApplication>
#include "logindialog.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Global dark stylesheet matching your app's palette
    a.setStyleSheet(
        "QMainWindow, QDialog { background-color: #1e2624; color: #e1e6e4; }"
        "QWidget { font-family: 'Segoe UI', sans-serif; font-size: 13px; color: #e1e6e4; }"
        "QGroupBox { font-weight: bold; border: 1px solid #384e46; border-radius: 6px; margin-top: 10px; padding-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; color: #4fb8a2; }"
        "QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QDateEdit { background-color: #2a3833; border: 1px solid #384e46; border-radius: 4px; padding: 6px; color: #ffffff; selection-background-color: #2f7d6c; }"
        "QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border: 1px solid #4fb8a2; }"
        "QPushButton { background-color: #2f7d6c; color: white; border: none; border-radius: 4px; padding: 8px 16px; font-weight: bold; }"
        "QPushButton:hover { background-color: #389480; }"
        "QPushButton:pressed { background-color: #235e51; }"
        "QPushButton:disabled { background-color: #33423d; color: #667570; }"
        "QTableWidget, QListWidget, QTextEdit { background-color: #18201e; border: 1px solid #2a3833; gridline-color: #2a3833; color: #e1e6e4; }"
        "QHeaderView::section { background-color: #23342f; color: #cfe8e0; border: none; font-weight: bold; }"
        "QTabWidget::pane { border: 1px solid #2a3833; top: -1px; background-color: #1e2624; }"
        "QTabBar::tab { background-color: #18201e; color: #888891; padding: 10px 20px; border-top-left-radius: 4px; border-top-right-radius: 4px; margin-right: 2px; }"
        "QTabBar::tab:selected { background-color: #23342f; color: #4fb8a2; font-weight: bold; border-bottom: 2px solid #4fb8a2; }"
        "QScrollBar:vertical { background: #18201e; width: 10px; border-radius: 5px; }"
        "QScrollBar::handle:vertical { background: #2f7d6c; min-height: 20px; border-radius: 5px; }"
        );

    while (true) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) {
            break; // Exit app if user closes login dialog or cancels
        }

        bool loggedOut = false;

        // Create MainWindow with credentials from LoginDialog
        MainWindow w(login.loggedInUserId(), login.loggedInUserName(), login.loggedInUserEmail());

        // Connect logout signal to loop flag
        QObject::connect(&w, &MainWindow::logoutRequested, [&loggedOut]() {
            loggedOut = true;
        });

        w.show();
        a.exec(); // Main event loop

        // If the window was closed without clicking Log Out (e.g., clicking 'X'), exit app
        if (!loggedOut) {
            break;
        }
    }

    return 0;
}
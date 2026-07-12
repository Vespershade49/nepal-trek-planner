#include "mainwindow.h"
#include "logindialog.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    qDebug() << "Available SQL drivers:" << QSqlDatabase::drivers();
    LoginDialog login;
    if (login.exec() != QDialog::Accepted) {
        // User closed the login window without logging in - just exit.
        return 0;
    }

    MainWindow w(login.loggedInUserId, login.loggedInUserName);
    w.show();
    return a.exec();
}
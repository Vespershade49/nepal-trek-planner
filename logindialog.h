#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include "mysqlmanager.h"

// Shown once when the app starts, before the main window opens.
// Matches the proposal's own flowchart: Start -> SignUp/Login -> Main Menu.
class LoginDialog : public QDialog
{
public:
    int loggedInUserId = 0;
    QString loggedInUserName = "Guest";

    LoginDialog(QWidget *parent = nullptr) : QDialog(parent)
    {
        setWindowTitle("Nepal Tourism & Trek Planner - Login");
        setFixedWidth(360);

        QVBoxLayout *layout = new QVBoxLayout(this);

        QLabel *title = new QLabel("Welcome - log in or create an account");
        title->setStyleSheet("font-weight: bold; font-size: 14px;");
        layout->addWidget(title);

        QFormLayout *form = new QFormLayout;
        nameEdit = new QLineEdit;
        nameEdit->setPlaceholderText("Only needed for sign up");
        emailEdit = new QLineEdit;
        emailEdit->setPlaceholderText("your.email@example.com");
        passwordEdit = new QLineEdit;
        passwordEdit->setEchoMode(QLineEdit::Password);

        form->addRow("Name:", nameEdit);
        form->addRow("Email:", emailEdit);
        form->addRow("Password:", passwordEdit);
        layout->addLayout(form);

        statusLabel = new QLabel("");
        statusLabel->setStyleSheet("color: red;");
        statusLabel->setWordWrap(true);
        layout->addWidget(statusLabel);

        QPushButton *loginBtn = new QPushButton("Log In");
        QPushButton *signupBtn = new QPushButton("Sign Up");
        QPushButton *guestBtn = new QPushButton("Continue as Guest (no MySQL needed)");

        layout->addWidget(loginBtn);
        layout->addWidget(signupBtn);
        layout->addWidget(guestBtn);

        connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::handleLogin);
        connect(signupBtn, &QPushButton::clicked, this, &LoginDialog::handleSignup);
        connect(guestBtn, &QPushButton::clicked, this, &LoginDialog::handleGuest);
    }

private:
    QLineEdit *nameEdit;
    QLineEdit *emailEdit;
    QLineEdit *passwordEdit;
    QLabel *statusLabel;
    MySqlManager mysqlManager;

    void handleLogin()
    {
        if (emailEdit->text().isEmpty() || passwordEdit->text().isEmpty()) {
            statusLabel->setText("Enter your email and password.");
            return;
        }

        UserRow user = mysqlManager.authenticateUser(emailEdit->text(), passwordEdit->text());

        if (user.userId == -1) {
            statusLabel->setText("Login failed. Check your email/password, or make sure MySQL is running.");
            return;
        }

        loggedInUserId = user.userId;
        loggedInUserName = QString::fromStdString(user.name);
        accept(); // closes the dialog, MainWindow opens next
    }

    void handleSignup()
    {
        if (nameEdit->text().isEmpty() || emailEdit->text().isEmpty() || passwordEdit->text().isEmpty()) {
            statusLabel->setText("Fill in name, email, and password to sign up.");
            return;
        }

        QString errorMessage;
        int newUserId = mysqlManager.registerUser(nameEdit->text(), emailEdit->text(), passwordEdit->text(), errorMessage);

        if (newUserId == -1) {
            statusLabel->setText("Sign up failed: " + errorMessage);
            return;
        }

        loggedInUserId = newUserId;
        loggedInUserName = nameEdit->text();
        QMessageBox::information(this, "Account Created", "Welcome, " + loggedInUserName + "!");
        accept();
    }

    void handleGuest()
    {
        // Lets the app open even if MySQL isn't running or the user
        // just wants to skip login - matches the app's "nothing breaks
        // without a database" design from earlier.
        loggedInUserId = 0;
        loggedInUserName = "Guest";
        accept();
    }
};

#endif // LOGINDIALOG_H

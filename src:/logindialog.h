#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include "mysqlmanager.h"

// ── Forgot Password Dialog (Two-Step Flow) ────────────────────────
class ForgotPasswordDialog : public QDialog
{
public:
    ForgotPasswordDialog(QWidget *parent = nullptr) : QDialog(parent)
    {
        setWindowTitle("Forgot Password");
        setFixedWidth(380);
        QVBoxLayout *layout = new QVBoxLayout(this);

        statusLabel = new QLabel("Enter your account email to receive a recovery code:");
        statusLabel->setWordWrap(true);
        statusLabel->setStyleSheet("color: #e07a5f;");
        layout->addWidget(statusLabel);

        QFormLayout *form = new QFormLayout;
        emailEdit = new QLineEdit;
        emailEdit->setPlaceholderText("Email address");

        codeEdit = new QLineEdit;
        codeEdit->setPlaceholderText("Enter 6-digit code");

        newPasswordEdit = new QLineEdit;
        newPasswordEdit->setPlaceholderText("New password");
        newPasswordEdit->setEchoMode(QLineEdit::Password);

        confirmPasswordEdit = new QLineEdit;
        confirmPasswordEdit->setPlaceholderText("Confirm new password");
        confirmPasswordEdit->setEchoMode(QLineEdit::Password);

        form->addRow("Email:", emailEdit);
        form->addRow("Code:", codeEdit);
        form->addRow("New Pass:", newPasswordEdit);
        form->addRow("Confirm:", confirmPasswordEdit);
        layout->addLayout(form);

        submitBtn = new QPushButton("Send Code");
        layout->addWidget(submitBtn);

        // Initially hide code and password fields until code is sent
        codeEdit->setVisible(false);
        newPasswordEdit->setVisible(false);
        confirmPasswordEdit->setVisible(false);
        form->labelForField(codeEdit)->setVisible(false);
        form->labelForField(newPasswordEdit)->setVisible(false);
        form->labelForField(confirmPasswordEdit)->setVisible(false);

        connect(submitBtn, &QPushButton::clicked, this, [this, form]() {
            if (!codeSentState) {
                // --- STEP 1: Request Code ---
                QString email = emailEdit->text().trimmed();
                if (email.isEmpty()) {
                    statusLabel->setText("Please enter your email.");
                    return;
                }

                MySqlManager mysqlManager;
                QString errorMessage;
                bool success = mysqlManager.requestPasswordResetCode(email, errorMessage);

                if (!success) {
                    statusLabel->setText(errorMessage.isEmpty() ? "Failed to send code." : errorMessage);
                    return;
                }

                // Code sent successfully, reveal next steps
                codeSentState = true;
                emailEdit->setEnabled(false);

                codeEdit->setVisible(true);
                newPasswordEdit->setVisible(true);
                confirmPasswordEdit->setVisible(true);
                form->labelForField(codeEdit)->setVisible(true);
                form->labelForField(newPasswordEdit)->setVisible(true);
                form->labelForField(confirmPasswordEdit)->setVisible(true);

                submitBtn->setText("Reset Password");
                statusLabel->setStyleSheet("color: #4fb8a2;");
                statusLabel->setText("Recovery code sent! Check your email and enter it below.");
            }
            else {
                // --- STEP 2: Verify Code & Update Password ---
                QString email = emailEdit->text().trimmed();
                QString code = codeEdit->text().trimmed();
                QString newPass = newPasswordEdit->text();
                QString confirmPass = confirmPasswordEdit->text();

                if (code.isEmpty() || newPass.isEmpty()) {
                    statusLabel->setStyleSheet("color: #e07a5f;");
                    statusLabel->setText("Please enter the code and new password.");
                    return;
                }

                if (newPass != confirmPass) {
                    statusLabel->setStyleSheet("color: #e07a5f;");
                    statusLabel->setText("New passwords do not match.");
                    return;
                }

                MySqlManager mysqlManager;
                QString errorMessage;
                bool updated = mysqlManager.resetPasswordWithCode(email, code, newPass, errorMessage);

                if (updated) {
                    QMessageBox::information(this, "Success", "Password reset successfully! You can now log in.");
                    accept();
                } else {
                    statusLabel->setStyleSheet("color: #e07a5f;");
                    statusLabel->setText(errorMessage.isEmpty() ? "Invalid or expired code." : errorMessage);
                }
            }
        });
    }

private:
    bool codeSentState = false;
    QLineEdit *emailEdit;
    QLineEdit *codeEdit;
    QLineEdit *newPasswordEdit;
    QLineEdit *confirmPasswordEdit;
    QLabel *statusLabel;
    QPushButton *submitBtn;
};

// ── Set Security Question Dialog ──────────────────────────────────
class SetSecurityQuestionDialog : public QDialog
{
public:
    SetSecurityQuestionDialog(int userId, QWidget *parent = nullptr) : QDialog(parent), m_userId(userId)
    {
        setWindowTitle("Set Security Question");
        setFixedWidth(350);
        QVBoxLayout *layout = new QVBoxLayout(this);

        QLabel *label = new QLabel("Set a security question for account recovery:");
        label->setWordWrap(true);
        layout->addWidget(label);

        QLineEdit *questionEdit = new QLineEdit;
        questionEdit->setPlaceholderText("e.g. What is your pet's name?");
        QLineEdit *answerEdit = new QLineEdit;
        answerEdit->setPlaceholderText("Answer");

        layout->addWidget(questionEdit);
        layout->addWidget(answerEdit);

        QPushButton *saveBtn = new QPushButton("Save Question");
        layout->addWidget(saveBtn);

        connect(saveBtn, &QPushButton::clicked, this, [this, questionEdit, answerEdit]() {
            if (questionEdit->text().trimmed().isEmpty() || answerEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, "Missing Info", "Enter both a question and an answer, or close this dialog to skip.");
                return;
            }

            MySqlManager mysqlManager;
            bool ok = mysqlManager.setSecurityQuestion(m_userId, questionEdit->text().trimmed(), answerEdit->text().trimmed());

            if (!ok) {
                QMessageBox::warning(this, "Save Failed", "Could not save your security question. You can set this up later.");
                return;
            }

            QMessageBox::information(this, "Saved", "Security question saved successfully.");
            accept();
        });
    }
private:
    int m_userId;
};

// ── Main Login Dialog Class (Q_OBJECT removed) ─────────────────────
class LoginDialog : public QDialog
{
public:
    LoginDialog(QWidget *parent = nullptr) : QDialog(parent)
    {
        setWindowTitle("Nepal Tourism & Trek Planner - Login");
        setFixedWidth(380);

        QVBoxLayout *layout = new QVBoxLayout(this);

        QLabel *title = new QLabel("Welcome - log in or create an account");
        title->setStyleSheet("font-weight: bold; font-size: 14px;");
        layout->addWidget(title);

        QFormLayout *form = new QFormLayout;
        nameEdit = new QLineEdit;
        nameEdit->setPlaceholderText("Only needed for sign up");
        identifierEdit = new QLineEdit;
        identifierEdit->setPlaceholderText("Email or username");
        passwordEdit = new QLineEdit;
        passwordEdit->setEchoMode(QLineEdit::Password);

        form->addRow("Name (sign up only):", nameEdit);
        form->addRow("Email / Username:", identifierEdit);
        form->addRow("Password:", passwordEdit);
        layout->addLayout(form);

        statusLabel = new QLabel("");
        statusLabel->setStyleSheet("color: #e07a5f;");
        statusLabel->setWordWrap(true);
        layout->addWidget(statusLabel);

        QPushButton *loginBtn = new QPushButton("Log In");
        QPushButton *signupBtn = new QPushButton("Sign Up");
        QPushButton *forgotBtn = new QPushButton("Forgot Password?");
        forgotBtn->setStyleSheet("background-color: transparent; color: #4fb8a2; text-decoration: underline;");

        layout->addWidget(loginBtn);
        layout->addWidget(signupBtn);
        layout->addWidget(forgotBtn);

        connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::handleLogin);
        connect(signupBtn, &QPushButton::clicked, this, &LoginDialog::handleSignup);
        connect(forgotBtn, &QPushButton::clicked, this, [this]() {
            ForgotPasswordDialog dlg(this);
            dlg.exec();
        });
    }

    // --- Public Getter Methods for main.cpp ---
    int loggedInUserId() const { return userId; }
    QString loggedInUserName() const { return userName; }
    QString loggedInUserEmail() const { return userEmail; }

private:
    // --- Encapsulated User Credentials ---
    int userId = 0;
    QString userName = "";
    QString userEmail = "";

    // --- UI Controls & Logic ---
    QLineEdit *nameEdit;
    QLineEdit *identifierEdit;   // Email or username for login
    QLineEdit *passwordEdit;
    QLabel *statusLabel;
    MySqlManager mysqlManager;

    void handleLogin()
    {
        if (identifierEdit->text().isEmpty() || passwordEdit->text().isEmpty()) {
            statusLabel->setText("Enter your email/username and password.");
            return;
        }

        UserRow user = mysqlManager.authenticateUser(identifierEdit->text(), passwordEdit->text());

        if (user.userId == -1) {
            statusLabel->setText("Login failed. Check your details, or use Forgot Password.");
            return;
        }

        userId = user.userId;
        userName = QString::fromStdString(user.name);
        userEmail = identifierEdit->text().contains("@") ? identifierEdit->text() : "";
        accept();
    }

    void handleSignup()
    {
        if (nameEdit->text().isEmpty() || identifierEdit->text().isEmpty() || passwordEdit->text().isEmpty()) {
            statusLabel->setText("Fill in name, email, and password to sign up.");
            return;
        }
        if (!identifierEdit->text().contains("@")) {
            statusLabel->setText("Enter a real email address to sign up (needed for password recovery).");
            return;
        }

        QString errorMessage;
        int newUserId = mysqlManager.registerUser(
            nameEdit->text(), identifierEdit->text(), passwordEdit->text(), errorMessage);

        if (newUserId == -1) {
            statusLabel->setText("Sign up failed: " + errorMessage);
            return;
        }

        userId = newUserId;
        userName = nameEdit->text();
        userEmail = identifierEdit->text();

        mysqlManager.sendEmailNotification(userEmail, "verify");

        SetSecurityQuestionDialog securityDialog(newUserId, this);
        securityDialog.exec();

        accept();
    }
};

#endif // LOGINDIALOG_H
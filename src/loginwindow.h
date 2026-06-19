#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QProgressBar>
#include "database.h"

class LoginWindow : public QWidget {
    Q_OBJECT
public:
    explicit LoginWindow(QWidget* parent = nullptr);
signals:
    void loginSuccess(const User& user);
private slots:
    void onLogin();
    void onRegister();
    void showLogin();
    void showRegister();
    void updateStrength(const QString& pass);
private:
    QWidget* buildLoginPage();
    QWidget* buildRegisterPage();
    static bool isValidEmail(const QString& email);

    QStackedWidget* m_stack;
    QLineEdit *m_loginEmail, *m_loginPass;
    QLabel    *m_loginError;
    QLineEdit *m_regName, *m_regEmail, *m_regPass, *m_regPass2;
    QLabel    *m_regError, *m_strengthLabel;
    QProgressBar *m_strengthBar;
};

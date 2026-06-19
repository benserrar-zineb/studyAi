#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include "database.h"

class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    explicit ProfileDialog(const User& user, bool darkTheme = true, QWidget* parent = nullptr);
signals:
    void accountDeleted();
    void profileUpdated(const QString& newUsername, const QString& newEmail);
    void apiKeyUpdated(const QString& newKey);
private:
    void onSave();
    void onDeleteAccount();
    void onSaveApiKey();
    static bool isValidEmail(const QString& email);
    User m_user;
    QLineEdit *m_name, *m_email, *m_pass, *m_pass2, *m_apiKeyEdit;
    QLabel    *m_error;
};

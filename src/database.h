#pragma once
#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVector>

struct HistoryEntry {
    int     id;
    int     userId;
    QString feature;
    QString convName;
    QString inputText;
    QString resultText;
    QString createdAt;
    bool    favorite;
};

struct User {
    int     id;
    QString username;
    QString email;
    QString theme;      // "dark" | "light"
    QString language;   // "fr" | "en" | "ar"
};

class Database : public QObject {
    Q_OBJECT
public:
    static Database& instance();
    bool init();

    // Auth
    bool registerUser(const QString& username, const QString& email, const QString& password);
    bool loginUser(const QString& email, const QString& password, User& out);
    bool emailExists(const QString& email);
    bool updateProfile(int userId, const QString& username, const QString& newEmail,
                       const QString& newPassword);
    bool updateSettings(int userId, const QString& theme, const QString& language);

    // History
    bool saveHistory(int userId, const QString& feature, const QString& convName,
                     const QString& input, const QString& result);
    QVector<HistoryEntry> getHistory(int userId, const QString& search = "");
    bool toggleFavorite(int historyId, bool fav);
    bool deleteHistory(int historyId);
    bool clearHistory(int userId);
    bool deleteUser(int userId); // GDPR - delete everything

private:
    explicit Database(QObject* parent = nullptr);
    QSqlDatabase m_db;
    static QString hash(const QString& s);
};

#include "database.h"
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

Database& Database::instance() { static Database db; return db; }
Database::Database(QObject* p) : QObject(p) {}

QString Database::hash(const QString& s) {
    return QString(QCryptographicHash::hash(s.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool Database::init() {
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path + "/studyai.db");
    if (!m_db.open()) return false;

    QSqlQuery q;
    q.exec(R"(CREATE TABLE IF NOT EXISTS users(
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        username TEXT NOT NULL,
        email TEXT NOT NULL UNIQUE,
        password TEXT NOT NULL,
        theme TEXT DEFAULT 'dark',
        language TEXT DEFAULT 'fr',
        created_at TEXT DEFAULT CURRENT_TIMESTAMP))");

    q.exec(R"(CREATE TABLE IF NOT EXISTS history(
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        user_id INTEGER NOT NULL,
        feature TEXT NOT NULL,
        conv_name TEXT DEFAULT '',
        input_text TEXT,
        result TEXT,
        favorite INTEGER DEFAULT 0,
        created_at TEXT DEFAULT CURRENT_TIMESTAMP,
        FOREIGN KEY(user_id) REFERENCES users(id)))");

    // Migration: add missing columns if DB already exists
    q.exec("ALTER TABLE history ADD COLUMN conv_name TEXT DEFAULT ''");
    q.exec("ALTER TABLE history ADD COLUMN favorite INTEGER DEFAULT 0");
    q.exec("ALTER TABLE users ADD COLUMN theme TEXT DEFAULT 'dark'");
    q.exec("ALTER TABLE users ADD COLUMN language TEXT DEFAULT 'fr'");
    return true;
}

bool Database::registerUser(const QString& username, const QString& email, const QString& password) {
    if (emailExists(email)) return false;
    QSqlQuery q;
    q.prepare("INSERT INTO users(username,email,password) VALUES(?,?,?)");
    q.addBindValue(username); q.addBindValue(email.toLower()); q.addBindValue(hash(password));
    return q.exec();
}

bool Database::loginUser(const QString& email, const QString& password, User& out) {
    QSqlQuery q;
    q.prepare("SELECT id,username,email,theme,language FROM users WHERE email=? AND password=?");
    q.addBindValue(email.toLower()); q.addBindValue(hash(password));
    if (!q.exec() || !q.next()) return false;
    out.id       = q.value(0).toInt();
    out.username = q.value(1).toString();
    out.email    = q.value(2).toString();
    out.theme    = q.value(3).toString();
    out.language = q.value(4).toString();
    return true;
}

bool Database::emailExists(const QString& email) {
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM users WHERE email=?");
    q.addBindValue(email.toLower()); q.exec(); q.next();
    return q.value(0).toInt() > 0;
}

bool Database::updateProfile(int userId, const QString& username,
                              const QString& email, const QString& password)
{
    QSqlQuery q;
    if (password.isEmpty()) {
        q.prepare("UPDATE users SET username=?,email=? WHERE id=?");
        q.addBindValue(username); q.addBindValue(email.toLower()); q.addBindValue(userId);
    } else {
        q.prepare("UPDATE users SET username=?,email=?,password=? WHERE id=?");
        q.addBindValue(username); q.addBindValue(email.toLower());
        q.addBindValue(hash(password)); q.addBindValue(userId);
    }
    return q.exec();
}

bool Database::updateSettings(int userId, const QString& theme, const QString& language) {
    QSqlQuery q;
    q.prepare("UPDATE users SET theme=?,language=? WHERE id=?");
    q.addBindValue(theme); q.addBindValue(language); q.addBindValue(userId);
    return q.exec();
}

bool Database::saveHistory(int userId, const QString& feature, const QString& convName,
                            const QString& input, const QString& result)
{
    QSqlQuery q;
    q.prepare("INSERT INTO history(user_id,feature,conv_name,input_text,result) VALUES(?,?,?,?,?)");
    q.addBindValue(userId); q.addBindValue(feature); q.addBindValue(convName);
    q.addBindValue(input.left(500)); q.addBindValue(result);
    return q.exec();
}

QVector<HistoryEntry> Database::getHistory(int userId, const QString& search) {
    QVector<HistoryEntry> list;
    QSqlQuery q;
    if (search.isEmpty()) {
        q.prepare("SELECT id,user_id,feature,conv_name,input_text,result,created_at,favorite "
                  "FROM history WHERE user_id=? ORDER BY id DESC");
        q.addBindValue(userId);
    } else {
        q.prepare("SELECT id,user_id,feature,conv_name,input_text,result,created_at,favorite "
                  "FROM history WHERE user_id=? AND (conv_name LIKE ? OR feature LIKE ? OR input_text LIKE ?) "
                  "ORDER BY id DESC");
        q.addBindValue(userId);
        QString s = "%" + search + "%";
        q.addBindValue(s); q.addBindValue(s); q.addBindValue(s);
    }
    q.exec();
    while (q.next()) {
        HistoryEntry e;
        e.id         = q.value(0).toInt();
        e.userId     = q.value(1).toInt();
        e.feature    = q.value(2).toString();
        e.convName   = q.value(3).toString();
        e.inputText  = q.value(4).toString();
        e.resultText = q.value(5).toString();
        e.createdAt  = q.value(6).toString().left(16);
        e.favorite   = q.value(7).toBool();
        list.append(e);
    }
    return list;
}

bool Database::toggleFavorite(int historyId, bool fav) {
    QSqlQuery q;
    q.prepare("UPDATE history SET favorite=? WHERE id=?");
    q.addBindValue(fav?1:0); q.addBindValue(historyId);
    return q.exec();
}

bool Database::deleteHistory(int historyId) {
    QSqlQuery q; q.prepare("DELETE FROM history WHERE id=?"); q.addBindValue(historyId);
    return q.exec();
}

bool Database::clearHistory(int userId) {
    QSqlQuery q; q.prepare("DELETE FROM history WHERE user_id=?"); q.addBindValue(userId);
    return q.exec();
}

bool Database::deleteUser(int userId) {
    QSqlQuery q;

    q.prepare("DELETE FROM history WHERE user_id=?");
    q.addBindValue(userId); q.exec();

    q.prepare("DELETE FROM users WHERE id=?");
    q.addBindValue(userId);
    return q.exec();
}

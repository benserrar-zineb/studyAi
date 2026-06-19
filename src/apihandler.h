#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QString>
#include <QByteArray>
#include <QVector>

enum class FeatureType { Resume, QCM, ExamChrono, Flashcards, PointsCles, Glossaire, ConceptTree };
struct ChatMessage {
    QString role;
    QString content;
};

class ApiHandler : public QObject {
    Q_OBJECT
public:
    explicit ApiHandler(QObject* parent = nullptr);
    void setApiKey(const QString& key);
    void setLanguage(const QString& lang);
    QString apiKey() const { return m_apiKey; }
    QString language() const { return m_language; }
    void sendRequest(const QByteArray& data, const QString& fileName,
                     FeatureType feature, int questionCount=10, int examMinutes=30,
                     const QString& difficulty="moyen");

    static QString extractText(const QByteArray& data);
    void sendChatMessage(const QString& documentText, const QVector<ChatMessage>& history,
                         const QString& newMessage);
signals:
    void responseReady(FeatureType feature, const QString& json);
    void errorOccurred(const QString& msg);
    void progressChanged(int pct);
    void chatReplyReady(const QString& reply);
    void chatErrorOccurred(const QString& msg);
private:
    void onReplyFinished(QNetworkReply* reply, FeatureType feature);
    void onChatReplyFinished(QNetworkReply* reply);
    QString buildPrompt(FeatureType feature, int questionCount, int examMinutes) const;
    QNetworkAccessManager* m_nam;
    QString m_apiKey;
    QString m_language = "fr";
    QString m_difficulty = "moyen";
};

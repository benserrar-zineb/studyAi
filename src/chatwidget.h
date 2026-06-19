#pragma once
#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVector>
#include "apihandler.h"

class ChatWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChatWidget(ApiHandler* api, const QString& documentText,
                        const QString& documentLabel, bool darkTheme, QWidget* parent = nullptr);

private slots:
    void onSend();
    void onReplyReady(const QString& reply);
    void onReplyError(const QString& msg);

private:
    void appendMessage(const QString& who, const QString& text, bool isUser);
    void applyStyles();
    void setWaiting(bool waiting);

    ApiHandler*           m_api;
    QString               m_documentText;
    QVector<ChatMessage>  m_history;
    bool                  m_waiting = false;
    bool                  m_dark;

    QTextEdit*    m_log;
    QLineEdit*    m_input;
    QPushButton*  m_sendBtn;
    QLabel*       m_typingLabel;
};

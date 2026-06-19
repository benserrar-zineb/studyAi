#include "chatwidget.h"
#include "styles.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

ChatWidget::ChatWidget(ApiHandler* api, const QString& documentText,
                       const QString& documentLabel, bool darkTheme, QWidget* parent)
    : QWidget(parent), m_api(api), m_documentText(documentText), m_dark(darkTheme)
{
    applyStyles();

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 16, 24, 16); root->setSpacing(10);

    QLabel* info = new QLabel("💬  Posez des questions de suivi sur : " + documentLabel);
    info->setObjectName("info"); info->setWordWrap(true);
    root->addWidget(info);

    m_log = new QTextEdit;
    m_log->setReadOnly(true);
    m_log->setMinimumHeight(320);
    root->addWidget(m_log, 1);

    m_typingLabel = new QLabel;
    m_typingLabel->setObjectName("info");
    m_typingLabel->setVisible(false);
    root->addWidget(m_typingLabel);

    QHBoxLayout* row = new QHBoxLayout;
    m_input = new QLineEdit;
    m_input->setPlaceholderText("Posez votre question sur le document...");
    m_input->setFixedHeight(44);
    m_sendBtn = new QPushButton("Envoyer ➤");
    m_sendBtn->setObjectName("primary");
    m_sendBtn->setFixedSize(130, 44);
    connect(m_input,   &QLineEdit::returnPressed, this, &ChatWidget::onSend);
    connect(m_sendBtn, &QPushButton::clicked,      this, &ChatWidget::onSend);
    row->addWidget(m_input, 1); row->addWidget(m_sendBtn);
    root->addLayout(row);

    connect(m_api, &ApiHandler::chatReplyReady,    this, &ChatWidget::onReplyReady);
    connect(m_api, &ApiHandler::chatErrorOccurred, this, &ChatWidget::onReplyError);

    appendMessage("Assistant",
        "Bonjour ! Posez-moi des questions sur ce document, je répondrai uniquement à partir "
        "de son contenu.", false);
    m_input->setFocus();
}

void ChatWidget::onSend() {
    if (m_waiting) return;
    QString text = m_input->text().trimmed();
    if (text.isEmpty()) return;
    if (m_api->apiKey().isEmpty()) { onReplyError("Clé API manquante. Configurez-la dans ⚙ Paramètres."); return; }

    appendMessage("Vous", text, true);
    m_input->clear();
    setWaiting(true);

    m_api->sendChatMessage(m_documentText, m_history, text);
    m_history.append({"user", text});
}

void ChatWidget::onReplyReady(const QString& reply) {
    setWaiting(false);
    appendMessage("Assistant", reply, false);
    m_history.append({"assistant", reply});
    m_input->setFocus();
}

void ChatWidget::onReplyError(const QString& msg) {
    setWaiting(false);
    appendMessage("⚠ Erreur", msg, false);
}

void ChatWidget::setWaiting(bool waiting) {
    m_waiting = waiting;
    m_sendBtn->setEnabled(!waiting);
    m_input->setEnabled(!waiting);
    m_typingLabel->setVisible(waiting);
    if (waiting) m_typingLabel->setText("💭  L'assistant réfléchit...");
    else m_input->setFocus();
}

void ChatWidget::appendMessage(const QString& who, const QString& text, bool isUser) {
    QString escaped = text.toHtmlEscaped().replace("\n", "<br>");
    QString bubbleColor, border, textColor, whoColor;
    if (m_dark) {
        bubbleColor = isUser ? "#2d3bca" : "#1a1e2c";
        border      = isUser ? "#4f6ef7" : "#2a2e3d";
        textColor   = "#e8eaf0";
        whoColor    = "#6b7280";
    } else {
        bubbleColor = isUser ? "#e8eeff" : "#f5f6fa";
        border      = isUser ? "#4f6ef7" : "#ddd";
        textColor   = "#1a1a2e";
        whoColor    = "#888";
    }
    QString align = isUser ? "right" : "left";
    QString html = QString(
        "<div style='margin:10px 0;text-align:%1;'>"
        "<span style='font-size:11px;color:%2;'>%3</span><br>"
        "<span style='background-color:%4;border:1px solid %5;color:%6;"
        "border-radius:10px;padding:8px 12px;'>%7</span>"
        "</div>"
    ).arg(align, whoColor, who, bubbleColor, border, textColor, escaped);
    m_log->append(html);
}

void ChatWidget::applyStyles() {
    setStyleSheet(m_dark ? AppStyles::dark() : AppStyles::light());
}

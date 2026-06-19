#pragma once
#include <QWidget>
#include <QJsonObject>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QEvent>
#include <QSet>

class FlashcardWidget : public QWidget {
    Q_OBJECT
public:
    explicit FlashcardWidget(const QJsonObject& data, bool darkTheme = true, QWidget* parent = nullptr);
protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;
private slots:
    void onFlip();
    void onNext();
    void onPrev();
    void onKnown();
    void onFailed();
    void reviewFailedOnly();
    void reviewAll();
    void exportAnki();
private:
    void loadCard(int idx);
    void applyStyles();
    void updateStats();

    QJsonArray          m_allCards;
    QVector<int>        m_deck;
    QSet<int>           m_failed;
    QSet<int>           m_known;
    int                 m_current = 0;
    bool                m_flipped = false;
    bool                m_reviewMode = false;
    bool                m_dark = true;

    QLabel*        m_counterLabel;
    QLabel*        m_catLabel;
    QLabel*        m_modeLabel;
    QLabel*        m_cardLabel;
    QLabel*        m_hintLabel;
    QPushButton*   m_flipBtn;
    QPushButton*   m_prevBtn;
    QPushButton*   m_nextBtn;
    QPushButton*   m_knownBtn;
    QPushButton*   m_failedBtn;
    QPushButton*   m_reviewFailedBtn;
    QPushButton*   m_reviewAllBtn;
    QPushButton*   m_exportAnkiBtn;
    QLabel*        m_statsLabel;
};

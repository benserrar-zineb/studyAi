#pragma once
#include <QWidget>
#include <QJsonObject>
#include <QJsonArray>
#include <QLabel>
#include <QButtonGroup>
#include <QStackedWidget>
#include <QPushButton>

class QcmWidget : public QWidget {
    Q_OBJECT
public:
    explicit QcmWidget(const QJsonObject& data, bool darkTheme = true, QWidget* parent = nullptr);

private slots:
    void onNextQuestion();
    void onPrevQuestion();
    void onValidate();
    void showResults();

private:
    void buildUi();
    void loadQuestion(int idx);
    void applyStyles();

    bool            m_dark = true;
    QJsonArray      m_questions;
    int             m_current = 0;
    QVector<int>    m_answers;
    QLabel*         m_progressLabel;
    QLabel*         m_questionLabel;
    QButtonGroup*   m_optGroup;
    QVector<QPushButton*> m_optBtns;
    QLabel*         m_feedbackLabel;
    QPushButton*    m_prevBtn;
    QPushButton*    m_nextBtn;
    QPushButton*    m_validateBtn;

    int m_score = 0;
    bool m_submitted = false;
};

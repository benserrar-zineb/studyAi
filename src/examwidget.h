#pragma once
#include <QWidget>
#include <QJsonObject>
#include <QJsonArray>
#include <QLabel>
#include <QTimer>
#include <QStackedWidget>
#include <QPushButton>
#include <QButtonGroup>
#include <QTextEdit>

class ExamWidget : public QWidget {
    Q_OBJECT
public:
    explicit ExamWidget(const QJsonObject& data, bool darkTheme = true, QWidget* parent = nullptr);

private slots:
    void onTick();
    void onSubmit();
    void startExam();

private:
    void buildUi();
    void buildExamPage();
    void showResults();
    void applyStyles();

    bool             m_dark = true;
    QJsonObject      m_data;
    QJsonArray       m_allQuestions;
    QTimer*          m_timer;
    int              m_secondsLeft = 0;

    QStackedWidget*  m_stack;
    QLabel*          m_timerLabel;
    QLabel*          m_timeWarning;

    // per-question UI
    struct QuestionUI {
        QJsonObject     question;
        QButtonGroup*   group = nullptr;
        QTextEdit*      textEdit = nullptr;
    };
    QVector<QuestionUI> m_quis;
};

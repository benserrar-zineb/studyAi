#include "toast.h"
#include "qcmwidget.h"
#include <QStyle>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QJsonObject>
#include <QMessageBox>
#include <QProgressBar>

QcmWidget::QcmWidget(const QJsonObject& data, bool darkTheme, QWidget* parent)
    : QWidget(parent), m_dark(darkTheme)
{
    m_questions = data["questions"].toArray();
    m_answers.resize(m_questions.size(), -1);

    setMinimumSize(680, 520);
    resize(720, 560);
    applyStyles();
    buildUi();
    loadQuestion(0);
}

void QcmWidget::buildUi() {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 22, 28, 22);
    root->setSpacing(16);

    m_progressLabel = new QLabel(this);
    m_progressLabel->setObjectName("progressLabel");
    root->addWidget(m_progressLabel);

    QProgressBar* pb = new QProgressBar(this);
    pb->setObjectName("qcmProgress");
    pb->setRange(0, m_questions.size());
    pb->setObjectName("qcmPb");

    root->addWidget(pb);


    QFrame* qCard = new QFrame(this);
    qCard->setObjectName("qCard");
    QVBoxLayout* qcl = new QVBoxLayout(qCard);
    qcl->setSpacing(12);

    m_questionLabel = new QLabel(qCard);
    m_questionLabel->setObjectName("questionText");
    m_questionLabel->setWordWrap(true);
    qcl->addWidget(m_questionLabel);

    m_optGroup = new QButtonGroup(this);
    m_optGroup->setExclusive(true);
    for (int i = 0; i < 4; ++i) {
        QPushButton* btn = new QPushButton(qCard);
        btn->setCheckable(true);
        btn->setObjectName("optBtn");
        btn->setMinimumHeight(48);
        btn->setProperty("optIdx", i);
        m_optBtns.append(btn);
        m_optGroup->addButton(btn, i);
        qcl->addWidget(btn);

        connect(btn, &QPushButton::clicked, this, [this, i]() {
            if (!m_submitted) m_answers[m_current] = i;
        });
    }

    m_feedbackLabel = new QLabel(qCard);
    m_feedbackLabel->setObjectName("feedbackLabel");
    m_feedbackLabel->setWordWrap(true);
    m_feedbackLabel->setVisible(false);
    qcl->addWidget(m_feedbackLabel);

    root->addWidget(qCard);


    QHBoxLayout* nav = new QHBoxLayout;
    m_prevBtn = new QPushButton("← Précédent", this);
    m_prevBtn->setObjectName("navBtn");
    m_nextBtn = new QPushButton("Suivant →", this);
    m_nextBtn->setObjectName("navBtn");
    m_validateBtn = new QPushButton("✔  Valider le QCM", this);
    m_validateBtn->setObjectName("validateBtn");

    connect(m_prevBtn,     &QPushButton::clicked, this, &QcmWidget::onPrevQuestion);
    connect(m_nextBtn,     &QPushButton::clicked, this, &QcmWidget::onNextQuestion);
    connect(m_validateBtn, &QPushButton::clicked, this, &QcmWidget::onValidate);

    nav->addWidget(m_prevBtn);
    nav->addStretch();
    nav->addWidget(m_validateBtn);
    nav->addStretch();
    nav->addWidget(m_nextBtn);
    root->addLayout(nav);
}

void QcmWidget::loadQuestion(int idx) {
    if (idx < 0 || idx >= m_questions.size()) return;
    m_current = idx;

    QJsonObject q = m_questions[idx].toObject();
    int total = m_questions.size();

    m_progressLabel->setText(QString("Question %1 / %2").arg(idx + 1).arg(total));

    m_questionLabel->setText(QString("<b>%1.</b> %2")
                                 .arg(idx + 1)
                                 .arg(q["question"].toString()));

    QJsonArray opts = q["options"].toArray();
    for (int i = 0; i < m_optBtns.size(); ++i) {
        QPushButton* b = m_optBtns[i];
        b->setText(i < opts.size() ? opts[i].toString() : "");
        b->setChecked(m_answers[idx] == i);
        b->setEnabled(!m_submitted);


        b->setProperty("state", "normal");
        b->setStyleSheet(b->styleSheet());
    }


    if (m_submitted) {
        int correct = q["reponse_correcte"].toInt();
        int given   = m_answers[idx];

        for (int i = 0; i < m_optBtns.size(); ++i) {
            if (i == correct) {
                m_optBtns[i]->setProperty("state", "correct");
            } else if (i == given && given != correct) {
                m_optBtns[i]->setProperty("state", "wrong");
            }
            m_optBtns[i]->setStyleSheet(m_optBtns[i]->styleSheet());
        }

        m_feedbackLabel->setText("💡 " + q["explication"].toString());
        m_feedbackLabel->setVisible(true);
    } else {
        m_feedbackLabel->setVisible(false);
    }

    m_prevBtn->setEnabled(idx > 0);
    m_nextBtn->setEnabled(idx < total - 1);
}

void QcmWidget::onPrevQuestion() { loadQuestion(m_current - 1); }
void QcmWidget::onNextQuestion() { loadQuestion(m_current + 1); }

void QcmWidget::onValidate() {

    int unanswered = 0;
    for (int a : m_answers) if (a == -1) ++unanswered;

    if (unanswered > 0) {
        QMessageBox::StandardButton r = QMessageBox::question(
            this, "Questions sans réponse",
            QString("%1 question(s) sans réponse. Valider quand même ?").arg(unanswered),
            QMessageBox::Yes | QMessageBox::No);
        if (r == QMessageBox::No) return;
    }

    m_submitted = true;
    m_validateBtn->setEnabled(false);


    m_score = 0;
    for (int i = 0; i < m_questions.size(); ++i) {
        int correct = m_questions[i].toObject()["reponse_correcte"].toInt();
        if (m_answers[i] == correct) ++m_score;
    }

    loadQuestion(m_current);
    showResults();
}

void QcmWidget::showResults() {
    int total = m_questions.size();
    double pct = total > 0 ? (100.0 * m_score / total) : 0;
    QString grade = pct >= 85 ? "🏆 Excellent !" : pct >= 70 ? "👍 Bien !" : pct >= 50 ? "📚 À revoir" : "❌ Insuffisant";
    QString color = pct >= 70 ? "#3dba6a" : pct >= 50 ? "#e0a052" : "#e05252";
    m_feedbackLabel->setStyleSheet(QString("background:#1a2e1a;border:1px solid %1;border-radius:10px;color:%1;font-size:15px;font-weight:700;padding:14px;").arg(color));
    m_feedbackLabel->setText(QString("%1  Score : %2 / %3  (%4%)  — Parcourez les questions pour les explications.")
        .arg(grade).arg(m_score).arg(total).arg(int(pct)));
    m_feedbackLabel->setVisible(true);
    m_validateBtn->setEnabled(false);
}

void QcmWidget::applyStyles() {
    if (m_dark) {
        setStyleSheet(R"(
        QDialog { background: #0f1117; }
        QWidget { background: #0f1117; color: #e8eaf0;
                  font-family: 'Segoe UI', 'Helvetica Neue', Arial; }

        QLabel#progressLabel { color: #6b7280; font-size: 12px; }

        QProgressBar#qcmPb {
            background: #141720; border: none; border-radius: 4px; height: 5px;
        }
        QProgressBar#qcmPb::chunk { background: #4f6ef7; border-radius: 4px; }

        QFrame#qCard {
            background: #141720; border: 1px solid #2a2e3d;
            border-radius: 12px; padding: 8px;
        }

        QLabel#questionText { font-size: 15px; color: #e8eaf0; line-height: 1.5; }

        QPushButton#optBtn {
            background: #1a1e2c; border: 1px solid #2a2e3d;
            border-radius: 8px; color: #c0c4d4; font-size: 13px;
            text-align: left; padding: 0 16px;
        }
        QPushButton#optBtn:hover { border-color: #4f6ef7; color: #e8eaf0; }
        QPushButton#optBtn:checked { border-color: #4f6ef7; background: #1c2040; color: #ffffff; }
        QPushButton#optBtn[state="correct"] {
            background: #0f2a1a; border-color: #3dba6a; color: #3dba6a; font-weight: 600;
        }
        QPushButton#optBtn[state="wrong"] {
            background: #2a0f0f; border-color: #e05252; color: #e05252;
        }

        QLabel#feedbackLabel {
            background: #0f1e30; border: 1px solid #2a4060;
            border-radius: 8px; color: #80aacc; font-size: 12px; padding: 8px 12px;
        }

        QPushButton#navBtn {
            background: #1a1e2c; border: 1px solid #2a2e3d;
            color: #a0a8c0; border-radius: 8px; padding: 8px 20px; font-size: 13px;
        }
        QPushButton#navBtn:hover { border-color: #4f6ef7; color: #ffffff; }
        QPushButton#navBtn:disabled { color: #3a3e50; border-color: #1e2230; }

        QPushButton#validateBtn {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #1a8a40,stop:1 #22aa55);
            border: none; border-radius: 8px;
            color: #ffffff; font-size: 13px; font-weight: 600; padding: 8px 24px;
        }
        QPushButton#validateBtn:hover { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #22aa50,stop:1 #2acc66); }
        QPushButton#validateBtn:disabled { background: #1e2a20; color: #3a4a40; }
        )");
    } else {
        setStyleSheet(R"(
        QDialog { background: #f5f6fa; }
        QWidget { background: #f5f6fa; color: #1a1a2e;
                  font-family: 'Segoe UI', 'Helvetica Neue', Arial; }

        QLabel#progressLabel { color: #888; font-size: 12px; }

        QProgressBar#qcmPb {
            background: #e6e8ef; border: none; border-radius: 4px; height: 5px;
        }
        QProgressBar#qcmPb::chunk { background: #4f6ef7; border-radius: 4px; }

        QFrame#qCard {
            background: #ffffff; border: 1px solid #ddd;
            border-radius: 12px; padding: 8px;
        }

        QLabel#questionText { font-size: 15px; color: #1a1a2e; line-height: 1.5; }

        QPushButton#optBtn {
            background: #f5f6fa; border: 1px solid #ddd;
            border-radius: 8px; color: #444; font-size: 13px;
            text-align: left; padding: 0 16px;
        }
        QPushButton#optBtn:hover { border-color: #4f6ef7; color: #1a1a2e; }
        QPushButton#optBtn:checked { border-color: #4f6ef7; background: #e8eeff; color: #1a1a2e; }
        QPushButton#optBtn[state="correct"] {
            background: #e6f7ec; border-color: #1d9e75; color: #1d9e75; font-weight: 600;
        }
        QPushButton#optBtn[state="wrong"] {
            background: #fdeaea; border-color: #e05252; color: #c23b3b;
        }

        QLabel#feedbackLabel {
            background: #eaf2fb; border: 1px solid #b8d2ec;
            border-radius: 8px; color: #2a6090; font-size: 12px; padding: 8px 12px;
        }

        QPushButton#navBtn {
            background: #ffffff; border: 1px solid #ddd;
            color: #555; border-radius: 8px; padding: 8px 20px; font-size: 13px;
        }
        QPushButton#navBtn:hover { border-color: #4f6ef7; color: #1a1a2e; }
        QPushButton#navBtn:disabled { color: #bbb; border-color: #eee; }

        QPushButton#validateBtn {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #1a8a40,stop:1 #22aa55);
            border: none; border-radius: 8px;
            color: #ffffff; font-size: 13px; font-weight: 600; padding: 8px 24px;
        }
        QPushButton#validateBtn:hover { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #22aa50,stop:1 #2acc66); }
        QPushButton#validateBtn:disabled { background: #cdeed8; color: #8fc7a4; }
        )");
    }
}

#include "examwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QScrollArea>
#include <QRadioButton>
#include <QMessageBox>
#include <QJsonObject>
#include <QApplication>

ExamWidget::ExamWidget(const QJsonObject& data, bool darkTheme, QWidget* parent)
    : QWidget(parent)
    , m_dark(darkTheme)
    , m_data(data)
    , m_timer(new QTimer(this))
{
    m_secondsLeft = data["duree_minutes"].toInt(30) * 60;


    for (const auto& sv : data["sections"].toArray())
        for (const auto& qv : sv.toObject()["questions"].toArray())
            m_allQuestions.append(qv);

    setMinimumSize(760, 580);
    resize(820, 640);
    applyStyles();
    buildUi();

    connect(m_timer, &QTimer::timeout, this, &ExamWidget::onTick);
}

void ExamWidget::buildUi() {
    m_stack = new QStackedWidget(this);

    QWidget* startPage = new QWidget;
    QVBoxLayout* sl = new QVBoxLayout(startPage);
    sl->setAlignment(Qt::AlignCenter); sl->setSpacing(18);

    QLabel* icon = new QLabel("⏱", startPage);
    icon->setAlignment(Qt::AlignCenter);
    icon->setStyleSheet("font-size: 60px;");

    QLabel* tit = new QLabel(m_data["titre"].toString(), startPage);
    tit->setObjectName("dlgTitle"); tit->setAlignment(Qt::AlignCenter); tit->setWordWrap(true);

    QLabel* info = new QLabel(QString("Durée : %1 min  ·  %2 questions")
                                  .arg(m_data["duree_minutes"].toInt())
                                  .arg(m_allQuestions.size()), startPage);
    info->setObjectName("infoLabel"); info->setAlignment(Qt::AlignCenter);

    QLabel* instr = new QLabel(m_data["instructions"].toString(), startPage);
    instr->setWordWrap(true); instr->setObjectName("instrLabel");
    instr->setAlignment(Qt::AlignCenter);

    QPushButton* startBtn = new QPushButton("🚀  Commencer l'examen", startPage);
    startBtn->setObjectName("startBtn");
    startBtn->setFixedWidth(260);
    connect(startBtn, &QPushButton::clicked, this, &ExamWidget::startExam);

    sl->addWidget(icon); sl->addWidget(tit); sl->addWidget(info);
    sl->addWidget(instr); sl->addWidget(startBtn, 0, Qt::AlignCenter);

    m_stack->addWidget(startPage);
    QWidget* examPage = new QWidget;
    QVBoxLayout* el = new QVBoxLayout(examPage);
    el->setContentsMargins(24, 16, 24, 16); el->setSpacing(12);

    QHBoxLayout* timerRow = new QHBoxLayout;
    m_timerLabel = new QLabel(this); m_timerLabel->setObjectName("timerLabel");
    m_timeWarning = new QLabel("⚠ Temps limité !", this);
    m_timeWarning->setObjectName("timeWarning"); m_timeWarning->setVisible(false);
    timerRow->addStretch(); timerRow->addWidget(m_timeWarning);
    timerRow->addWidget(m_timerLabel);
    el->addLayout(timerRow);

    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    QWidget* qContainer = new QWidget;
    QVBoxLayout* qcl = new QVBoxLayout(qContainer);
    qcl->setSpacing(14);

    for (const auto& sv : m_data["sections"].toArray()) {
        QJsonObject sec = sv.toObject();
        QLabel* secHdr = new QLabel(sec["nom"].toString() +
                                    QString("  [%1 pts]").arg(sec["points_total"].toInt()),
                                    qContainer);
        secHdr->setObjectName("secHeader");
        qcl->addWidget(secHdr);

        for (const auto& qv : sec["questions"].toArray()) {
            QJsonObject q = qv.toObject();
            QString type = q["type"].toString();

            QFrame* card = new QFrame(qContainer);
            card->setObjectName("qCard");
            QVBoxLayout* cl = new QVBoxLayout(card);
            cl->setSpacing(8);

            QLabel* qLabel = new QLabel(
                QString("<b>Q%1.</b> %2  <span style='color:#4f6ef7'>[%3 pt(s)]</span>")
                    .arg(q["id"].toInt()).arg(q["question"].toString()).arg(q["points"].toInt()),
                card);
            qLabel->setObjectName("questionText"); qLabel->setWordWrap(true);
            cl->addWidget(qLabel);

            QuestionUI qui; qui.question = q;

            if (type == "qcm") {
                qui.group = new QButtonGroup(card);
                qui.group->setExclusive(true);
                QJsonArray opts = q["options"].toArray();
                for (int oi = 0; oi < opts.size(); ++oi) {
                    QRadioButton* rb = new QRadioButton(opts[oi].toString(), card);
                    rb->setObjectName("radioOpt");
                    qui.group->addButton(rb, oi);
                    cl->addWidget(rb);
                }
            } else if (type == "vrai_faux") {
                qui.group = new QButtonGroup(card);
                qui.group->setExclusive(true);
                QRadioButton* vrai = new QRadioButton("✅  Vrai", card);
                QRadioButton* faux = new QRadioButton("❌  Faux", card);
                vrai->setObjectName("radioOpt"); faux->setObjectName("radioOpt");
                qui.group->addButton(vrai, 1);
                qui.group->addButton(faux, 0);
                cl->addWidget(vrai); cl->addWidget(faux);
            } else { // ouverte
                qui.textEdit = new QTextEdit(card);
                qui.textEdit->setObjectName("openAnswer");
                qui.textEdit->setPlaceholderText("Votre réponse...");
                qui.textEdit->setMaximumHeight(90);
                cl->addWidget(qui.textEdit);
            }

            m_quis.append(qui);
            qcl->addWidget(card);
        }
    }
    qcl->addStretch();
    scroll->setWidget(qContainer);
    el->addWidget(scroll);

    QPushButton* submitBtn = new QPushButton("✔  Remettre l'examen", examPage);
    submitBtn->setObjectName("submitBtn");
    connect(submitBtn, &QPushButton::clicked, this, &ExamWidget::onSubmit);
    el->addWidget(submitBtn);

    m_stack->addWidget(examPage);

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(m_stack);
}

void ExamWidget::startExam() {
    m_stack->setCurrentIndex(1);
    m_timer->start(1000);
    onTick();
}

void ExamWidget::onTick() {
    int h = m_secondsLeft / 3600;
    int m = (m_secondsLeft % 3600) / 60;
    int s = m_secondsLeft % 60;
    m_timerLabel->setText(QString("⏱ %1:%2:%3")
                              .arg(h, 2, 10, QChar('0'))
                              .arg(m, 2, 10, QChar('0'))
                              .arg(s, 2, 10, QChar('0')));

    if (m_secondsLeft <= 300) {
        m_timeWarning->setVisible(true);
        m_timerLabel->setStyleSheet("color: #e05252; font-weight: 700;");
    }

    if (m_secondsLeft <= 0) {
        m_timer->stop();
        QMessageBox::warning(this, "Temps écoulé !",
                             "Le temps est écoulé. L'examen va être soumis automatiquement.");
        onSubmit();
        return;
    }
    --m_secondsLeft;
}

void ExamWidget::onSubmit() {
    m_timer->stop();

    int totalPts = 0, earned = 0;

    for (auto& qui : m_quis) {
        int pts = qui.question["points"].toInt(1);
        totalPts += pts;
        QString type = qui.question["type"].toString();

        if (type == "qcm" && qui.group) {
            int correct = qui.question["reponse_correcte"].toInt();
            if (qui.group->checkedId() == correct) earned += pts;
        } else if (type == "vrai_faux" && qui.group) {
            bool correct = qui.question["reponse_correcte"].toBool();
            int givenId  = qui.group->checkedId();
            if ((givenId == 1) == correct) earned += pts;
        }
    }

    double pct = totalPts > 0 ? (100.0 * earned / totalPts) : 0;
    QString grade = pct >= 85 ? "🏆 Excellent !" : pct >= 70 ? "👍 Bien !" : pct >= 50 ? "📚 Passable" : "❌ Insuffisant";

    m_timerLabel->setText(QString("%1  %2/%3 pts (%4%)  — Questions ouvertes à corriger manuellement.")
        .arg(grade).arg(earned).arg(totalPts).arg(int(pct)));
    QString col = pct>=70?"#3dba6a":pct>=50?"#e0a052":"#e05252";
    m_timerLabel->setStyleSheet(QString("font-size:14px;font-weight:700;color:%1;").arg(col));
    m_timeWarning->setVisible(false);
}

void ExamWidget::applyStyles() {
    if (m_dark) {
        setStyleSheet(R"(
        QDialog { background: #0f1117; }
        QWidget { background: #0f1117; color: #e8eaf0;
                  font-family: 'Segoe UI', 'Helvetica Neue', Arial; }

        QLabel#dlgTitle { font-size: 22px; font-weight: 700; color: #fff; }
        QLabel#infoLabel { font-size: 14px; color: #6b8cf7; }
        QLabel#instrLabel { font-size: 13px; color: #8a8ea0; max-width: 500px; }

        QPushButton#startBtn {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2d3bca,stop:1 #4f6ef7);
            border: none; border-radius: 10px; color: #fff;
            font-size: 15px; font-weight: 600; padding: 14px;
        }
        QPushButton#startBtn:hover {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #3a49d9,stop:1 #6080ff);
        }

        QLabel#timerLabel { font-size: 20px; font-weight: 700; color: #4f6ef7; font-variant-numeric: tabular-nums; }
        QLabel#timeWarning { font-size: 13px; color: #e05252; font-weight: 600; margin-right: 12px; }

        QLabel#secHeader {
            font-size: 15px; font-weight: 700; color: #6b8cf7;
            border-bottom: 1px solid #2a2e3d; padding-bottom: 6px; margin-top: 8px;
        }

        QFrame#qCard {
            background: #141720; border: 1px solid #2a2e3d;
            border-radius: 10px; padding: 6px;
        }

        QLabel#questionText { font-size: 13px; color: #e0e4f0; line-height: 1.5; }

        QRadioButton#radioOpt { color: #c0c4d4; font-size: 13px; spacing: 8px; }
        QRadioButton#radioOpt:hover { color: #ffffff; }
        QRadioButton#radioOpt::indicator {
            width: 16px; height: 16px; border-radius: 8px;
            border: 2px solid #3a3e50; background: #141720;
        }
        QRadioButton#radioOpt::indicator:checked {
            background: #4f6ef7; border-color: #4f6ef7;
        }

        QTextEdit#openAnswer {
            background: #1a1e2c; border: 1px solid #2a2e3d;
            border-radius: 8px; color: #e0e4f0; font-size: 13px;
            padding: 8px;
        }
        QTextEdit#openAnswer:focus { border-color: #4f6ef7; }

        QPushButton#submitBtn {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #1a8a40,stop:1 #22aa55);
            border: none; border-radius: 10px;
            color: #fff; font-size: 15px; font-weight: 600; padding: 14px;
            min-height: 48px;
        }
        QPushButton#submitBtn:hover {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #22aa50,stop:1 #2acc66);
        }

        QScrollBar:vertical { background: #0f1117; width: 8px; border-radius: 4px; }
        QScrollBar::handle:vertical { background: #2a2e3d; border-radius: 4px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
        )");
    } else {
        setStyleSheet(R"(
        QDialog { background: #f5f6fa; }
        QWidget { background: #f5f6fa; color: #1a1a2e;
                  font-family: 'Segoe UI', 'Helvetica Neue', Arial; }

        QLabel#dlgTitle { font-size: 22px; font-weight: 700; color: #1a1a2e; }
        QLabel#infoLabel { font-size: 14px; color: #4f6ef7; }
        QLabel#instrLabel { font-size: 13px; color: #777; max-width: 500px; }

        QPushButton#startBtn {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2d3bca,stop:1 #4f6ef7);
            border: none; border-radius: 10px; color: #fff;
            font-size: 15px; font-weight: 600; padding: 14px;
        }
        QPushButton#startBtn:hover {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #3a49d9,stop:1 #6080ff);
        }

        QLabel#timerLabel { font-size: 20px; font-weight: 700; color: #4f6ef7; font-variant-numeric: tabular-nums; }
        QLabel#timeWarning { font-size: 13px; color: #c23b3b; font-weight: 600; margin-right: 12px; }

        QLabel#secHeader {
            font-size: 15px; font-weight: 700; color: #4f6ef7;
            border-bottom: 1px solid #ddd; padding-bottom: 6px; margin-top: 8px;
        }

        QFrame#qCard {
            background: #ffffff; border: 1px solid #ddd;
            border-radius: 10px; padding: 6px;
        }

        QLabel#questionText { font-size: 13px; color: #1a1a2e; line-height: 1.5; }

        QRadioButton#radioOpt { color: #444; font-size: 13px; spacing: 8px; }
        QRadioButton#radioOpt:hover { color: #1a1a2e; }
        QRadioButton#radioOpt::indicator {
            width: 16px; height: 16px; border-radius: 8px;
            border: 2px solid #ccc; background: #ffffff;
        }
        QRadioButton#radioOpt::indicator:checked {
            background: #4f6ef7; border-color: #4f6ef7;
        }

        QTextEdit#openAnswer {
            background: #ffffff; border: 1px solid #ddd;
            border-radius: 8px; color: #1a1a2e; font-size: 13px;
            padding: 8px;
        }
        QTextEdit#openAnswer:focus { border-color: #4f6ef7; }

        QPushButton#submitBtn {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #1a8a40,stop:1 #22aa55);
            border: none; border-radius: 10px;
            color: #fff; font-size: 15px; font-weight: 600; padding: 14px;
            min-height: 48px;
        }
        QPushButton#submitBtn:hover {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #22aa50,stop:1 #2acc66);
        }

        QScrollBar:vertical { background: #f5f6fa; width: 8px; border-radius: 4px; }
        QScrollBar::handle:vertical { background: #ccc; border-radius: 4px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
        )");
    }
}

#include "flashcardwidget.h"
#include "styles.h"
#include "toast.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QJsonObject>
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>
#include <QFileInfo>

FlashcardWidget::FlashcardWidget(const QJsonObject& data, bool darkTheme, QWidget* parent)
    : QWidget(parent), m_allCards(data["cartes"].toArray()), m_dark(darkTheme)
{
    for (int i = 0; i < m_allCards.size(); ++i) m_deck.append(i);

    setMinimumSize(600, 520);
    applyStyles();

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(28,22,28,22); root->setSpacing(12);

    QLabel* title = new QLabel(data["titre"].toString());
    title->setObjectName("title"); root->addWidget(title);

    QHBoxLayout* topRow = new QHBoxLayout;
    m_modeLabel = new QLabel("Mode : Toutes les cartes");
    m_modeLabel->setObjectName("info");
    m_statsLabel = new QLabel;
    m_statsLabel->setObjectName("info");
    m_statsLabel->setAlignment(Qt::AlignRight);
    topRow->addWidget(m_modeLabel); topRow->addStretch(); topRow->addWidget(m_statsLabel);
    root->addLayout(topRow);
    QHBoxLayout* counterRow = new QHBoxLayout;
    m_counterLabel = new QLabel; m_counterLabel->setObjectName("info");
    m_catLabel = new QLabel;
    m_catLabel->setStyleSheet(m_dark
                                  ? "background:#1a1f30;border-radius:10px;padding:2px 10px;font-size:11px;color:#4f6ef7;"
                                  : "background:#e8eeff;border-radius:10px;padding:2px 10px;font-size:11px;color:#2d3bca;");
    counterRow->addWidget(m_counterLabel); counterRow->addStretch(); counterRow->addWidget(m_catLabel);
    root->addLayout(counterRow);


    QFrame* cardFrame = new QFrame;
    cardFrame->setObjectName("flashCard");
    cardFrame->setMinimumHeight(200);
    cardFrame->setCursor(Qt::PointingHandCursor);
    QVBoxLayout* cl = new QVBoxLayout(cardFrame);
    cl->setAlignment(Qt::AlignCenter);

    m_hintLabel = new QLabel("Cliquez pour retourner");
    m_hintLabel->setObjectName("info"); m_hintLabel->setAlignment(Qt::AlignCenter);

    m_cardLabel = new QLabel;
    m_cardLabel->setObjectName("cardText");
    m_cardLabel->setAlignment(Qt::AlignCenter);
    m_cardLabel->setWordWrap(true);

    cl->addStretch(); cl->addWidget(m_hintLabel); cl->addSpacing(8);
    cl->addWidget(m_cardLabel); cl->addStretch();


    cardFrame->installEventFilter(this);
    root->addWidget(cardFrame, 1);


    QHBoxLayout* ratingRow = new QHBoxLayout;
    m_failedBtn = new QPushButton("✗  À revoir"); m_failedBtn->setObjectName("failedBtn");
    m_knownBtn  = new QPushButton("✓  Compris");  m_knownBtn->setObjectName("knownBtn");
    m_failedBtn->setFixedHeight(42); m_knownBtn->setFixedHeight(42);
    connect(m_failedBtn, &QPushButton::clicked, this, &FlashcardWidget::onFailed);
    connect(m_knownBtn,  &QPushButton::clicked, this, &FlashcardWidget::onKnown);
    ratingRow->addWidget(m_failedBtn); ratingRow->addStretch(); ratingRow->addWidget(m_knownBtn);
    root->addLayout(ratingRow);


    m_flipBtn = new QPushButton("🔄  Retourner"); m_flipBtn->setObjectName("primary");
    m_flipBtn->setFixedHeight(46);
    connect(m_flipBtn, &QPushButton::clicked, this, &FlashcardWidget::onFlip);
    root->addWidget(m_flipBtn);


    QHBoxLayout* nav = new QHBoxLayout;
    m_prevBtn = new QPushButton("← Précédent"); m_prevBtn->setObjectName("secondary");
    m_nextBtn = new QPushButton("Suivant →");   m_nextBtn->setObjectName("secondary");
    connect(m_prevBtn, &QPushButton::clicked, this, &FlashcardWidget::onPrev);
    connect(m_nextBtn, &QPushButton::clicked, this, &FlashcardWidget::onNext);
    nav->addWidget(m_prevBtn); nav->addStretch(); nav->addWidget(m_nextBtn);
    root->addLayout(nav);


    QHBoxLayout* modeRow = new QHBoxLayout;
    m_reviewFailedBtn = new QPushButton("🔄  Revoir uniquement les difficiles (0)");
    m_reviewFailedBtn->setObjectName("secondary"); m_reviewFailedBtn->setEnabled(false);
    m_reviewAllBtn = new QPushButton("📋  Toutes les cartes");
    m_reviewAllBtn->setObjectName("secondary"); m_reviewAllBtn->setVisible(false);
    connect(m_reviewFailedBtn, &QPushButton::clicked, this, &FlashcardWidget::reviewFailedOnly);
    connect(m_reviewAllBtn,    &QPushButton::clicked, this, &FlashcardWidget::reviewAll);
    modeRow->addWidget(m_reviewFailedBtn); modeRow->addWidget(m_reviewAllBtn);
    root->addLayout(modeRow);


    // Bouton Anki supprimé

    loadCard(0);
    updateStats();
}

bool FlashcardWidget::eventFilter(QObject* obj, QEvent* ev) {
    if (ev->type() == QEvent::MouseButtonPress) { onFlip(); return true; }
    return QWidget::eventFilter(obj, ev);
}

void FlashcardWidget::loadCard(int idx) {
    if (m_deck.isEmpty()) {
        m_cardLabel->setText("✅  Toutes les cartes complétées !");
        m_hintLabel->setText(""); return;
    }
    m_current = qBound(0, idx, m_deck.size()-1);
    m_flipped  = false;

    int realIdx = m_deck[m_current];
    QJsonObject c = m_allCards[realIdx].toObject();
    m_counterLabel->setText(QString("Carte %1 / %2").arg(m_current+1).arg(m_deck.size()));
    m_catLabel->setText(c["categorie"].toString());
    m_hintLabel->setText("Cliquez pour retourner la carte");
    m_cardLabel->setText(c["recto"].toString());
    m_cardLabel->setProperty("side","recto");
    m_cardLabel->setStyleSheet(m_dark
                                   ? "font-size:18px;font-weight:600;color:#e8eaf0;"
                                   : "font-size:18px;font-weight:600;color:#1a1a2e;");
    QString state;
    if (m_known.contains(realIdx))  state = " ✓";
    else if (m_failed.contains(realIdx)) state = " ✗";
    m_catLabel->setText(c["categorie"].toString() + state);

    m_prevBtn->setEnabled(m_current > 0);
    m_nextBtn->setEnabled(m_current < m_deck.size()-1);
    m_flipBtn->setText("🔄  Retourner");
}

void FlashcardWidget::onFlip() {
    if (m_deck.isEmpty()) return;
    int realIdx = m_deck[m_current];
    QJsonObject c = m_allCards[realIdx].toObject();
    m_flipped = !m_flipped;
    if (m_flipped) {
        m_cardLabel->setText(c["verso"].toString());
        m_cardLabel->setStyleSheet(m_dark ? "font-size:15px;color:#a0c4f0;" : "font-size:15px;color:#2d3bca;");
        m_hintLabel->setText("📌 Verso");
        m_flipBtn->setText("🔄  Voir le recto");
    } else {
        m_cardLabel->setText(c["recto"].toString());
        m_cardLabel->setStyleSheet(m_dark
                                       ? "font-size:18px;font-weight:600;color:#e8eaf0;"
                                       : "font-size:18px;font-weight:600;color:#1a1a2e;");
        m_hintLabel->setText("Cliquez pour retourner la carte");
        m_flipBtn->setText("🔄  Retourner");
    }
}

void FlashcardWidget::onPrev() { loadCard(m_current - 1); }
void FlashcardWidget::onNext() { loadCard(m_current + 1); }

void FlashcardWidget::onKnown() {
    if (m_deck.isEmpty()) return;
    int realIdx = m_deck[m_current];
    m_known.insert(realIdx);
    m_failed.remove(realIdx);
    updateStats();
    if (m_current < m_deck.size()-1) onNext();
    else loadCard(m_current);
}

void FlashcardWidget::onFailed() {
    if (m_deck.isEmpty()) return;
    int realIdx = m_deck[m_current];
    m_failed.insert(realIdx);
    m_known.remove(realIdx);
    updateStats();
    if (m_current < m_deck.size()-1) onNext();
    else loadCard(m_current);
}

void FlashcardWidget::reviewFailedOnly() {
    if (m_failed.isEmpty()) return;
    m_deck.clear();
    for (int i : m_failed) m_deck.append(i);
    std::sort(m_deck.begin(), m_deck.end());
    m_reviewMode = true;
    m_modeLabel->setText("🔄 Mode révision : cartes difficiles seulement");
    m_modeLabel->setStyleSheet("color:#e05252;font-size:13px;font-weight:600;");
    m_reviewAllBtn->setVisible(true);
    loadCard(0);
}

void FlashcardWidget::reviewAll() {
    m_deck.clear();
    for (int i = 0; i < m_allCards.size(); ++i) m_deck.append(i);
    m_reviewMode = false;
    m_modeLabel->setText("Mode : Toutes les cartes");
    m_modeLabel->setStyleSheet("color:#6b7280;font-size:13px;");
    m_reviewAllBtn->setVisible(false);
    loadCard(0);
}

void FlashcardWidget::updateStats() {
    int total   = m_allCards.size();
    int known   = m_known.size();
    int failed  = m_failed.size();
    int pending = total - known - failed;
    m_statsLabel->setText(
        QString("✓ %1  ✗ %2  · %3").arg(known).arg(failed).arg(pending));
    m_reviewFailedBtn->setText(
        QString("🔄  Revoir uniquement les difficiles (%1)").arg(failed));
    m_reviewFailedBtn->setEnabled(failed > 0);
}

void FlashcardWidget::exportAnki() {
    if (m_allCards.isEmpty()) {
        QMessageBox::warning(this, "", "Aucune carte à exporter.");
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, "Exporter vers Anki",
                                                "flashcards_anki.txt", "Texte tabulé (*.txt)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".txt", Qt::CaseInsensitive)) path += ".txt";

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "", "Impossible d'écrire le fichier.");
        return;
    }
    f.write("#separator:tab\n#html:true\n#columns:Front\tBack\tTags\n#tags column:3\n");

    for (const auto& v : m_allCards) {
        QJsonObject c = v.toObject();
        QString front = c["recto"].toString().replace('\t', ' ').replace('\n', QLatin1String("<br>"));
        QString back  = c["verso"].toString().replace('\t', ' ').replace('\n', QLatin1String("<br>"));
        QString tag   = c["categorie"].toString().simplified().replace(' ', '_');
        if (tag.isEmpty()) tag = "StudyAI";
        f.write((front + "\t" + back + "\t" + tag + "\n").toUtf8());
    }
    f.close();
    Toast::show(this, "🃏 Export Anki réussi : " + QFileInfo(path).fileName(), Toast::Success);
}

void FlashcardWidget::applyStyles() {
    if (m_dark) {
        setStyleSheet(AppStyles::dark() + R"(
        QFrame#flashCard{background:#141720;border:2px solid #2a2e3d;border-radius:16px;}
        QFrame#flashCard:hover{border-color:#4f6ef7;}
        QLabel#cardText{font-size:18px;font-weight:600;color:#e8eaf0;}
        QPushButton#knownBtn{background:#0f2a1a;border:2px solid #3dba6a;color:#3dba6a;border-radius:10px;font-size:14px;font-weight:600;}
        QPushButton#knownBtn:hover{background:#1a3a2a;color:#5dda8a;}
        QPushButton#failedBtn{background:#2a0f0f;border:2px solid #e05252;color:#e05252;border-radius:10px;font-size:14px;font-weight:600;}
        QPushButton#failedBtn:hover{background:#3a1a1a;color:#ff7070;}
        )");
    } else {
        setStyleSheet(AppStyles::light() + R"(
        QFrame#flashCard{background:#ffffff;border:2px solid #ddd;border-radius:16px;}
        QFrame#flashCard:hover{border-color:#4f6ef7;}
        QLabel#cardText{font-size:18px;font-weight:600;color:#1a1a2e;}
        QPushButton#knownBtn{background:#e6f7ec;border:2px solid #1d9e75;color:#1d9e75;border-radius:10px;font-size:14px;font-weight:600;}
        QPushButton#knownBtn:hover{background:#d2f0de;color:#16835f;}
        QPushButton#failedBtn{background:#fdeaea;border:2px solid #e05252;color:#c23b3b;border-radius:10px;font-size:14px;font-weight:600;}
        QPushButton#failedBtn:hover{background:#fbd9d9;color:#a92e2e;}
        )");
    }
}
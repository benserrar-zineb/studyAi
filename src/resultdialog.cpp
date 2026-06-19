#include "resultdialog.h"
#include "styles.h"
#include "toast.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QFrame>
#include <QJsonArray>
#include <QClipboard>
#include <QApplication>
#include <QPrinter>
#include <QTextDocument>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>

static QFrame* makeCard(QWidget* p) {
    auto* f = new QFrame(p); f->setObjectName("card"); return f;
}

ResultDialog::ResultDialog(FeatureType feature, const QJsonObject& data, bool darkTheme, QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(700,560); resize(760,620);
    setStyleSheet(darkTheme ? AppStyles::dark() : AppStyles::light());
    switch(feature) {
    case FeatureType::Resume:     buildResumeUi(data);    break;
    case FeatureType::PointsCles: buildPointsClesUi(data); break;
    case FeatureType::Glossaire:  buildGlossaireUi(data); break;
    default: break;
    }
}

void ResultDialog::addCopyExportBar(const QString& text) {
    m_fullText = text;
    QHBoxLayout* bar = new QHBoxLayout;

    QPushButton* btnCopy = new QPushButton("📋  Copier", this);
    btnCopy->setObjectName("secondary"); btnCopy->setFixedHeight(38);
    btnCopy->setCursor(Qt::PointingHandCursor);
    connect(btnCopy, &QPushButton::clicked, this, [this]{
        QApplication::clipboard()->setText(m_fullText);
        Toast::show(this, "Texte copié dans le presse-papiers !", Toast::Success);
    });

    QPushButton* btnPdf = new QPushButton("📄  Export PDF", this);
    btnPdf->setObjectName("primary"); btnPdf->setFixedHeight(38);
    btnPdf->setCursor(Qt::PointingHandCursor);
    connect(btnPdf, &QPushButton::clicked, this, [this]{
        QString path = QFileDialog::getSaveFileName(this,"Exporter PDF","","PDF (*.pdf)");
        if (path.isEmpty()) return;
        if (!path.endsWith(".pdf")) path+=".pdf";
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(path);
        QTextDocument doc; doc.setPlainText(m_fullText);
        doc.print(&printer);
        Toast::show(this,"PDF exporté : "+QFileInfo(path).fileName(), Toast::Success);
    });

    QPushButton* btnTxt = new QPushButton("💾  Sauvegarder .txt", this);
    btnTxt->setObjectName("secondary"); btnTxt->setFixedHeight(38);
    btnTxt->setCursor(Qt::PointingHandCursor);
    connect(btnTxt, &QPushButton::clicked, this, [this]{
        QString path = QFileDialog::getSaveFileName(this,"Sauvegarder","","Texte (*.txt)");
        if (path.isEmpty()) return;
        if (!path.endsWith(".txt")) path+=".txt";
        QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) return;
        QTextStream(&f) << m_fullText; f.close();
        Toast::show(this,"Fichier sauvegardé !", Toast::Success);
    });

    bar->addWidget(btnCopy); bar->addWidget(btnTxt);
    bar->addStretch(); bar->addWidget(btnPdf);
    static_cast<QVBoxLayout*>(layout())->addLayout(bar);
}

void ResultDialog::buildResumeUi(const QJsonObject& data) {
    setWindowTitle("Résumé — " + data["titre"].toString());
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24,20,24,20); root->setSpacing(14);

    QLabel* title = new QLabel(data["titre"].toString(), this);
    title->setObjectName("title"); title->setWordWrap(true);
    root->addWidget(title);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    QWidget* cnt = new QWidget; QVBoxLayout* cl = new QVBoxLayout(cnt); cl->setSpacing(12);

    auto addCard = [&](const QString& hdr, const QString& body){
        auto* card = makeCard(cnt); auto* vl = new QVBoxLayout(card);
        auto* h = new QLabel(hdr, card); h->setObjectName("subtitle");
        auto* b = new QLabel(body, card); b->setWordWrap(true);
        vl->addWidget(h); vl->addWidget(b); cl->addWidget(card);
    };
    addCard("📌 Introduction", data["introduction"].toString());
    for (const auto& sv : data["sections"].toArray()) {
        auto s = sv.toObject();
        addCard("▸ "+s["titre"].toString(), s["contenu"].toString());
    }
    addCard("✅ Conclusion", data["conclusion"].toString());

    QJsonArray kws = data["mots_cles"].toArray();
    QStringList kl; for (const auto& k : kws) kl << k.toString();
    auto* kwCard = makeCard(cnt); auto* kwl = new QVBoxLayout(kwCard);
    auto* kwH = new QLabel("🏷 Mots-clés", kwCard); kwH->setObjectName("subtitle");
    auto* kwT = new QLabel(kl.join("  ·  "), kwCard); kwT->setWordWrap(true);
    kwl->addWidget(kwH); kwl->addWidget(kwT); cl->addWidget(kwCard);
    cl->addStretch();
    scroll->setWidget(cnt); root->addWidget(scroll,1);

    QString plain;
    plain += data["titre"].toString() + "\n\n";
    plain += "INTRODUCTION\n" + data["introduction"].toString() + "\n\n";
    for (const auto& sv : data["sections"].toArray()) {
        auto s = sv.toObject();
        plain += s["titre"].toString().toUpper() + "\n" + s["contenu"].toString() + "\n\n";
    }
    plain += "CONCLUSION\n" + data["conclusion"].toString() + "\n\nMOTS-CLES: " + kl.join(", ");
    addCopyExportBar(plain);
}

void ResultDialog::buildPointsClesUi(const QJsonObject& data) {
    setWindowTitle("Points Clés — " + data["titre"].toString());
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24,20,24,20); root->setSpacing(14);

    QLabel* title = new QLabel(data["titre"].toString(), this);
    title->setObjectName("title"); title->setWordWrap(true);
    root->addWidget(title);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    QWidget* cnt = new QWidget; QVBoxLayout* cl = new QVBoxLayout(cnt); cl->setSpacing(10);

    QString plain;
    QJsonArray pts = data["points"].toArray();
    for (const auto& pv : pts) {
        QJsonObject p = pv.toObject();
        QString imp = p["importance"].toString();
        QString col = (imp=="haute")?"#e05252":(imp=="moyenne")?"#e0a052":"#52a0e0";
        auto* card = makeCard(cnt); auto* hl = new QHBoxLayout(card);
        auto* num = new QLabel(QString::number(p["numero"].toInt()),card);
        num->setFixedSize(34,34); num->setAlignment(Qt::AlignCenter);
        num->setStyleSheet(QString("background:%1;border-radius:17px;color:#fff;font-weight:700;font-size:13px;").arg(col));
        auto* vl = new QVBoxLayout;
        auto* h = new QLabel(p["titre"].toString(),card); h->setObjectName("subtitle");
        auto* b = new QLabel(p["description"].toString(),card); b->setWordWrap(true);
        vl->addWidget(h); vl->addWidget(b); hl->addWidget(num); hl->addLayout(vl);
        cl->addWidget(card);
        plain += QString("%1. %2\n%3\n\n").arg(p["numero"].toInt()).arg(p["titre"].toString(),p["description"].toString());
    }
    auto* twCard = makeCard(cnt); auto* twl = new QVBoxLayout(twCard);
    auto* twH = new QLabel("💡 Message principal",twCard); twH->setObjectName("subtitle");
    auto* twT = new QLabel(data["takeaway"].toString(),twCard); twT->setWordWrap(true);
    twl->addWidget(twH); twl->addWidget(twT); cl->addWidget(twCard);
    cl->addStretch();
    plain += "MESSAGE PRINCIPAL:\n" + data["takeaway"].toString();
    scroll->setWidget(cnt); root->addWidget(scroll,1);
    addCopyExportBar(plain);
}

void ResultDialog::buildGlossaireUi(const QJsonObject& data) {
    setWindowTitle("Glossaire — " + data["titre"].toString());
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24,20,24,20); root->setSpacing(14);

    QLabel* title = new QLabel(data["titre"].toString(),this);
    title->setObjectName("title"); title->setWordWrap(true);
    root->addWidget(title);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    QWidget* cnt = new QWidget; QVBoxLayout* cl = new QVBoxLayout(cnt); cl->setSpacing(8);

    QString plain;
    for (const auto& tv : data["termes"].toArray()) {
        QJsonObject t = tv.toObject();
        auto* card = makeCard(cnt); auto* vl = new QVBoxLayout(card);
        auto* term = new QLabel(t["terme"].toString(),card);
        term->setStyleSheet("font-size:14px;font-weight:700;color:#4f6ef7;");
        auto* def = new QLabel(t["definition"].toString(),card); def->setWordWrap(true);
        auto* ctx = new QLabel("📌 "+t["contexte"].toString(),card);
        ctx->setWordWrap(true); ctx->setStyleSheet("font-size:11px;color:#5a6080;font-style:italic;");
        vl->addWidget(term); vl->addWidget(def); vl->addWidget(ctx);
        cl->addWidget(card);
        plain += t["terme"].toString()+":\n"+t["definition"].toString()+"\n"+t["contexte"].toString()+"\n\n";
    }
    cl->addStretch();
    scroll->setWidget(cnt); root->addWidget(scroll,1);
    addCopyExportBar(plain);
}

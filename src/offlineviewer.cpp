#include "offlineviewer.h"
#include "styles.h"
#include "toast.h"
#include "exportutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSplitter>
#include <QPrinter>
#include <QTextDocument>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QApplication>
#include <QClipboard>

OfflineViewer::OfflineViewer(int userId, bool darkTheme, QWidget* parent)
    : QDialog(parent), m_userId(userId)
{
    setWindowTitle("📂  Mes résultats sauvegardés (Mode hors ligne)");
    setMinimumSize(860,580); showMaximized();
    setStyleSheet(darkTheme ? AppStyles::dark() : AppStyles::light());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(20,18,20,18); root->setSpacing(12);

    QLabel* hdr = new QLabel("📂  Résultats sauvegardés — consultables sans internet");
    hdr->setStyleSheet(QString("font-size:17px;font-weight:700;color:%1;")
                           .arg(darkTheme ? "#fff" : "#1a1a2e"));
    root->addWidget(hdr);

    QLabel* info = new QLabel("ℹ️  Tous vos résultats sont stockés localement. Accessible même sans connexion.");
    info->setObjectName("info"); root->addWidget(info);

    m_search = new QLineEdit;
    m_search->setPlaceholderText("🔍  Rechercher...");
    m_search->setFixedHeight(40);
    connect(m_search, &QLineEdit::textChanged, this, &OfflineViewer::onSearch);
    root->addWidget(m_search);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);


    QWidget* leftW = new QWidget; leftW->setStyleSheet("background:transparent;");
    QVBoxLayout* ll = new QVBoxLayout(leftW);
    ll->setContentsMargins(0,0,0,0);
    m_list = new QListWidget;
    ll->addWidget(m_list);
    splitter->addWidget(leftW);


    QWidget* rightW = new QWidget; rightW->setStyleSheet("background:transparent;");
    QVBoxLayout* rl = new QVBoxLayout(rightW);
    rl->setContentsMargins(0,0,0,0); rl->setSpacing(8);
    m_preview = new QTextEdit; m_preview->setReadOnly(true);
    m_preview->setPlaceholderText("Sélectionnez un élément pour voir le contenu...");

    QHBoxLayout* btnRow = new QHBoxLayout;
    QPushButton* btnCopy = new QPushButton("📋 Copier");    btnCopy->setObjectName("secondary");
    QPushButton* btnTxt  = new QPushButton("💾 .txt");      btnTxt->setObjectName("secondary");
    QPushButton* btnPdf  = new QPushButton("📄 PDF");       btnPdf->setObjectName("primary");
    btnPdf->setStyleSheet(
        "QPushButton { background: #4f6ef7; color: white; border-radius: 8px; padding: 8px 16px; font-weight: bold; }"
        "QPushButton:hover { background: #3a5ae0; }"
        );

    connect(btnCopy, &QPushButton::clicked, this, &OfflineViewer::copyText);
    connect(btnTxt,  &QPushButton::clicked, this, &OfflineViewer::saveAsTxt);
    connect(btnPdf,  &QPushButton::clicked, this, &OfflineViewer::exportPdf);

    btnRow->addWidget(btnCopy); btnRow->addWidget(btnTxt);
    btnRow->addStretch(); btnRow->addWidget(btnPdf);
    rl->addWidget(m_preview,1); rl->addLayout(btnRow);
    splitter->addWidget(rightW);
    splitter->setSizes({300,580});
    root->addWidget(splitter,1);

    connect(m_list,&QListWidget::currentRowChanged,this,&OfflineViewer::onItemSelected);
    loadEntries();
}

void OfflineViewer::loadEntries(const QString& search) {
    m_list->clear();
    m_entries = Database::instance().getHistory(m_userId, search);
    for (const auto& e : m_entries) {
        QString fav = e.favorite ? " ⭐" : "";
        QString name = e.convName.isEmpty() ? e.feature : e.convName;
        m_list->addItem(name + fav + "\n" + e.createdAt);
    }
    if (m_entries.isEmpty())
        m_preview->setPlainText("Aucun résultat sauvegardé.\nAnalysez des documents pour les retrouver ici.");
}

void OfflineViewer::onSearch(const QString& t) { loadEntries(t); }

void OfflineViewer::onItemSelected(int row) {
    if (row<0||row>=m_entries.size()) return;
    const QString& raw = m_entries[row].resultText;


    QJsonObject obj = ExportUtils::parseResult(raw);
    if (!obj.isEmpty()) {
        QString title = m_entries[row].convName.isEmpty()
        ? m_entries[row].feature
        : m_entries[row].convName;
        auto blocks = ExportUtils::buildBlocks(obj);
        QString html = ExportUtils::toHtml(blocks, title);
        m_preview->setHtml(html);
    } else {

        m_preview->setPlainText(raw);
    }
}

void OfflineViewer::copyText() {
    if (m_preview->toPlainText().isEmpty()) return;
    QApplication::clipboard()->setText(m_preview->toPlainText());
    Toast::show(this,"Copié dans le presse-papiers !",Toast::Success);
}

void OfflineViewer::saveAsTxt() {
    if (m_preview->toPlainText().isEmpty()) return;
    QString path = QFileDialog::getSaveFileName(this,"Sauvegarder","","Texte (*.txt)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".txt")) path+=".txt";
    QFile f(path); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) return;
    QTextStream(&f) << m_preview->toPlainText(); f.close();
    Toast::show(this,"Fichier sauvegardé !",Toast::Success);
}

void OfflineViewer::exportPdf() {
    int row = m_list->currentRow(); if (row<0) return;
    QString path = QFileDialog::getSaveFileName(this,"Export PDF","","PDF (*.pdf)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".pdf")) path+=".pdf";

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);

    QJsonObject obj = ExportUtils::parseResult(m_entries[row].resultText);
    QTextDocument doc;
    if (!obj.isEmpty()) {
        QString title = m_entries[row].convName.isEmpty()
        ? m_entries[row].feature
        : m_entries[row].convName;
        auto blocks = ExportUtils::buildBlocks(obj);
        doc.setHtml(ExportUtils::toHtml(blocks, title));
    } else {
        doc.setPlainText(m_entries[row].resultText);
    }
    doc.print(&printer);
    Toast::show(this,"PDF exporté !",Toast::Success);
}
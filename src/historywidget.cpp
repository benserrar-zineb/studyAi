#include "historywidget.h"
#include "styles.h"
#include "exportutils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QMessageBox>
#include <QPrinter>
#include <QTextDocument>
#include <QFileDialog>

HistoryWidget::HistoryWidget(int userId, bool darkTheme, QWidget* parent)
    : QDialog(parent), m_userId(userId)
{
    setWindowTitle("Historique"); setMinimumSize(820,560);
    showMaximized();
    setStyleSheet(darkTheme ? AppStyles::dark() : AppStyles::light());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(20,18,20,18); root->setSpacing(12);

    QLabel* hdr = new QLabel("📚  Historique de vos générations");
    hdr->setStyleSheet(QString("font-size:18px;font-weight:700;color:%1;")
                           .arg(darkTheme ? "#fff" : "#1a1a2e"));
    root->addWidget(hdr);


    m_searchEdit = new QLineEdit;
    m_searchEdit->setPlaceholderText("🔍  Rechercher par nom, type...");
    m_searchEdit->setFixedHeight(40);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &HistoryWidget::onSearch);
    root->addWidget(m_searchEdit);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);


    QWidget* leftW = new QWidget; leftW->setStyleSheet("background:transparent;");
    QVBoxLayout* leftL = new QVBoxLayout(leftW);
    leftL->setContentsMargins(0,0,0,0); leftL->setSpacing(8);
    m_list = new QListWidget;
    QPushButton* btnClear = new QPushButton("🗑  Tout effacer"); btnClear->setObjectName("danger");
    connect(btnClear, &QPushButton::clicked, this, &HistoryWidget::onClear);
    leftL->addWidget(m_list); leftL->addWidget(btnClear);
    splitter->addWidget(leftW);


    QWidget* rightW = new QWidget; rightW->setStyleSheet("background:transparent;");
    QVBoxLayout* rightL = new QVBoxLayout(rightW);
    rightL->setContentsMargins(0,0,0,0); rightL->setSpacing(8);
    m_preview = new QTextEdit; m_preview->setReadOnly(true);
    m_preview->setPlaceholderText("Sélectionnez un élément pour voir le résultat...");

    QHBoxLayout* btnRow = new QHBoxLayout;
    m_btnFav     = new QPushButton("⭐ Favori");       m_btnFav->setObjectName("secondary");
    m_btnDelete  = new QPushButton("🗑 Supprimer");    m_btnDelete->setObjectName("danger");
    m_btnRestore = new QPushButton("↩ Restaurer");    m_btnRestore->setObjectName("secondary");
    m_btnExport  = new QPushButton("📄 Export PDF");  m_btnExport->setObjectName("primary");
    m_btnExport->setStyleSheet(
        "QPushButton { background: #4f6ef7; color: white; border-radius: 8px; padding: 8px 16px; font-weight: bold; }"
        "QPushButton:disabled { background: #c5caf7; color: #ffffff; }"
        "QPushButton:hover:enabled { background: #3a5ae0; }"
        );

    for (auto* b : {m_btnFav, m_btnDelete, m_btnRestore, m_btnExport}) b->setEnabled(false);

    connect(m_btnFav,     &QPushButton::clicked, this, &HistoryWidget::onFavorite);
    connect(m_btnDelete,  &QPushButton::clicked, this, &HistoryWidget::onDelete);
    connect(m_btnRestore, &QPushButton::clicked, this, &HistoryWidget::onRestore);
    connect(m_btnExport,  &QPushButton::clicked, this, &HistoryWidget::exportPdf);

    btnRow->addWidget(m_btnFav); btnRow->addWidget(m_btnDelete);
    btnRow->addStretch();
    btnRow->addWidget(m_btnRestore); btnRow->addWidget(m_btnExport);
    rightL->addWidget(m_preview,1); rightL->addLayout(btnRow);
    splitter->addWidget(rightW);
    splitter->setSizes({300,560});
    root->addWidget(splitter,1);

    connect(m_list, &QListWidget::currentRowChanged, this, &HistoryWidget::onItemSelected);
    loadHistory();
}

void HistoryWidget::loadHistory(const QString& search) {
    m_list->clear();
    m_entries = Database::instance().getHistory(m_userId, search);
    for (const auto& e : m_entries) {
        QString fav  = e.favorite ? " ⭐" : "";
        QString name = e.convName.isEmpty() ? e.feature : e.convName;
        auto* item = new QListWidgetItem(
            QString("%1%2\n%3\n%4").arg(name, fav, e.feature, e.createdAt));
        if (e.favorite) item->setForeground(QColor("#f0c040"));
        m_list->addItem(item);
    }
    m_preview->clear();
    for (auto* b : {m_btnFav,m_btnDelete,m_btnRestore,m_btnExport}) b->setEnabled(false);
}

void HistoryWidget::onSearch(const QString& text) { loadHistory(text); }

void HistoryWidget::onItemSelected(int row) {
    if (row<0||row>=m_entries.size()) return;
    const auto& e = m_entries[row];


    QJsonObject obj = ExportUtils::parseResult(e.resultText);
    if (!obj.isEmpty()) {
        QString title = e.convName.isEmpty() ? e.feature : e.convName;
        auto blocks = ExportUtils::buildBlocks(obj);
        m_preview->setHtml(ExportUtils::toHtml(blocks, title));
    } else {
        m_preview->setPlainText(e.resultText);
    }

    for (auto* b : {m_btnFav,m_btnDelete,m_btnRestore,m_btnExport}) b->setEnabled(true);
    m_btnFav->setText(e.favorite ? "★ Retirer favori" : "☆ Ajouter favori");
}

void HistoryWidget::onFavorite() {
    int row = m_list->currentRow();
    if (row<0) return;
    bool newVal = !m_entries[row].favorite;
    Database::instance().toggleFavorite(m_entries[row].id, newVal);
    loadHistory(m_searchEdit->text());
}

void HistoryWidget::onDelete() {
    int row = m_list->currentRow(); if (row<0) return;
    Database::instance().deleteHistory(m_entries[row].id);
    loadHistory(m_searchEdit->text());
}

void HistoryWidget::onClear() {
    if (QMessageBox::question(this,"Confirmation","Supprimer tout l'historique ?")!=QMessageBox::Yes) return;
    Database::instance().clearHistory(m_userId);
    loadHistory();
}

void HistoryWidget::onRestore() {
    int row = m_list->currentRow(); if (row<0) return;
    emit restoreRequested(m_entries[row].feature, m_entries[row].resultText);
    accept();
}

void HistoryWidget::exportPdf() {
    int row = m_list->currentRow(); if (row<0) return;
    QString path = QFileDialog::getSaveFileName(this,"Exporter PDF","","PDF (*.pdf)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".pdf")) path+=".pdf";
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    QTextDocument doc;
    QJsonObject obj = ExportUtils::parseResult(m_entries[row].resultText);
    if (!obj.isEmpty()) {
        QString title = m_entries[row].convName.isEmpty()
        ? m_entries[row].feature : m_entries[row].convName;
        auto blocks = ExportUtils::buildBlocks(obj);
        doc.setHtml(ExportUtils::toHtml(blocks, title));
    } else {
        doc.setPlainText(m_entries[row].resultText);
    }
    doc.print(&printer);
    QMessageBox::information(this,"✅ Exporté","PDF : "+path);
}
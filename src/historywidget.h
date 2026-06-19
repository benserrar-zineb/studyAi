#pragma once
#include <QDialog>
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include "database.h"

class HistoryWidget : public QDialog {
    Q_OBJECT
public:
    explicit HistoryWidget(int userId, bool darkTheme = true, QWidget* parent = nullptr);
signals:
    void restoreRequested(const QString& feature, const QString& result);
private slots:
    void onSearch(const QString& text);
    void onItemSelected(int row);
    void onDelete();
    void onClear();
    void onRestore();
    void onFavorite();
    void exportPdf();
private:
    void loadHistory(const QString& search = "");
    int  m_userId;
    QVector<HistoryEntry> m_entries;
    QListWidget  *m_list;
    QTextEdit    *m_preview;
    QLineEdit    *m_searchEdit;
    QPushButton  *m_btnDelete, *m_btnRestore, *m_btnExport, *m_btnFav;
};

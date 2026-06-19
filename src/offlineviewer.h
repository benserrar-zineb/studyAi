#pragma once
#include <QDialog>
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include "database.h"

class OfflineViewer : public QDialog {
    Q_OBJECT
public:
    explicit OfflineViewer(int userId, bool darkTheme = true, QWidget* parent = nullptr);
private:
    void loadEntries(const QString& search = "");
    void onSearch(const QString& text);
    void onItemSelected(int row);
    void exportPdf();
    void saveAsTxt();
    void copyText();

    int m_userId;
    QVector<HistoryEntry> m_entries;
    QListWidget* m_list;
    QTextEdit*   m_preview;
    QLineEdit*   m_search;
};

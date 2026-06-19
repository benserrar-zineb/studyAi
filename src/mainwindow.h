#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QProgressBar>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QTextEdit>
#include <QTabWidget>
#include <QComboBox>
#include <QByteArray>
#include <QCloseEvent>
#include "apihandler.h"
#include "database.h"

class ChatWidget;

class DropZone : public QLabel {
    Q_OBJECT
public: explicit DropZone(QWidget* p=nullptr);
signals: void fileDropped(const QString& path);
protected:
    void dragEnterEvent(QDragEnterEvent*) override;
    void dropEvent(QDropEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const User& user, QWidget* parent=nullptr);
signals:
    void logoutRequested();
protected:
    void closeEvent(QCloseEvent* e) override;
private slots:
    void onFileLoaded(const QString& path);
    void onAnalyze();
    void onResponseReady(FeatureType feature, const QString& json);
    void onError(const QString& msg);
    void openHistory();
    void openProfile();
    void openOffline();
    void onLogout();
    void clearPdf();
    void toggleTheme();
    void onLanguageChanged(int idx);
    void exportCurrentPdf();
    void openChat();
    void goHome(); // navigate back to main page

private:
    void buildUi();
    void buildHomePage();
    void showResultPage(QWidget* resultWidget, const QString& title, bool showExport = true);
    QPushButton* buildExportMenuButton(const QString& label);
    void applyTheme(bool dark);
    void setUiBusy(bool busy);
    void persistSettings();
    FeatureType selectedFeature() const;
    QString featureName(FeatureType f) const;
    QString generateConvName(FeatureType f, const QString& input) const;
    bool hasDocumentLoaded() const;

    User        m_user;
    bool        m_darkTheme = true;
    bool        m_busy      = false;

    // Navigation
    QStackedWidget* m_pages;      // 0=home, 1=result
    QWidget*        m_homePage;
    QWidget*        m_currentResult = nullptr;

    // Home page widgets
    DropZone*      m_dropZone;
    QLabel*        m_fileLabel;
    QPushButton*   m_clearBtn;
    QTextEdit*     m_textEdit;
    QTabWidget*    m_inputTabs;
    QButtonGroup*  m_featureGroup;
    QSpinBox*      m_paramSpin;
    QLabel*        m_paramLabel;
    QPushButton*   m_analyzeBtn;
    QPushButton*   m_chatBtn;
    QPushButton*   m_themeBtn;
    QComboBox*     m_langCombo;
    QComboBox*     m_difficultyCombo;
    QLabel*        m_difficultyLabel;
    QProgressBar*  m_progress;
    QLabel*        m_statusLabel;
    QLabel*        m_userLabel;

    // Result page header
    QLabel*        m_resultTitle;
    QPushButton*   m_backBtn;

    QByteArray  m_pdfData;
    QString     m_pdfName;
    QString     m_lastResult;
    FeatureType m_lastFeature = FeatureType::Resume;
    ApiHandler* m_api;

    // Conversation persistante du mode "Discuter avec le document" : on la garde en vie
    // tant que le document de référence ne change pas, pour ne pas perdre l'historique
    // quand on navigue entre l'accueil et le chat.
    ChatWidget* m_chatWidget = nullptr;
    QString     m_chatContextLabel;
};

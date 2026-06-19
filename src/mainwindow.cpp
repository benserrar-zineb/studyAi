#include "mainwindow.h"
#include "resultdialog.h"
#include "qcmwidget.h"
#include "examwidget.h"
#include "flashcardwidget.h"
#include "historywidget.h"
#include "profiledialog.h"
#include "offlineviewer.h"
#include "treeviewer.h"
#include "chatwidget.h"
#include "exportutils.h"
#include "styles.h"
#include "toast.h"
#include "database.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QMimeData>
#include <QFileInfo>
#include <QSettings>
#include <QToolBar>
#include <QAction>
#include <QMenu>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPrinter>
#include <QTextDocument>
#include <QPixmap>
#include <QPainter>
#include <QPageSize>
#include <QPageLayout>


DropZone::DropZone(QWidget* p) : QLabel(p) {
    setAcceptDrops(true); setAlignment(Qt::AlignCenter); setMinimumHeight(110);
    setText("📄  Glissez un PDF ici\nou cliquez pour parcourir");
    setObjectName("dropZone"); setCursor(Qt::PointingHandCursor);
}
void DropZone::dragEnterEvent(QDragEnterEvent* e) {
    if (e->mimeData()->hasUrls() &&
        e->mimeData()->urls().first().toLocalFile().endsWith(".pdf", Qt::CaseInsensitive))
        e->acceptProposedAction();
}
void DropZone::dropEvent(QDropEvent* e) {
    if (e->mimeData()->hasUrls())
        emit fileDropped(e->mimeData()->urls().first().toLocalFile());
}
void DropZone::mousePressEvent(QMouseEvent*) {
    QString p = QFileDialog::getOpenFileName(this, "Ouvrir PDF", "", "PDF (*.pdf)");
    if (!p.isEmpty()) emit fileDropped(p);
}


MainWindow::MainWindow(const User& user, QWidget* parent)
    : QMainWindow(parent), m_user(user), m_api(new ApiHandler(this))
{
    setWindowTitle("StudyAI — " + user.username);
    setMinimumSize(900, 680); resize(960, 760);
    m_darkTheme = (user.theme != "light");
    m_api->setApiKey(QSettings().value("apiKey").toString());
    m_api->setLanguage(user.language.isEmpty() ? "fr" : user.language);
    buildUi();
    applyTheme(m_darkTheme);
    int langIdx = (user.language=="en") ? 1 : (user.language=="ar") ? 2 : 0;
    m_langCombo->setCurrentIndex(langIdx);
    connect(m_api, &ApiHandler::responseReady,   this, &MainWindow::onResponseReady);
    connect(m_api, &ApiHandler::errorOccurred,   this, &MainWindow::onError);
    connect(m_api, &ApiHandler::progressChanged, m_progress, &QProgressBar::setValue);
}

void MainWindow::buildUi() {
    QToolBar* tb = addToolBar("Main");
    tb->setMovable(false); tb->setObjectName("mainToolbar");

    m_userLabel = new QLabel("👤 " + m_user.username);
    m_userLabel->setStyleSheet("color:#6b8cf7;font-weight:600;padding:0 8px;");
    tb->addWidget(m_userLabel);

    QWidget* sp = new QWidget;
    sp->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(sp);

    m_langCombo = new QComboBox; m_langCombo->setObjectName("langCombo");
    m_langCombo->addItems({"🇫🇷 Français", "🇬🇧 English", "🇲🇦 العربية"});
    m_langCombo->setFixedWidth(130);
    connect(m_langCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLanguageChanged);
    tb->addWidget(m_langCombo);

    m_themeBtn = new QPushButton("☀️"); m_themeBtn->setObjectName("tbBtn");
    m_themeBtn->setFixedSize(34, 34);
    connect(m_themeBtn, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    tb->addWidget(m_themeBtn);

    tb->addAction("📚 Historique",  this, &MainWindow::openHistory);
    tb->addAction("📂 Hors ligne",  this, &MainWindow::openOffline);
    tb->addAction("👤 Profil",      this, &MainWindow::openProfile);
    tb->addAction("🔓 Déconnexion", this, &MainWindow::onLogout);

    m_pages = new QStackedWidget(this);
    setCentralWidget(m_pages);

    m_homePage = new QWidget;
    buildHomePage();
    m_pages->addWidget(m_homePage);
}

void MainWindow::buildHomePage() {
    QVBoxLayout* root = new QVBoxLayout(m_homePage);
    root->setContentsMargins(32, 20, 32, 20); root->setSpacing(16);

    QLabel* title = new QLabel("Bienvenue 👋 Chez StudyAI"); title->setObjectName("title");
    QLabel* sub   = new QLabel("Transformez vos documents en outils d'apprentissage");
    sub->setObjectName("subtitle");
    root->addWidget(title); root->addWidget(sub);

    m_inputTabs = new QTabWidget;

    QWidget* pdfTab = new QWidget;
    QVBoxLayout* pl = new QVBoxLayout(pdfTab);
    pl->setContentsMargins(0, 8, 0, 0); pl->setSpacing(8);
    m_dropZone = new DropZone(pdfTab);
    connect(m_dropZone, &DropZone::fileDropped, this, &MainWindow::onFileLoaded);
    QHBoxLayout* fr = new QHBoxLayout;
    m_fileLabel = new QLabel("Aucun fichier"); m_fileLabel->setObjectName("info");
    m_clearBtn  = new QPushButton("✕ Retirer"); m_clearBtn->setObjectName("danger");
    m_clearBtn->setFixedHeight(28); m_clearBtn->setVisible(false);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::clearPdf);
    fr->addWidget(m_fileLabel); fr->addStretch(); fr->addWidget(m_clearBtn);
    pl->addWidget(m_dropZone); pl->addLayout(fr);
    m_inputTabs->addTab(pdfTab, "📄  Fichier PDF");

    QWidget* textTab = new QWidget;
    QVBoxLayout* tl = new QVBoxLayout(textTab);
    tl->setContentsMargins(0, 8, 0, 0); tl->setSpacing(6);
    QLabel* th = new QLabel("Collez ou tapez votre texte :"); th->setObjectName("info");
    m_textEdit = new QTextEdit;
    m_textEdit->setPlaceholderText("Collez votre cours ou texte ici...");
    m_textEdit->setMinimumHeight(120);
    connect(m_textEdit, &QTextEdit::textChanged, this, [this]() {
        bool hasContent = !m_textEdit->toPlainText().trimmed().isEmpty() || !m_pdfData.isEmpty();
        m_analyzeBtn->setEnabled(!m_busy && hasContent);
        m_chatBtn->setEnabled(!m_busy && hasContent);
    });
    tl->addWidget(th); tl->addWidget(m_textEdit);
    m_inputTabs->addTab(textTab, "✏️  Saisie manuelle");

    root->addWidget(m_inputTabs);

    QGroupBox* featBox = new QGroupBox("Fonctionnalité");
    featBox->setObjectName("featBox");
    QGridLayout* grid = new QGridLayout(featBox); grid->setSpacing(10);
    struct F { QString icon, label; FeatureType t; };
    QVector<F> feats = {
        {"📋","Résumé",      FeatureType::Resume},
        {"❓","QCM",         FeatureType::QCM},
        {"⏱","Examen",      FeatureType::ExamChrono},
        {"🃏","Flashcards",  FeatureType::Flashcards},
        {"🎯","Points Clés", FeatureType::PointsCles},
        {"📖","Glossaire",   FeatureType::Glossaire},
        {"🌳","Arbre Concepts", FeatureType::ConceptTree}
    };
    m_featureGroup = new QButtonGroup(this); m_featureGroup->setExclusive(true);
    for (int i = 0; i < feats.size(); ++i) {
        QPushButton* btn = new QPushButton(feats[i].icon + "  " + feats[i].label);
        btn->setCheckable(true); btn->setObjectName("featureBtn");
        btn->setProperty("featureType", (int)feats[i].t);
        m_featureGroup->addButton(btn, i);
        grid->addWidget(btn, i / 4, i % 4);
    }
    static_cast<QPushButton*>(m_featureGroup->button(0))->setChecked(true);
    root->addWidget(featBox);

    QHBoxLayout* diffRow = new QHBoxLayout;
    m_difficultyLabel = new QLabel("Niveau de difficulté :");
    m_difficultyLabel->setObjectName("info");
    m_difficultyCombo = new QComboBox;
    m_difficultyCombo->addItems({"😊 Facile", "📚 Moyen", "🔥 Difficile"});
    m_difficultyCombo->setCurrentIndex(1); m_difficultyCombo->setFixedWidth(140);
    m_difficultyLabel->setVisible(false); m_difficultyCombo->setVisible(false);
    diffRow->addWidget(m_difficultyLabel); diffRow->addWidget(m_difficultyCombo);
    diffRow->addStretch();
    root->addLayout(diffRow);

    QHBoxLayout* paramRow = new QHBoxLayout;
    m_paramLabel = new QLabel("Nb questions :"); m_paramLabel->setObjectName("info");
    m_paramSpin  = new QSpinBox; m_paramSpin->setRange(5, 50); m_paramSpin->setValue(10);
    m_chatBtn    = new QPushButton("💬 Discuter"); m_chatBtn->setObjectName("secondary");
    m_chatBtn->setEnabled(false);
    connect(m_chatBtn, &QPushButton::clicked, this, &MainWindow::openChat);
    paramRow->addWidget(m_paramLabel); paramRow->addWidget(m_paramSpin);
    paramRow->addStretch(); paramRow->addWidget(m_chatBtn);
    root->addLayout(paramRow);

    connect(m_featureGroup, &QButtonGroup::idToggled, this, [this](int, bool checked) {
        if (!checked) return;
        FeatureType f = selectedFeature();
        bool showParam = (f==FeatureType::QCM||f==FeatureType::ExamChrono||f==FeatureType::Flashcards);
        m_paramLabel->setVisible(showParam); m_paramSpin->setVisible(showParam);
        bool showDiff = (f == FeatureType::QCM);
        m_difficultyLabel->setVisible(showDiff); m_difficultyCombo->setVisible(showDiff);
        if (f==FeatureType::ExamChrono) {
            m_paramLabel->setText("Durée (min) :"); m_paramSpin->setRange(15,180); m_paramSpin->setValue(30);
        } else if (f==FeatureType::Flashcards) {
            m_paramLabel->setText("Nb cartes :"); m_paramSpin->setRange(5,40); m_paramSpin->setValue(20);
        } else {
            m_paramLabel->setText("Nb questions :"); m_paramSpin->setRange(5,50); m_paramSpin->setValue(10);
        }
    });

    m_analyzeBtn = new QPushButton("✨  Analyser");
    m_analyzeBtn->setObjectName("primary"); m_analyzeBtn->setEnabled(false);
    m_analyzeBtn->setFixedHeight(52);
    connect(m_analyzeBtn, &QPushButton::clicked, this, &MainWindow::onAnalyze);
    root->addWidget(m_analyzeBtn);

    m_progress = new QProgressBar; m_progress->setRange(0,100);
    m_progress->setValue(0); m_progress->setVisible(false);
    root->addWidget(m_progress);

    m_statusLabel = new QLabel("Prêt."); m_statusLabel->setObjectName("info");
    root->addWidget(m_statusLabel);
}

QPushButton* MainWindow::buildExportMenuButton(const QString& label) {
    QPushButton* btn = new QPushButton(label);
    btn->setObjectName("secondary");
    connect(btn, &QPushButton::clicked, this, &MainWindow::exportCurrentPdf);
    return btn;
}

void MainWindow::showResultPage(QWidget* resultWidget, const QString& title, bool showExport) {
    if (m_pages->count() > 1) {
        QWidget* old = m_pages->widget(1);
        m_pages->removeWidget(old);
        if (m_chatWidget) m_chatWidget->setParent(this);
        old->deleteLater();
        m_currentResult = nullptr;
    }

    QWidget* page = new QWidget;
    QVBoxLayout* l = new QVBoxLayout(page);
    l->setContentsMargins(0,0,0,0); l->setSpacing(0);

    QWidget* header = new QWidget; header->setFixedHeight(52);
    header->setObjectName("resultHeader");
    QHBoxLayout* hl = new QHBoxLayout(header);
    hl->setContentsMargins(16,0,16,0);

    QPushButton* backBtn = new QPushButton("← Retour");
    backBtn->setObjectName("backBtn"); backBtn->setFixedHeight(36);
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, &MainWindow::goHome);

    QLabel* titleLabel = new QLabel(title);
    titleLabel->setObjectName("resultHeaderTitle");

    hl->addWidget(backBtn); hl->addSpacing(16); hl->addWidget(titleLabel);
    hl->addStretch();

    if (showExport) {
        QPushButton* exportBtn = buildExportMenuButton("📄 Exporter PDF");
        exportBtn->setFixedHeight(36);
        hl->addWidget(exportBtn);
    }

    l->addWidget(header);
    QFrame* sep = new QFrame; sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("color:#2a2e3d;"); l->addWidget(sep);

    resultWidget->setParent(page);
    l->addWidget(resultWidget, 1);

    m_currentResult = page;
    m_pages->addWidget(page);
    m_pages->setCurrentIndex(1);
}

void MainWindow::goHome() { m_pages->setCurrentIndex(0); }

void MainWindow::applyTheme(bool dark) {
    m_darkTheme = dark;
    m_themeBtn->setText(dark ? "☀️" : "🌙");
    qApp->setStyle("Fusion");
    QString extra = dark ? R"(
        QPushButton#backBtn{background:#1a1e2c;border:1px solid #2a2e3d;color:#a0a8c0;border-radius:8px;padding:6px 16px;}
        QPushButton#backBtn:hover{background:#2a2e3d;color:#fff;border-color:#4f6ef7;}
        QWidget#resultHeader{background:#141720;border-bottom:1px solid #2a2e3d;}
        QLabel#resultHeaderTitle{font-size:16px;font-weight:700;color:#fff;}
        QPushButton#tbBtn{background:#1a1e2c;border:1px solid #2a2e3d;color:#a0a8c0;border-radius:6px;padding:4px 10px;}
        QPushButton#tbBtn:hover{border-color:#4f6ef7;color:#fff;}
        QLabel#dropZone{border:2px dashed #2a2e3d;border-radius:12px;background:#141720;color:#6b7280;font-size:14px;padding:16px;}
        QLabel#dropZone:hover{border-color:#4f6ef7;color:#a0a8c0;}
    )" : R"(
        QPushButton#backBtn{background:#fff;border:1px solid #ddd;color:#555;border-radius:8px;padding:6px 16px;}
        QPushButton#backBtn:hover{background:#f0f0f0;color:#4f6ef7;border-color:#4f6ef7;}
        QWidget#resultHeader{background:#fff;border-bottom:1px solid #e0e0e0;}
        QLabel#resultHeaderTitle{font-size:16px;font-weight:700;color:#1a1a2e;}
        QPushButton#tbBtn{background:#fff;border:1px solid #ddd;color:#555;border-radius:6px;padding:4px 10px;}
        QPushButton#tbBtn:hover{border-color:#4f6ef7;color:#4f6ef7;}
        QLabel#dropZone{border:2px dashed #ddd;border-radius:12px;background:#fafafa;color:#aaa;font-size:14px;padding:16px;}
        QLabel#dropZone:hover{border-color:#4f6ef7;color:#4f6ef7;}
    )";
    setStyleSheet((dark ? AppStyles::dark() : AppStyles::light()) + extra);
}

void MainWindow::toggleTheme()       { applyTheme(!m_darkTheme); persistSettings(); }
void MainWindow::onLanguageChanged(int idx) {
    QString lang = (idx==1)?"en":(idx==2)?"ar":"fr";
    m_api->setLanguage(lang); m_user.language=lang; persistSettings();
}
void MainWindow::persistSettings() {
    m_user.theme = m_darkTheme?"dark":"light";
    Database::instance().updateSettings(m_user.id, m_user.theme, m_user.language);
}

void MainWindow::closeEvent(QCloseEvent* e) {
    if (m_busy) {
        auto r = QMessageBox::question(this,"Génération en cours",
                                       "Analyse en cours. Quitter quand même ?", QMessageBox::Yes|QMessageBox::No);
        if (r==QMessageBox::No) { e->ignore(); return; }
    }
    e->accept();
}

void MainWindow::onFileLoaded(const QString& path) {
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) {
        QMessageBox::warning(this,"","Sélectionnez un PDF."); return;
    }
    QFile f(path); if (!f.open(QIODevice::ReadOnly)) return;
    m_pdfData=f.readAll(); f.close();
    m_pdfName=QFileInfo(path).fileName();
    m_dropZone->setText("✅  "+m_pdfName+"\n("+QString::number(m_pdfData.size()/1024)+" Ko)");
    m_fileLabel->setText("📄 "+m_pdfName);
    m_clearBtn->setVisible(true); m_analyzeBtn->setEnabled(true); m_chatBtn->setEnabled(true);
}

void MainWindow::clearPdf() {
    m_pdfData.clear(); m_pdfName.clear();
    m_dropZone->setText("📄  Glissez un PDF ici\nou cliquez pour parcourir");
    m_fileLabel->setText("Aucun fichier"); m_clearBtn->setVisible(false);
    bool hasText = !m_textEdit->toPlainText().trimmed().isEmpty();
    m_analyzeBtn->setEnabled(hasText); m_chatBtn->setEnabled(hasText);
}

void MainWindow::onAnalyze() {
    if (m_api->apiKey().isEmpty()) { Toast::show(this, "⚠ Ajoute ta clé API Groq dans ton profil.", Toast::Warning); openProfile(); return; }
    QByteArray data;
    if (m_inputTabs->currentIndex()==0) {
        if (m_pdfData.isEmpty()) { QMessageBox::warning(this,"","Chargez un PDF."); return; }
        data = m_pdfData;
    } else {
        QString txt = m_textEdit->toPlainText().trimmed();
        if (txt.isEmpty()) { QMessageBox::warning(this,"","Entrez du texte."); return; }
        data = txt.toUtf8();
    }
    setUiBusy(true);
    m_statusLabel->setText("Analyse en cours…"); m_progress->setValue(0);
    FeatureType f = selectedFeature();
    int spinVal = m_paramSpin->value();
    QStringList diffs = {"facile","moyen","difficile"};
    QString difficulty = diffs.value(m_difficultyCombo->currentIndex(), "moyen");
    m_api->sendRequest(data, m_pdfName, f,
                       (f==FeatureType::ExamChrono) ? 10      : spinVal,
                       (f==FeatureType::ExamChrono) ? spinVal : 30,
                       difficulty);
}

void MainWindow::onResponseReady(FeatureType feature, const QString& json) {
    setUiBusy(false);
    m_statusLabel->setText("Analyse terminée ✓");
    m_lastResult=json; m_lastFeature=feature;
    Toast::show(this, "✅ Analyse terminée !", Toast::Success);

    QString inputPreview = (m_inputTabs->currentIndex()==0)
                               ? m_pdfName : m_textEdit->toPlainText().left(60).simplified();
    Database::instance().saveHistory(m_user.id, featureName(feature),
                                     generateConvName(feature, inputPreview), inputPreview, json);

    QString clean = json.trimmed();
    if (clean.startsWith("```")) {
        int nl = clean.indexOf('\n');
        if (nl!=-1) clean = clean.mid(nl+1);
        if (clean.endsWith("```")) clean.chop(3);
        clean = clean.trimmed();
    }
    QJsonDocument doc = QJsonDocument::fromJson(clean.toUtf8());
    if (doc.isNull()) {
        QMessageBox::warning(this,"Erreur","Réponse invalide:\n"+clean.left(300)); return;
    }
    QJsonObject obj = doc.object();
    QString title = featureName(feature) + " — " + obj["titre"].toString();

    QWidget* resultWidget = nullptr;
    switch(feature) {
    case FeatureType::QCM:         resultWidget = new QcmWidget(obj, m_darkTheme, nullptr);        break;
    case FeatureType::ExamChrono:  resultWidget = new ExamWidget(obj, m_darkTheme, nullptr);       break;
    case FeatureType::Flashcards:  resultWidget = new FlashcardWidget(obj, m_darkTheme, nullptr);  break;
    case FeatureType::ConceptTree: resultWidget = new TreeViewer(obj, m_darkTheme, nullptr);       break;
    default:                       resultWidget = new ResultDialog(feature, obj, m_darkTheme, nullptr); break;
    }

    if (resultWidget) {
        resultWidget->setWindowFlags(Qt::Widget);
        showResultPage(resultWidget, title);
    }
}

void MainWindow::onError(const QString& msg) {
    setUiBusy(false); m_statusLabel->setText("Erreur.");
    QMessageBox::critical(this, "Erreur API", msg);
}

void MainWindow::openHistory() {
    auto* hw = new HistoryWidget(m_user.id, m_darkTheme, this);
    hw->setAttribute(Qt::WA_DeleteOnClose);
    connect(hw, &HistoryWidget::restoreRequested, this,
            [this](const QString& featureLabel, const QString& result) {

                for (int i = (int)FeatureType::Resume; i <= (int)FeatureType::ConceptTree; ++i) {
                    if (featureName((FeatureType)i) == featureLabel) { ft = (FeatureType)i; break; }
                }

                onResponseReady(ft, result);
            });
    hw->show();
}

void MainWindow::openOffline() {
    auto* ov = new OfflineViewer(m_user.id, m_darkTheme, this);
    ov->setAttribute(Qt::WA_DeleteOnClose); ov->show();
}

void MainWindow::openProfile() {
    ProfileDialog dlg(m_user, m_darkTheme, this);
    connect(&dlg, &ProfileDialog::profileUpdated, this,
            [this](const QString& name, const QString& email) {
                m_user.username=name; m_user.email=email;
                m_userLabel->setText("👤 "+name);
                setWindowTitle("StudyAI — "+name);
                Toast::show(this, "✅ Profil mis à jour !", Toast::Success);
            });
    connect(&dlg, &ProfileDialog::accountDeleted, this, [this]{ emit logoutRequested(); });
    connect(&dlg, &ProfileDialog::apiKeyUpdated, this,
            [this](const QString& key) { m_api->setApiKey(key); });
    dlg.exec();
}

void MainWindow::onLogout() {
    if (m_busy) { QMessageBox::warning(this,"","Attendez la fin de l'analyse."); return; }
    auto r = QMessageBox::question(this,"Déconnexion","Voulez-vous vous déconnecter ?",
                                   QMessageBox::Yes|QMessageBox::No);
    if (r==QMessageBox::Yes) { emit logoutRequested(); }
}

void MainWindow::exportCurrentPdf() {
    if (m_lastResult.isEmpty()) { QMessageBox::information(this,"","Aucun résultat à exporter."); return; }
    QString filePath = QFileDialog::getSaveFileName(this, "Export PDF", "", "PDF (*.pdf)");
    if (filePath.isEmpty()) return;
    if (!filePath.endsWith(".pdf")) filePath+=".pdf";

    // ── Arbre des concepts : capturer uniquement le TreeCanvas ──
    if (m_lastFeature == FeatureType::ConceptTree && m_pages->count() > 1) {
        QWidget* resultPage = m_pages->widget(1);
        TreeViewer* tv = resultPage->findChild<TreeViewer*>();
        QPixmap pixmap;
        if (tv && tv->canvas()) {
            QSize sz = tv->canvas()->sizeHint();
            if (sz.isEmpty() || sz.width() < 100) sz = QSize(1400, 900);
            pixmap = QPixmap(sz);
            pixmap.fill(Qt::white);
            QPainter p(&pixmap);
            p.setRenderHint(QPainter::Antialiasing);
            tv->canvas()->render(&p);
            p.end();
        } else {
            pixmap = resultPage->grab();
        }

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(filePath);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageOrientation(QPageLayout::Landscape);

        QPainter painter(&printer);
        QRect rect = painter.viewport();
        QSize size = pixmap.size();
        size.scale(rect.size(), Qt::KeepAspectRatio);
        painter.setViewport(rect.x(), rect.y(), size.width(), size.height());
        painter.setWindow(pixmap.rect());
        painter.drawPixmap(0, 0, pixmap);
        painter.end();

        Toast::show(this, "📄 PDF exporté : "+QFileInfo(filePath).fileName(), Toast::Success);
        return;
    }


    QJsonObject obj = ExportUtils::parseResult(m_lastResult);
    QVector<ExportBlock> blocks = ExportUtils::buildBlocks(obj);
    QString docTitle = featureName(m_lastFeature) + (obj["titre"].toString().isEmpty() ? "" : " — " + obj["titre"].toString());
    QString html = ExportUtils::toHtml(blocks, docTitle);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(filePath);
    QTextDocument doc; doc.setHtml(html);
    doc.print(&printer);
    Toast::show(this, "📄 PDF exporté : "+QFileInfo(filePath).fileName(), Toast::Success);
}

bool MainWindow::hasDocumentLoaded() const {
    return !m_pdfData.isEmpty() || !m_textEdit->toPlainText().trimmed().isEmpty();
}

void MainWindow::openChat() {
    if (!hasDocumentLoaded()) {
        QMessageBox::warning(this,"","Chargez un PDF ou saisissez du texte avant de discuter.");
        return;
    }
    if (m_api->apiKey().isEmpty()) { Toast::show(this, "⚠ Ajoute ta clé API Groq dans ton profil.", Toast::Warning); openProfile(); return; }

    QByteArray data;
    QString label;
    if (m_inputTabs->currentIndex()==0) { data = m_pdfData; label = m_pdfName; }
    else { data = m_textEdit->toPlainText().trimmed().toUtf8(); label = "Texte saisi"; }

    if (m_chatWidget && m_chatContextLabel == label) {
        showResultPage(m_chatWidget, "💬 Discuter — " + label, /*showExport=*/false);
        return;
    }

    setCursor(Qt::WaitCursor);
    QString docText = ApiHandler::extractText(data);
    setCursor(Qt::ArrowCursor);

    if (docText.trimmed().isEmpty()) {
        QMessageBox::warning(this,"","Impossible d'extraire le contenu du document.");
        return;
    }

    if (m_chatWidget) { m_chatWidget->deleteLater(); m_chatWidget = nullptr; }
    m_chatWidget = new ChatWidget(m_api, docText, label, m_darkTheme, this);
    m_chatContextLabel = label;
    m_chatWidget->setWindowFlags(Qt::Widget);
    showResultPage(m_chatWidget, "💬 Discuter — " + label, /*showExport=*/false);
}

void MainWindow::setUiBusy(bool busy) {
    m_busy = busy;
    bool hasDoc = !m_pdfData.isEmpty() || !m_textEdit->toPlainText().isEmpty();
    m_analyzeBtn->setEnabled(!busy && hasDoc);
    m_chatBtn->setEnabled(!busy && hasDoc);
    m_progress->setVisible(busy);
    for (auto* b : m_featureGroup->buttons()) b->setEnabled(!busy);
    m_paramSpin->setEnabled(!busy);
}

FeatureType MainWindow::selectedFeature() const {
    for (auto* b : m_featureGroup->buttons())
        if (static_cast<QPushButton*>(b)->isChecked())
            return static_cast<FeatureType>(b->property("featureType").toInt());
    return FeatureType::Resume;
}

QString MainWindow::featureName(FeatureType f) const {
    switch(f) {
    case FeatureType::Resume:      return "Résumé";
    case FeatureType::QCM:         return "QCM";
    case FeatureType::ExamChrono:  return "Examen Chronométré";
    case FeatureType::Flashcards:  return "Flashcards";
    case FeatureType::PointsCles:  return "Points Clés";
    case FeatureType::Glossaire:   return "Glossaire";
    case FeatureType::ConceptTree: return "Arbre des Concepts";
    }
    return "";
}

QString MainWindow::generateConvName(FeatureType f, const QString& input) const {
    QString p = input.left(40).simplified();
    if (input.length()>40) p += "…";
    return featureName(f) + " — " + p;
}
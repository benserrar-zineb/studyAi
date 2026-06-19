#include "loginwindow.h"
#include "styles.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QRegularExpression>
#include <QCheckBox>
#include <QSvgRenderer>
#include <QPixmap>
#include <QPainter>
#include <QIcon>
#include <QAction>
#include <QGraphicsDropShadowEffect>
#include "toast.h"

static QIcon svgIcon(const QByteArray& svgData, int size = 18) {
    QSvgRenderer renderer(svgData);
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter);
    return QIcon(pix);
}

LoginWindow::LoginWindow(QWidget* parent) : QWidget(parent) {
    setWindowTitle("StudyAI");
    setMinimumSize(480, 600);
    resize(520, 640);
    setStyleSheet(AppStyles::light() + R"(
        QWidget#bg { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #731e83, stop:1 #1e40af); }
        QWidget#card {
            background: #ffffff;
            border: none;
            border-radius: 20px;
        }
        QLabel { background: transparent; }
        QLabel#logoBox {
            background: #eef1ff;
            border-radius: 16px;
            font-size: 26px;
        }
        QLabel#versionBadge {
            background: #eef1ff;
            color: #4f6ef7;
            border-radius: 12px;
            font-size: 12px;
            font-weight: 600;
            padding: 4px 14px;
        }
        QLabel#appTitle {
            font-size: 28px;
            font-weight: 800;
            color: #1a1a2e;
        }
        QLabel#appTagline {
            font-size: 13px;
            color: #8a8fa3;
        }
        QLabel#formTitle {
            font-size: 20px;
            font-weight: 700;
            color: #1a1a2e;
        }
        QLabel#formLabel {
            font-size: 13px;
            font-weight: 600;
            color: #374151;
        }
        QLineEdit {
            background: #f3f4f6;
            border: 1px solid #e5e7eb;
            border-radius: 10px;
            color: #1a1a2e;
            font-size: 14px;
            padding: 13px 16px;
        }
        QLineEdit:focus { border-color: #4f6ef7; background: #ffffff; }
        QCheckBox#remember {
            color: #4b5563;
            font-size: 13px;
            spacing: 8px;
        }
        QCheckBox#remember::indicator {
            width: 16px; height: 16px;
            border: 1px solid #d1d5db;
            border-radius: 4px;
            background: #ffffff;
        }
        QCheckBox#remember::indicator:checked {
            background: #4f6ef7;
            border-color: #4f6ef7;
        }
        QPushButton#primary {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #731e83, stop:1 #1e40af);
            border: none; border-radius: 10px; color: #fff;
            font-size: 15px; font-weight: 700; padding: 14px;
        }
        QPushButton#primary:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #5e1869, stop:1 #1a3a9e);
        }
        QPushButton#link {
            background: transparent; border: none;
            color: #4f6ef7; font-size: 13px;
        }
        QPushButton#link:hover { color: #3a5ae0; }
        QLabel#error   { color: #e05252; font-size: 12px; background: transparent; padding: 0; }
        QLabel#success { color: #1d9e75; font-size: 12px; background: transparent; padding: 0; }
        QProgressBar {
            background: #e5e7eb; border: none;
            border-radius: 3px; height: 5px;
        }
    )");

    QWidget* bg = new QWidget(this);
    bg->setObjectName("bg");
    QVBoxLayout* rootL = new QVBoxLayout(this);
    rootL->setContentsMargins(0,0,0,0);
    rootL->addWidget(bg);

    QVBoxLayout* bgL = new QVBoxLayout(bg);
    bgL->setAlignment(Qt::AlignCenter);

    m_stack = new QStackedWidget(bg);
    m_stack->setFixedWidth(420);
    bgL->addWidget(m_stack, 0, Qt::AlignCenter);

    m_stack->addWidget(buildLoginPage());
    m_stack->addWidget(buildRegisterPage());
    m_stack->setCurrentIndex(0);
}

QWidget* LoginWindow::buildLoginPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* l = new QVBoxLayout(page);
    l->setContentsMargins(0,0,0,0); l->setSpacing(0);
    l->setAlignment(Qt::AlignCenter);


    QWidget* card = new QWidget; card->setObjectName("card");
    QVBoxLayout* cl = new QVBoxLayout(card);
    cl->setContentsMargins(40,40,40,40); cl->setSpacing(0);
    cl->setAlignment(Qt::AlignHCenter);

    auto* cardShadow = new QGraphicsDropShadowEffect(card);
    cardShadow->setBlurRadius(40);
    cardShadow->setOffset(0, 10);
    cardShadow->setColor(QColor(20, 24, 50, 60));
    card->setGraphicsEffect(cardShadow);


    static const char* kLogoSvg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' "
        "stroke='#4f6ef7' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'>"
        "<circle cx='7' cy='7' r='2'/>"
        "<circle cx='17' cy='7' r='2'/>"
        "<circle cx='12' cy='14' r='2'/>"
        "<circle cx='7' cy='18' r='1.5'/>"
        "<circle cx='17' cy='18' r='1.5'/>"
        "<line x1='8.4' y1='8.4' x2='10.6' y2='12.6'/>"
        "<line x1='15.6' y1='8.4' x2='13.4' y2='12.6'/>"
        "<line x1='7' y1='9' x2='7' y2='16.5'/>"
        "<line x1='17' y1='9' x2='17' y2='16.5'/>"
        "<line x1='10.7' y1='15.2' x2='8.3' y2='17'/>"
        "<line x1='13.3' y1='15.2' x2='15.7' y2='17'/>"
        "</svg>";

    QByteArray svgData(kLogoSvg);
    QSvgRenderer iconRenderer(svgData);
    QPixmap iconPix(32, 32);
    iconPix.fill(Qt::transparent);
    {
        QPainter iconPainter(&iconPix);
        iconPainter.setRenderHint(QPainter::Antialiasing);
        iconRenderer.render(&iconPainter);
    }

    QLabel* logoBox = new QLabel;
    logoBox->setObjectName("logoBox");
    logoBox->setFixedSize(64, 64);
    logoBox->setAlignment(Qt::AlignCenter);
    logoBox->setPixmap(iconPix);
    cl->addWidget(logoBox, 0, Qt::AlignHCenter);
    cl->addSpacing(14);


    QLabel* version = new QLabel("Version 2.0");
    version->setObjectName("versionBadge");
    version->setAlignment(Qt::AlignCenter);
    version->setFixedHeight(24);
    cl->addWidget(version, 0, Qt::AlignHCenter);
    cl->addSpacing(16);


    QLabel* logo = new QLabel;
    logo->setObjectName("appTitle");
    logo->setTextFormat(Qt::RichText);
    logo->setAlignment(Qt::AlignCenter);
    logo->setText("Study<span style='color:#4f6ef7'>AI</span>");
    cl->addWidget(logo);
    cl->addSpacing(8);

    QLabel* tagline = new QLabel("Votre assistant d'apprentissage intelligent");
    tagline->setObjectName("appTagline");
    tagline->setAlignment(Qt::AlignCenter);
    cl->addWidget(tagline);
    cl->addSpacing(28);

    QLabel* emailLabel = new QLabel("Adresse e-mail");
    emailLabel->setObjectName("formLabel");
    cl->addWidget(emailLabel);
    cl->addSpacing(6);

    m_loginEmail = new QLineEdit; m_loginEmail->setPlaceholderText("test@gmail.com");
    m_loginEmail->setFixedHeight(48);
    static const char* kMailSvg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' "
        "stroke='#9ca3af' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'>"
        "<rect x='3' y='5' width='18' height='14' rx='2'/>"
        "<path d='M3 7l9 6 9-6'/>"
        "</svg>";
    m_loginEmail->addAction(svgIcon(kMailSvg), QLineEdit::LeadingPosition);
    cl->addWidget(m_loginEmail);
    cl->addSpacing(18);

    QLabel* passLabel = new QLabel("Mot de passe");
    passLabel->setObjectName("formLabel");
    cl->addWidget(passLabel);
    cl->addSpacing(6);

    m_loginPass = new QLineEdit; m_loginPass->setPlaceholderText("••••••••");
    m_loginPass->setEchoMode(QLineEdit::Password); m_loginPass->setFixedHeight(48);

    static const char* kLockSvg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' "
        "stroke='#9ca3af' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'>"
        "<rect x='5' y='11' width='14' height='9' rx='2'/>"
        "<path d='M8 11V8a4 4 0 0 1 8 0v3'/>"
        "</svg>";
    static const char* kEyeSvg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' "
        "stroke='#9ca3af' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'>"
        "<path d='M1 12s4-7 11-7 11 7 11 7-4 7-11 7-11-7-11-7z'/>"
        "<circle cx='12' cy='12' r='3'/>"
        "</svg>";
    static const char* kEyeOffSvg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' "
        "stroke='#9ca3af' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round'>"
        "<path d='M1 12s4-7 11-7 11 7 11 7-4 7-11 7-11-7-11-7z'/>"
        "<circle cx='12' cy='12' r='3'/>"
        "<line x1='3' y1='3' x2='21' y2='21'/>"
        "</svg>";

    m_loginPass->addAction(svgIcon(kLockSvg), QLineEdit::LeadingPosition);
    QAction* toggleAction = m_loginPass->addAction(svgIcon(kEyeSvg), QLineEdit::TrailingPosition);
    toggleAction->setToolTip("Afficher le mot de passe");
    connect(toggleAction, &QAction::triggered, this, [this, toggleAction, kEyeSvg, kEyeOffSvg]() {
        bool nowVisible = m_loginPass->echoMode() == QLineEdit::Password;
        m_loginPass->setEchoMode(nowVisible ? QLineEdit::Normal : QLineEdit::Password);
        toggleAction->setIcon(svgIcon(nowVisible ? kEyeOffSvg : kEyeSvg));
        toggleAction->setToolTip(nowVisible ? "Masquer le mot de passe" : "Afficher le mot de passe");
    });

    cl->addWidget(m_loginPass);
    cl->addSpacing(14);

    QHBoxLayout* optionsRow = new QHBoxLayout;
    QCheckBox* remember = new QCheckBox("Se souvenir de moi");
    remember->setObjectName("remember");
    remember->setCursor(Qt::PointingHandCursor);
    remember->setChecked(true);
    optionsRow->addWidget(remember);
    optionsRow->addStretch();
    cl->addLayout(optionsRow);
    cl->addSpacing(20);

    m_loginError = new QLabel; m_loginError->setObjectName("error");
    m_loginError->setAlignment(Qt::AlignCenter); m_loginError->setWordWrap(true);
    cl->addWidget(m_loginError);
    cl->addSpacing(12);

    QPushButton* btnLogin = new QPushButton("Se connecter →");
    btnLogin->setObjectName("primary"); btnLogin->setFixedHeight(50);
    btnLogin->setCursor(Qt::PointingHandCursor);
    cl->addWidget(btnLogin);
    cl->addSpacing(20);

    QHBoxLayout* switchRow = new QHBoxLayout;
    QLabel* lbl = new QLabel("Pas encore de compte ?");
    lbl->setStyleSheet("color:#8a8fa3; font-size:13px;");
    QPushButton* btnReg = new QPushButton("Créer un compte");
    btnReg->setObjectName("link"); btnReg->setCursor(Qt::PointingHandCursor);
    switchRow->addStretch();
    switchRow->addWidget(lbl);
    switchRow->addWidget(btnReg);
    switchRow->addStretch();
    cl->addLayout(switchRow);

    connect(btnLogin,    &QPushButton::clicked,     this, &LoginWindow::onLogin);
    connect(m_loginPass, &QLineEdit::returnPressed, this, &LoginWindow::onLogin);
    connect(btnReg,      &QPushButton::clicked,     this, &LoginWindow::showRegister);

    l->addWidget(card);
    return page;
}

QWidget* LoginWindow::buildRegisterPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* l = new QVBoxLayout(page);
    l->setContentsMargins(0,0,0,0); l->setSpacing(0);
    l->setAlignment(Qt::AlignCenter);

    QWidget* card = new QWidget; card->setObjectName("card");
    QVBoxLayout* cl = new QVBoxLayout(card);
    cl->setContentsMargins(40,36,40,36); cl->setSpacing(0);

    QLabel* logo = new QLabel;
    logo->setObjectName("appTitle");
    logo->setTextFormat(Qt::RichText);
    logo->setAlignment(Qt::AlignCenter);
    logo->setText("Study<span style='color:#4f6ef7'>AI</span>");
    cl->addWidget(logo);
    cl->addSpacing(6);

    QLabel* tagline = new QLabel("Votre assistant d'apprentissage intelligent");
    tagline->setObjectName("appTagline");
    tagline->setAlignment(Qt::AlignCenter);
    cl->addWidget(tagline);
    cl->addSpacing(24);

    QLabel* formTitle = new QLabel("Créer un compte");
    formTitle->setObjectName("formTitle");
    formTitle->setAlignment(Qt::AlignCenter);
    cl->addWidget(formTitle);
    cl->addSpacing(20);

    m_regName  = new QLineEdit; m_regName->setPlaceholderText("👤  Nom d'utilisateur"); m_regName->setFixedHeight(48);
    m_regEmail = new QLineEdit; m_regEmail->setPlaceholderText("📧  Email"); m_regEmail->setFixedHeight(48);
    m_regPass  = new QLineEdit; m_regPass->setPlaceholderText("🔒  Mot de passe (min 6 car.)");
    m_regPass->setEchoMode(QLineEdit::Password); m_regPass->setFixedHeight(48);
    m_regPass2 = new QLineEdit; m_regPass2->setPlaceholderText("🔒  Confirmer mot de passe");
    m_regPass2->setEchoMode(QLineEdit::Password); m_regPass2->setFixedHeight(48);

    cl->addWidget(m_regName);  cl->addSpacing(10);
    cl->addWidget(m_regEmail); cl->addSpacing(10);
    cl->addWidget(m_regPass);  cl->addSpacing(6);

    m_strengthBar = new QProgressBar;
    m_strengthBar->setRange(0,4); m_strengthBar->setValue(0);
    m_strengthBar->setFixedHeight(5); m_strengthBar->setTextVisible(false);
    m_strengthLabel = new QLabel("Force : —");
    m_strengthLabel->setStyleSheet("color:#6b7280; font-size:11px;");
    cl->addWidget(m_strengthBar); cl->addSpacing(4);
    cl->addWidget(m_strengthLabel); cl->addSpacing(10);

    cl->addWidget(m_regPass2); cl->addSpacing(8);

    m_regError = new QLabel; m_regError->setObjectName("error");
    m_regError->setAlignment(Qt::AlignCenter); m_regError->setWordWrap(true);
    cl->addWidget(m_regError); cl->addSpacing(14);

    QPushButton* btnReg = new QPushButton("Créer mon compte →");
    btnReg->setObjectName("primary"); btnReg->setFixedHeight(50);
    btnReg->setCursor(Qt::PointingHandCursor);
    cl->addWidget(btnReg); cl->addSpacing(16);

    QFrame* sep = new QFrame; sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("background:#e5e7eb; max-height:1px;");
    cl->addWidget(sep); cl->addSpacing(14);

    QHBoxLayout* switchRow = new QHBoxLayout;
    QLabel* lbl = new QLabel("Déjà un compte ?");
    lbl->setStyleSheet("color:#6b7280; font-size:13px;");
    QPushButton* btnLogin = new QPushButton("Se connecter");
    btnLogin->setObjectName("link"); btnLogin->setCursor(Qt::PointingHandCursor);
    switchRow->addStretch();
    switchRow->addWidget(lbl); switchRow->addWidget(btnLogin);
    switchRow->addStretch();
    cl->addLayout(switchRow);

    connect(m_regPass,  &QLineEdit::textChanged,   this, &LoginWindow::updateStrength);
    connect(btnReg,     &QPushButton::clicked,     this, &LoginWindow::onRegister);
    connect(m_regPass2, &QLineEdit::returnPressed, this, &LoginWindow::onRegister);
    connect(btnLogin,   &QPushButton::clicked,     this, &LoginWindow::showLogin);

    l->addWidget(card);
    return page;
}

void LoginWindow::showLogin()    { m_loginError->clear(); m_stack->setCurrentIndex(0); }
void LoginWindow::showRegister() { m_regError->clear();   m_stack->setCurrentIndex(1); }

bool LoginWindow::isValidEmail(const QString& e) {
    static QRegularExpression re(R"(^[a-zA-Z0-9._%+\-]+@[a-zA-Z0-9.\-]+\.[a-zA-Z]{2,}$)");
    return re.match(e).hasMatch();
}

void LoginWindow::updateStrength(const QString& pass) {
    int score = 0;
    if (pass.length() >= 6)  score++;
    if (pass.length() >= 10) score++;
    if (pass.contains(QRegularExpression("[A-Z]"))) score++;
    if (pass.contains(QRegularExpression("[0-9]"))) score++;
    if (pass.contains(QRegularExpression("[^a-zA-Z0-9]"))) score++;
    score = qMin(score, 4);
    m_strengthBar->setValue(score);
    QString color, label;
    switch(score) {
    case 0: case 1: color="#e05252"; label="Très faible"; break;
    case 2:         color="#e0a052"; label="Faible";      break;
    case 3:         color="#e0d052"; label="Moyen";       break;
    default:        color="#3dba6a"; label="Fort ✓";      break;
    }
    m_strengthBar->setStyleSheet(
        QString("QProgressBar{background:#e5e7eb;border:none;border-radius:3px;}"
                "QProgressBar::chunk{border-radius:3px;background:%1;}").arg(color));
    m_strengthLabel->setText("Force : " + label);
}

void LoginWindow::onLogin() {
    QString email = m_loginEmail->text().trimmed();
    QString pass  = m_loginPass->text();
    if (email.isEmpty() || pass.isEmpty()) {
        m_loginError->setText("Veuillez remplir tous les champs."); return;
    }
    if (!isValidEmail(email)) {
        m_loginError->setText("Format d'email invalide."); return;
    }
    User user;
    if (Database::instance().loginUser(email, pass, user)) {
        emit loginSuccess(user);
    } else {
        m_loginError->setText("Email ou mot de passe incorrect.");
    }
}

void LoginWindow::onRegister() {
    QString name  = m_regName->text().trimmed();
    QString email = m_regEmail->text().trimmed();
    QString pass  = m_regPass->text();
    QString pass2 = m_regPass2->text();
    if (name.isEmpty() || email.isEmpty() || pass.isEmpty()) {
        m_regError->setText("Veuillez remplir tous les champs."); return;
    }
    if (!isValidEmail(email)) {
        m_regError->setText("Format d'email invalide."); return;
    }
    if (pass.length() < 6) {
        m_regError->setText("Mot de passe trop court (min 6 caractères)."); return;
    }
    if (pass != pass2) {
        m_regError->setText("Les mots de passe ne correspondent pas."); return;
    }
    if (!Database::instance().registerUser(name, email, pass)) {
        m_regError->setText("Cet email est déjà utilisé."); return;
    }
    m_regError->setStyleSheet("color:#3dba6a; font-size:13px;");
    m_regError->setText("✅  Compte créé ! Connexion en cours...");
    m_regName->clear(); m_regEmail->clear(); m_regPass->clear(); m_regPass2->clear();
    QTimer::singleShot(1200, this, &LoginWindow::showLogin);
}
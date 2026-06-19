#include "profiledialog.h"
#include "styles.h"
#include "toast.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QRegularExpression>
#include <QMessageBox>
#include <QInputDialog>
#include <QFrame>
#include <QSettings>
#include <QScrollArea>

bool ProfileDialog::isValidEmail(const QString& e) {
    static QRegularExpression re(R"(^[a-zA-Z0-9._%+\-]+@[a-zA-Z0-9.\-]+\.[a-zA-Z]{2,}$)");
    return re.match(e).hasMatch();
}

ProfileDialog::ProfileDialog(const User& user, bool darkTheme, QWidget* parent)
    : QDialog(parent), m_user(user)
{
    setWindowTitle("Mon Profil");
    setMinimumWidth(440); showMaximized();
    setStyleSheet(darkTheme ? AppStyles::dark() : AppStyles::light());


    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0,0,0,0);
    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);

    QWidget* content = new QWidget;
    QVBoxLayout* l = new QVBoxLayout(content);
    l->setContentsMargins(32,28,32,28);
    l->setSpacing(10);
    scroll->setWidget(content);


    QLabel* title = new QLabel("👤  Modifier mon profil");
    title->setStyleSheet(QString("font-size:18px;font-weight:700;color:%1;")
                          .arg(darkTheme ? "#fff" : "#1a1a2e"));
    l->addWidget(title);


    auto addField = [&](const QString& lbl) -> QLineEdit* {
        QLabel* lab = new QLabel(lbl); lab->setObjectName("info");
        QLineEdit* ed = new QLineEdit; ed->setFixedHeight(44);
        l->addWidget(lab); l->addWidget(ed);
        return ed;
    };

    m_name  = addField("Nom d'utilisateur :"); m_name->setText(user.username);
    m_email = addField("Email :"); m_email->setText(user.email);
    m_pass  = addField("Nouveau mot de passe (laisser vide = inchangé) :");
    m_pass->setEchoMode(QLineEdit::Password); m_pass->setPlaceholderText("(optionnel)");
    m_pass2 = addField("Confirmer le mot de passe :");
    m_pass2->setEchoMode(QLineEdit::Password); m_pass2->setPlaceholderText("(optionnel)");

    m_error = new QLabel; m_error->setObjectName("error");
    m_error->setWordWrap(true); m_error->setAlignment(Qt::AlignCenter);
    l->addWidget(m_error);


    QHBoxLayout* btnRow = new QHBoxLayout;
    QPushButton* btnCancel = new QPushButton("Annuler");
    QPushButton* btnSave   = new QPushButton("💾  Enregistrer");
    btnCancel->setObjectName("secondary"); btnCancel->setFixedHeight(44);
    btnSave->setObjectName("primary");     btnSave->setFixedHeight(44);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(btnSave,   &QPushButton::clicked, this, &ProfileDialog::onSave);
    btnRow->addWidget(btnCancel); btnRow->addWidget(btnSave);
    l->addLayout(btnRow);


    l->addSpacing(8);
    QFrame* sep = new QFrame; sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet(QString("background:%1; max-height:1px;").arg(darkTheme ? "#2a2e3d" : "#ddd"));
    l->addWidget(sep);

    QLabel* danger = new QLabel("⚠️  Zone de danger");
    danger->setStyleSheet("color:#e05252; font-size:12px; font-weight:600;");
    l->addWidget(danger);

    QPushButton* btnDelete = new QPushButton("🗑  Supprimer mon compte et toutes mes données (RGPD)");
    btnDelete->setObjectName("danger");
    btnDelete->setFixedHeight(42);
    btnDelete->setCursor(Qt::PointingHandCursor);
    btnDelete->setStyleSheet(
        "QPushButton{background:#1a0808;border:1px solid #e05252;color:#e05252;"
        "border-radius:8px;padding:8px;font-size:13px;}"
        "QPushButton:hover{background:#2a1010;border-color:#ff6060;color:#ff6060;}");
    connect(btnDelete, &QPushButton::clicked, this, &ProfileDialog::onDeleteAccount);
    l->addWidget(btnDelete);

    l->addSpacing(8);
    QPushButton* btnSwitch = new QPushButton("🔄  Changer de compte");
    btnSwitch->setObjectName("secondary");
    btnSwitch->setFixedHeight(42);
    btnSwitch->setCursor(Qt::PointingHandCursor);
    connect(btnSwitch, &QPushButton::clicked, this, [this](){
        auto r = QMessageBox::question(this, "Changer de compte",
            "Voulez-vous vous déconnecter pour changer de compte ?",
            QMessageBox::Yes | QMessageBox::No);
        if (r == QMessageBox::Yes) {
            emit accountDeleted();
            accept();
        }
    });
    l->addWidget(btnSwitch);


    l->addSpacing(8);
    QFrame* sepApi = new QFrame; sepApi->setFrameShape(QFrame::HLine);
    sepApi->setStyleSheet(QString("background:%1; max-height:1px;").arg(darkTheme ? "#2a2e3d" : "#ddd"));
    l->addWidget(sepApi);

    QLabel* apiHdr = new QLabel("🔑 Clé API");
    apiHdr->setStyleSheet(QString("font-size:14px;font-weight:700;color:%1;")
                           .arg(darkTheme ? "#fff" : "#1a1a2e"));
    l->addWidget(apiHdr);

    QLabel* apiInfo = new QLabel("aistudio.google.com -> Get API Key\nColle ta clé ici (AIza...) :");
    apiInfo->setObjectName("info");
    apiInfo->setWordWrap(true);
    l->addWidget(apiInfo);

    m_apiKeyEdit = new QLineEdit; m_apiKeyEdit->setFixedHeight(44);
    m_apiKeyEdit->setEchoMode(QLineEdit::Password);
    m_apiKeyEdit->setPlaceholderText("AIza...");
    m_apiKeyEdit->setText(QSettings().value("apiKey").toString());
    l->addWidget(m_apiKeyEdit);

    QPushButton* btnSaveKey = new QPushButton("💾  Enregistrer la clé API");
    btnSaveKey->setObjectName("secondary");
    btnSaveKey->setFixedHeight(42);
    btnSaveKey->setCursor(Qt::PointingHandCursor);
    connect(btnSaveKey, &QPushButton::clicked, this, &ProfileDialog::onSaveApiKey);
    l->addWidget(btnSaveKey);
}

void ProfileDialog::onSave() {
    QString name  = m_name->text().trimmed();
    QString email = m_email->text().trimmed();
    QString pass  = m_pass->text();
    QString pass2 = m_pass2->text();

    if (name.isEmpty() || email.isEmpty()) {
        m_error->setText("Nom et email obligatoires !"); return;
    }
    if (!isValidEmail(email)) {
        m_error->setText("Format d'email invalide (ex: nom@email.com) !"); return;
    }
    if (!pass.isEmpty()) {
        if (pass.length() < 6) { m_error->setText("Mot de passe trop court (min 6) !"); return; }
        if (pass != pass2)     { m_error->setText("Les mots de passe ne correspondent pas !"); return; }
    }
    if (!Database::instance().updateProfile(m_user.id, name, email, pass)) {
        m_error->setText("Erreur lors de la mise à jour !"); return;
    }
    emit profileUpdated(name, email);
    accept();
}

void ProfileDialog::onSaveApiKey() {
    QString key = m_apiKeyEdit->text().trimmed();
    QSettings().setValue("apiKey", key);
    emit apiKeyUpdated(key);
    Toast::show(this, "✅ Clé API enregistrée !", Toast::Success);
}

void ProfileDialog::onDeleteAccount() {

    QMessageBox confirm(this);
    confirm.setWindowTitle("⚠️ Suppression du compte");
    confirm.setIcon(QMessageBox::Warning);
    confirm.setText("<b>Voulez-vous vraiment supprimer votre compte ?</b>");
    confirm.setInformativeText(
        "Cette action est <b>irréversible</b> et supprimera :<br>"
        "• Votre compte utilisateur<br>"
        "• Tout votre historique<br>"
        "• Tous vos résultats sauvegardés<br><br>"
        "<b>Conformément au RGPD</b>, toutes vos données seront effacées définitivement.");
    QPushButton* yesBtn = confirm.addButton("Oui, supprimer définitivement", QMessageBox::DestructiveRole);
    confirm.addButton("Annuler", QMessageBox::RejectRole);
    confirm.setDefaultButton(yesBtn);
    confirm.exec();
    if (confirm.clickedButton() != yesBtn) return;


    bool ok;
    QString pass = QInputDialog::getText(this,
        "Confirmation", "Entrez votre mot de passe pour confirmer :",
        QLineEdit::Password, "", &ok);
    if (!ok || pass.isEmpty()) return;

    User tmp;
    if (!Database::instance().loginUser(m_user.email, pass, tmp)) {
        QMessageBox::critical(this, "Erreur", "Mot de passe incorrect !"); return;
    }


    if (Database::instance().deleteUser(m_user.id)) {
        QMessageBox::information(this, "✅ Compte supprimé",
            "Votre compte et toutes vos données ont été supprimés.\n"
            "Conformément au RGPD, aucune donnée personnelle n'est conservée.");
        emit accountDeleted();
        accept();
    } else {
        QMessageBox::critical(this, "Erreur", "Impossible de supprimer le compte.");
    }
}

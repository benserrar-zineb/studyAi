#include "toast.h"
#include <QVBoxLayout>
#include <QApplication>
#include <QScreen>

void Toast::show(QWidget* parent, const QString& message, Type type, int durationMs) {
    auto* t = new Toast(parent, message, type, durationMs);
    t->appear();
}

Toast::Toast(QWidget* parent, const QString& msg, Type type, int ms)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::SubWindow)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowOpacity(0.0);

    QString icon, bg, border;
    switch(type) {
    case Success: icon="✅"; bg="#0d2e1a"; border="#3dba6a"; break;
    case Error:   icon="❌"; bg="#2e0d0d"; border="#e05252"; break;
    case Warning: icon="⚠️"; bg="#2e2000"; border="#e0a050"; break;
    default:      icon="ℹ️"; bg="#0d1a2e"; border="#4f6ef7"; break;
    }

    QVBoxLayout* l = new QVBoxLayout(this);
    l->setContentsMargins(0,0,0,0);

    m_label = new QLabel(icon + "  " + msg, this);
    m_label->setWordWrap(true);
    m_label->setMaximumWidth(360);
    m_label->setStyleSheet(QString(
        "background:%1; color:#ffffff; border:1px solid %2;"
        "border-radius:10px; padding:12px 18px;"
        "font-family:'Segoe UI',Arial; font-size:13px; font-weight:500;")
        .arg(bg, border));
    l->addWidget(m_label);
    adjustSize();


    if (parent) {
        int x = parent->width()  - width()  - 20;
        int y = parent->height() - height() - 20;
        move(x, y);
    }

    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this](){
        m_anim = new QPropertyAnimation(this, "windowOpacity", this);
        m_anim->setDuration(400);
        m_anim->setStartValue(1.0);
        m_anim->setEndValue(0.0);
        connect(m_anim, &QPropertyAnimation::finished, this, &Toast::close);
        m_anim->start();
    });
    m_timer->start(ms);
}

void Toast::appear() {
    QWidget::show();
    raise();
    m_anim = new QPropertyAnimation(this, "windowOpacity", this);
    m_anim->setDuration(250);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->start();
}

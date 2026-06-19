#pragma once
#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QPropertyAnimation>

class Toast : public QWidget {
    Q_OBJECT
public:
    enum Type { Success, Error, Info, Warning };

    static void show(QWidget* parent, const QString& message,
                     Type type = Info, int durationMs = 3000);

private:
    explicit Toast(QWidget* parent, const QString& msg, Type type, int ms);
    void appear();
    QLabel*            m_label;
    QTimer*            m_timer;
    QPropertyAnimation* m_anim;
};

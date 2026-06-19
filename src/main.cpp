#include <QApplication>
#include <QSettings>
#include "loginwindow.h"
#include "mainwindow.h"
#include "database.h"

static void showLogin(LoginWindow* login);
static LoginWindow* g_login = nullptr;
static MainWindow*  g_main  = nullptr;

static void openMain(LoginWindow* login, const User& user) {
    login->hide();
    g_main = new MainWindow(user);
    g_main->setAttribute(Qt::WA_DeleteOnClose);
    g_main->show();

    QObject::connect(g_main, &MainWindow::logoutRequested, [login]() {
        if (g_main) {
            g_main->hide();
            g_main->deleteLater();
            g_main = nullptr;
        }
        login->show();
        login->raise();
        login->activateWindow();
    });
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("StudyAI");
    app.setOrganizationName("StudyAI");

    if (!Database::instance().init())
        qWarning("Database init failed");

    g_login = new LoginWindow();

    QObject::connect(g_login, &LoginWindow::loginSuccess,
        [](const User& user) {
            openMain(g_login, user);
        });

    g_login->show();
    return app.exec();
}

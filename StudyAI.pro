QT += core gui widgets network sql printsupport svg
CONFIG += c++17
TARGET = StudyAI
TEMPLATE = app

SOURCES += \
    src/main.cpp src/mainwindow.cpp src/loginwindow.cpp \
    src/profiledialog.cpp src/apihandler.cpp src/database.cpp \
    src/resultdialog.cpp src/qcmwidget.cpp src/examwidget.cpp \
    src/flashcardwidget.cpp src/historywidget.cpp \
    src/toast.cpp \
    src/offlineviewer.cpp \
    src/treeviewer.cpp \
    src/exportutils.cpp \
    src/chatwidget.cpp

HEADERS += \
    src/mainwindow.h src/loginwindow.h src/profiledialog.h \
    src/apihandler.h src/database.h src/styles.h \
    src/resultdialog.h src/qcmwidget.h src/examwidget.h \
    src/flashcardwidget.h src/historywidget.h \
    src/toast.h \
    src/offlineviewer.h \
    src/treeviewer.h \
    src/exportutils.h \
    src/chatwidget.h

RESOURCES += resources/resources.qrc

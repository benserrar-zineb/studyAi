cmake_minimum_required(VERSION 3.16)
project(StudyAI VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql PrintSupport Svg)

qt_add_executable(StudyAI
    src/main.cpp
    src/mainwindow.h         src/mainwindow.cpp
    src/loginwindow.h        src/loginwindow.cpp
    src/profiledialog.h      src/profiledialog.cpp
    src/apihandler.h         src/apihandler.cpp
    src/database.h           src/database.cpp
    src/styles.h
    src/resultdialog.h       src/resultdialog.cpp
    src/qcmwidget.h          src/qcmwidget.cpp
    src/examwidget.h         src/examwidget.cpp
    src/flashcardwidget.h    src/flashcardwidget.cpp
    src/historywidget.h      src/historywidget.cpp
    src/toast.h              src/toast.cpp
    src/offlineviewer.h     src/offlineviewer.cpp
    src/treeviewer.h         src/treeviewer.cpp
    src/exportutils.h        src/exportutils.cpp
    src/chatwidget.h         src/chatwidget.cpp
    resources/resources.qrc
)

target_link_libraries(StudyAI PRIVATE
    Qt6::Widgets Qt6::Network Qt6::Sql Qt6::PrintSupport Qt6::Svg
)

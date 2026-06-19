#pragma once
#include <QString>

class AppStyles {
public:
    static QString dark() {
        return R"(
QMainWindow,QDialog,QWidget{background:#0f1117;color:#e8eaf0;font-family:'Segoe UI',Arial;font-size:13px;}
QToolBar{background:#191c26;border-bottom:1px solid #2a2e3d;padding:4px 12px;spacing:6px;}
QToolBar QToolButton{color:#a0a8c0;padding:4px 10px;border-radius:6px;border:none;}
QToolBar QToolButton:hover{background:#2a2e3d;color:#e8eaf0;}
QLineEdit{background:#141720;border:1px solid #2a2e3d;border-radius:10px;color:#e8eaf0;font-size:14px;padding:10px 14px;}
QLineEdit:focus{border-color:#4f6ef7;}
QTextEdit{background:#141720;border:1px solid #2a2e3d;border-radius:10px;color:#e0e4f0;font-size:13px;padding:10px;}
QTextEdit:focus{border-color:#4f6ef7;}
QSpinBox{background:#141720;border:1px solid #2a2e3d;border-radius:8px;color:#e8eaf0;padding:4px 10px;}
QSpinBox:focus{border-color:#4f6ef7;}
QComboBox{background:#1a1e2c;border:1px solid #2a2e3d;border-radius:6px;color:#a0a8c0;padding:4px 8px;}
QComboBox:hover{border-color:#4f6ef7;}
QComboBox QAbstractItemView{background:#1a1e2c;border:1px solid #2a2e3d;color:#e8eaf0;}
QListWidget{background:#141720;border:1px solid #2a2e3d;border-radius:10px;outline:none;}
QListWidget::item{padding:10px 14px;border-bottom:1px solid #1e2235;}
QListWidget::item:selected{background:#1e2a4a;color:#fff;border-left:3px solid #4f6ef7;}
QListWidget::item:hover{background:#1a1f30;}
QGroupBox{border:1px solid #2a2e3d;border-radius:12px;margin-top:10px;padding-top:14px;font-size:12px;color:#6b7280;}
QGroupBox::title{subcontrol-origin:margin;left:14px;padding:0 6px;}
QProgressBar{background:#141720;border:none;border-radius:6px;height:8px;color:transparent;}
QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2d3bca,stop:1 #4f6ef7);border-radius:6px;}
QScrollBar:vertical{background:#0f1117;width:8px;border-radius:4px;}
QScrollBar::handle:vertical{background:#2a2e3d;border-radius:4px;}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
QPushButton#primary{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2d3bca,stop:1 #4f6ef7);border:none;border-radius:10px;color:#fff;font-size:14px;font-weight:600;padding:12px;}
QPushButton#primary:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #3a49d9,stop:1 #6080ff);}
QPushButton#primary:disabled{background:#2a2e3d;color:#4a4e60;}
QPushButton#secondary{background:#1a1e2c;border:1px solid #2a2e3d;color:#a0a8c0;border-radius:8px;padding:8px 16px;}
QPushButton#secondary:hover{border-color:#4f6ef7;color:#fff;}
QPushButton#danger{background:#1a1e2c;border:1px solid #2a2e3d;color:#a0a8c0;border-radius:8px;padding:8px 16px;}
QPushButton#danger:hover{border-color:#e05252;color:#e05252;}
QPushButton#link{background:transparent;border:none;color:#4f6ef7;font-size:13px;}
QPushButton#link:hover{color:#7090ff;}
QPushButton#featureBtn{background:#141720;border:1px solid #2a2e3d;border-radius:10px;color:#a0a8c0;font-size:13px;padding:12px 8px;min-height:48px;}
QPushButton#featureBtn:hover{border-color:#4f6ef7;color:#c8ccdc;}
QPushButton#featureBtn:checked{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #2d3bca,stop:1 #4f6ef7);border-color:#4f6ef7;color:#fff;font-weight:600;}
QLabel#title{font-size:26px;font-weight:700;color:#fff;}
QLabel#subtitle{font-size:13px;color:#6b7280;}
QLabel#error{font-size:12px;color:#e05252;}
QLabel#success{font-size:12px;color:#3dba6a;}
QLabel#info{font-size:12px;color:#4a4e60;}
QTabWidget::pane{border:1px solid #2a2e3d;border-radius:10px;background:#141720;}
QTabBar::tab{background:#141720;color:#6b7280;padding:8px 18px;border:1px solid #2a2e3d;border-bottom:none;border-radius:6px 6px 0 0;margin-right:4px;}
QTabBar::tab:selected{background:#1e2235;color:#fff;border-color:#4f6ef7;}
QFrame#card{background:#141720;border:1px solid #2a2e3d;border-radius:10px;padding:6px;}
        )";
    }

    static QString light() {
        return R"(
QMainWindow,QDialog,QWidget{background:#f5f6fa;color:#1a1a2e;font-family:'Segoe UI',Arial;font-size:13px;}
QToolBar{background:#ffffff;border-bottom:1px solid #e0e0e0;padding:4px 12px;spacing:6px;}
QToolBar QToolButton{color:#555;padding:4px 10px;border-radius:6px;border:none;}
QToolBar QToolButton:hover{background:#f0f0f0;color:#1a1a2e;}
QLineEdit{background:#fff;border:1px solid #ddd;border-radius:10px;color:#1a1a2e;font-size:14px;padding:10px 14px;}
QLineEdit:focus{border-color:#4f6ef7;}
QTextEdit{background:#fff;border:1px solid #ddd;border-radius:10px;color:#1a1a2e;font-size:13px;padding:10px;}
QTextEdit:focus{border-color:#4f6ef7;}
QSpinBox{background:#fff;border:1px solid #ddd;border-radius:8px;color:#1a1a2e;padding:4px 10px;}
QComboBox{background:#fff;border:1px solid #ddd;border-radius:6px;color:#555;padding:4px 8px;}
QComboBox QAbstractItemView{background:#fff;border:1px solid #ddd;color:#1a1a2e;}
QListWidget{background:#fff;border:1px solid #ddd;border-radius:10px;outline:none;}
QListWidget::item{padding:10px 14px;border-bottom:1px solid #f0f0f0;}
QListWidget::item:selected{background:#e8eeff;color:#1a1a2e;border-left:3px solid #4f6ef7;}
QListWidget::item:hover{background:#f8f8ff;}
QGroupBox{border:1px solid #ddd;border-radius:12px;margin-top:10px;padding-top:14px;font-size:12px;color:#888;}
QGroupBox::title{subcontrol-origin:margin;left:14px;padding:0 6px;}
QProgressBar{background:#f0f0f0;border:none;border-radius:6px;height:8px;color:transparent;}
QProgressBar::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2d3bca,stop:1 #4f6ef7);border-radius:6px;}
QScrollBar:vertical{background:#f0f0f0;width:8px;border-radius:4px;}
QScrollBar::handle:vertical{background:#ddd;border-radius:4px;}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
QPushButton#primary{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #2d3bca,stop:1 #4f6ef7);border:none;border-radius:10px;color:#fff;font-size:14px;font-weight:600;padding:12px;}
QPushButton#primary:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #3a49d9,stop:1 #6080ff);}
QPushButton#primary:disabled{background:#ddd;color:#aaa;}
QPushButton#secondary{background:#fff;border:1px solid #ddd;color:#555;border-radius:8px;padding:8px 16px;}
QPushButton#secondary:hover{border-color:#4f6ef7;color:#4f6ef7;}
QPushButton#danger{background:#fff;border:1px solid #ddd;color:#555;border-radius:8px;padding:8px 16px;}
QPushButton#danger:hover{border-color:#e05252;color:#e05252;}
QPushButton#link{background:transparent;border:none;color:#4f6ef7;font-size:13px;}
QPushButton#featureBtn{background:#fff;border:1px solid #ddd;border-radius:10px;color:#555;font-size:13px;padding:12px 8px;min-height:48px;}
QPushButton#featureBtn:hover{border-color:#4f6ef7;color:#4f6ef7;}
QPushButton#featureBtn:checked{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #2d3bca,stop:1 #4f6ef7);border-color:#4f6ef7;color:#fff;font-weight:600;}
QLabel#title{font-size:26px;font-weight:700;color:#1a1a2e;}
QLabel#subtitle{font-size:13px;color:#888;}
QLabel#error{font-size:12px;color:#e05252;}
QLabel#success{font-size:12px;color:#1d9e75;}
QLabel#info{font-size:12px;color:#aaa;}
QTabWidget::pane{border:1px solid #ddd;border-radius:10px;background:#fff;}
QTabBar::tab{background:#f0f0f0;color:#888;padding:8px 18px;border:1px solid #ddd;border-bottom:none;border-radius:6px 6px 0 0;margin-right:4px;}
QTabBar::tab:selected{background:#fff;color:#1a1a2e;border-color:#4f6ef7;}
QFrame#card{background:#fff;border:1px solid #ddd;border-radius:10px;padding:6px;}
        )";
    }
};

#pragma once
#include <QWidget>
#include <QJsonObject>
#include "apihandler.h"

class ResultDialog : public QWidget {
    Q_OBJECT
public:
    ResultDialog(FeatureType feature, const QJsonObject& data, bool darkTheme = true, QWidget* parent = nullptr);
private:
    void buildResumeUi(const QJsonObject& data);
    void buildPointsClesUi(const QJsonObject& data);
    void buildGlossaireUi(const QJsonObject& data);
    void addCopyExportBar(const QString& text);
    void applyStyles();
    QString m_fullText;
};

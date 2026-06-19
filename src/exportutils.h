#pragma once
#include <QString>
#include <QJsonObject>
#include <QVector>
struct ExportBlock {
    enum Level { Title = 0, Heading = 1, SubHeading = 2, Paragraph = 3, ListItem = 4 };
    int     level;
    QString text;
};

class ExportUtils {
public:
    static QJsonObject parseResult(const QString& raw);
    static QVector<ExportBlock> buildBlocks(const QJsonObject& obj);
    static QString toHtml(const QVector<ExportBlock>& blocks, const QString& docTitle = QString());
    static QString toMarkdown(const QVector<ExportBlock>& blocks);
    static QString toRtf(const QVector<ExportBlock>& blocks);

private:
    static QString escapeHtml(const QString& s);
    static QString escapeRtf(const QString& s);
};

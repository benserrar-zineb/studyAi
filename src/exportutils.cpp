#include "exportutils.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <functional>

QJsonObject ExportUtils::parseResult(const QString& raw) {
    QString clean = raw.trimmed();
    if (clean.startsWith("```")) {
        int nl = clean.indexOf('\n');
        if (nl != -1) clean = clean.mid(nl + 1);
        if (clean.endsWith("```")) clean.chop(3);
        clean = clean.trimmed();
    }
    QJsonDocument doc = QJsonDocument::fromJson(clean.toUtf8());
    return doc.object();
}

QVector<ExportBlock> ExportUtils::buildBlocks(const QJsonObject& obj) {
    QVector<ExportBlock> b;
    QString titre = obj["titre"].toString();
    if (!titre.isEmpty()) b.append({ExportBlock::Title, titre});

    if (obj.contains("cartes")) {
        int i = 1;
        for (const auto& v : obj["cartes"].toArray()) {
            QJsonObject c = v.toObject();
            QString cat = c["categorie"].toString();
            b.append({ExportBlock::Heading,
                      QString("Carte %1%2").arg(i).arg(cat.isEmpty() ? "" : " — " + cat)});
            b.append({ExportBlock::Paragraph, "Recto : " + c["recto"].toString()});
            b.append({ExportBlock::Paragraph, "Verso : " + c["verso"].toString()});
            ++i;
        }
    } else if (obj.contains("sections") && obj.contains("duree_minutes")) {
        b.append({ExportBlock::Paragraph, QString("Durée : %1 minutes").arg(obj["duree_minutes"].toInt())});
        if (!obj["instructions"].toString().isEmpty())
            b.append({ExportBlock::Paragraph, obj["instructions"].toString()});
        for (const auto& sv : obj["sections"].toArray()) {
            QJsonObject sec = sv.toObject();
            b.append({ExportBlock::Heading,
                      QString("%1 (%2 pts)").arg(sec["nom"].toString()).arg(sec["points_total"].toInt())});
            for (const auto& qv : sec["questions"].toArray()) {
                QJsonObject q = qv.toObject();
                QString type = q["type"].toString();
                b.append({ExportBlock::SubHeading,
                          QString("Q%1. %2").arg(q["id"].toInt()).arg(q["question"].toString())});
                if (type == "qcm") {
                    QJsonArray opts = q["options"].toArray();
                    for (const auto& opt : opts) b.append({ExportBlock::ListItem, opt.toString()});
                    int correct = q["reponse_correcte"].toInt();
                    QString correctTxt = (correct >= 0 && correct < opts.size())
                                             ? opts[correct].toString() : QString::number(correct);
                    b.append({ExportBlock::Paragraph, "✔ Réponse : " + correctTxt});
                } else if (type == "vrai_faux") {
                    b.append({ExportBlock::Paragraph,
                              QString("✔ Réponse : %1").arg(q["reponse_correcte"].toBool() ? "Vrai" : "Faux")});
                } else if (type == "ouverte") {
                    b.append({ExportBlock::Paragraph, "Réponse modèle : " + q["reponse_modele"].toString()});
                }
                if (!q["explication"].toString().isEmpty())
                    b.append({ExportBlock::Paragraph, "Explication : " + q["explication"].toString()});
            }
        }
    } else if (obj.contains("questions")) {
        if (!obj["difficulte"].toString().isEmpty())
            b.append({ExportBlock::Paragraph, "Difficulté : " + obj["difficulte"].toString()});
        for (const auto& v : obj["questions"].toArray()) {
            QJsonObject q = v.toObject();
            b.append({ExportBlock::Heading,
                      QString("Question %1 — %2").arg(q["id"].toInt()).arg(q["question"].toString())});
            QJsonArray opts = q["options"].toArray();
            for (const auto& opt : opts) b.append({ExportBlock::ListItem, opt.toString()});
            int correct = q["reponse_correcte"].toInt();
            QString correctTxt = (correct >= 0 && correct < opts.size())
                                     ? opts[correct].toString() : QString::number(correct);
            b.append({ExportBlock::Paragraph, "✔ Réponse correcte : " + correctTxt});
            if (!q["explication"].toString().isEmpty())
                b.append({ExportBlock::Paragraph, "Explication : " + q["explication"].toString()});
        }
    } else if (obj.contains("points") && obj["points"].isArray()) {
        for (const auto& v : obj["points"].toArray()) {
            QJsonObject p = v.toObject();
            b.append({ExportBlock::Heading,
                      QString("%1. %2 (%3)").arg(p["numero"].toInt())
                          .arg(p["titre"].toString(), p["importance"].toString())});
            b.append({ExportBlock::Paragraph, p["description"].toString()});
        }
        if (!obj["takeaway"].toString().isEmpty()) {
            b.append({ExportBlock::Heading, "À retenir"});
            b.append({ExportBlock::Paragraph, obj["takeaway"].toString()});
        }
    } else if (obj.contains("termes")) {
        for (const auto& v : obj["termes"].toArray()) {
            QJsonObject t = v.toObject();
            b.append({ExportBlock::Heading, t["terme"].toString()});
            b.append({ExportBlock::Paragraph, t["definition"].toString()});
            if (!t["contexte"].toString().isEmpty())
                b.append({ExportBlock::Paragraph, "Contexte : " + t["contexte"].toString()});
        }
    } else if (obj.contains("racine")) {
        std::function<void(const QJsonObject&, int)> walk = [&](const QJsonObject& node, int depth) {
            int lvl = qMin(depth + 1, (int)ExportBlock::SubHeading);
            QString detail = node["detail"].toString();
            b.append({lvl, node["label"].toString() + (detail.isEmpty() ? "" : " — " + detail)});
            for (const auto& cv : node["enfants"].toArray()) walk(cv.toObject(), depth + 1);
        };
        walk(obj["racine"].toObject(), 0);
    } else {
        if (!obj["introduction"].toString().isEmpty())
            b.append({ExportBlock::Paragraph, obj["introduction"].toString()});
        for (const auto& v : obj["sections"].toArray()) {
            QJsonObject s = v.toObject();
            if (!s["titre"].toString().isEmpty())
                b.append({ExportBlock::Heading, s["titre"].toString()});
            b.append({ExportBlock::Paragraph, s["contenu"].toString()});
        }
        if (!obj["conclusion"].toString().isEmpty()) {
            b.append({ExportBlock::Heading, "Conclusion"});
            b.append({ExportBlock::Paragraph, obj["conclusion"].toString()});
        }
        QJsonArray mc = obj["mots_cles"].toArray();
        if (!mc.isEmpty()) {
            QStringList kws;
            for (const auto& v : mc) kws << v.toString();
            b.append({ExportBlock::Heading, "Mots-clés"});
            b.append({ExportBlock::Paragraph, kws.join(", ")});
        }
    }
    return b;
}

QString ExportUtils::escapeHtml(const QString& s) {
    QString out = s;
    out.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;");
    out.replace("\n", "<br>");
    return out;
}

QString ExportUtils::toHtml(const QVector<ExportBlock>& blocks, const QString& docTitle) {
    QString html = R"(<html><head><meta charset="utf-8"><style>
        body{font-family:'Segoe UI',Arial,sans-serif;font-size:16pt;color:#1a1a2e;line-height:1.7;margin:30px;}
    </style></head><body>)";
    if (!docTitle.isEmpty() && (blocks.isEmpty() || blocks.first().level != ExportBlock::Title))
        html += "<h1 style='font-size:24pt;color:#2d3bca;border-bottom:2px solid #4f6ef7;padding-bottom:8px;'>" + escapeHtml(docTitle) + "</h1>";

    for (const auto& blk : blocks) {
        QString t = escapeHtml(blk.text);
        switch (blk.level) {
        case ExportBlock::Title:
            html += "<h1 style='font-size:24pt;color:#2d3bca;border-bottom:2px solid #4f6ef7;padding-bottom:8px;margin-bottom:20px;'>" + t + "</h1>"; break;
        case ExportBlock::Heading:
            html += "<h2 style='font-size:18pt;color:#2d3bca;margin-top:28px;margin-bottom:10px;'>" + t + "</h2>"; break;
        case ExportBlock::SubHeading:
            html += "<h3 style='font-size:15pt;color:#4f6ef7;margin-top:16px;margin-bottom:8px;'>" + t + "</h3>"; break;
        case ExportBlock::ListItem:
            html += "<p style='font-size:14pt;margin:6px 0 6px 20px;'>• " + t + "</p>"; break;
        default:
            html += "<p style='font-size:14pt;margin:6px 0;'>" + t + "</p>"; break;
        }
    }
    html += "</body></html>";
    return html;
}

QString ExportUtils::toMarkdown(const QVector<ExportBlock>& blocks) {
    QString md;
    for (const auto& blk : blocks) {
        switch (blk.level) {
        case ExportBlock::Title:      md += "# " + blk.text + "\n\n"; break;
        case ExportBlock::Heading:    md += "## " + blk.text + "\n\n"; break;
        case ExportBlock::SubHeading: md += "### " + blk.text + "\n\n"; break;
        case ExportBlock::ListItem:   md += "- " + blk.text + "\n"; break;
        default:                      md += blk.text + "\n\n"; break;
        }
    }
    return md;
}

QString ExportUtils::escapeRtf(const QString& s) {
    QString out;
    for (QChar c : s) {
        ushort u = c.unicode();
        if (c == QChar('\\')) out += "\\\\";
        else if (c == QChar('{')) out += "\\{";
        else if (c == QChar('}')) out += "\\}";
        else if (c == QChar('\n')) out += "\\line ";
        else if (u < 128) out += c;
        else {
            int code = u;
            if (code > 32767) code -= 65536;
            out += "\\u" + QString::number(code) + "?";
        }
    }
    return out;
}

QString ExportUtils::toRtf(const QVector<ExportBlock>& blocks) {
    QString rtf = R"({\rtf1\ansi\ansicpg1252\deff0{\fonttbl{\f0\fswiss Calibri;}}\fs24 )";
    QString bullet = escapeRtf(QString(QChar(0x2022))); // •
    for (const auto& blk : blocks) {
        QString t = escapeRtf(blk.text);
        switch (blk.level) {
        case ExportBlock::Title:
            rtf += "\\par\\b\\fs36 " + t + "\\b0\\fs24\\par"; break;
        case ExportBlock::Heading:
            rtf += "\\par\\b\\fs28 " + t + "\\b0\\fs24\\par"; break;
        case ExportBlock::SubHeading:
            rtf += "\\par\\b\\i\\fs24 " + t + "\\i0\\b0\\par"; break;
        case ExportBlock::ListItem:
            rtf += "{\\li720\\par " + bullet + "\\tab " + t + "\\par}"; break;
        default:
            rtf += "\\par " + t + "\\par"; break;
        }
    }
    rtf += "}";
    return rtf;
}
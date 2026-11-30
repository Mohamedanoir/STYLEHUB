#pragma once
#include <QDateTime>
#include <QDesktopServices>
#include <QFont>
#include <QImage>
#include <QMessageBox>
#include <QPageLayout>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTextDocument>
#include <QUrl>

// Shared presentation for module lists and invoices; callers retain their data selection.
namespace FashionNovaPdf {
inline bool write(QString path, const QString &title, QString content, QWidget *parent,
                  bool invoice = false)
{
    if (!path.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) path += QStringLiteral(".pdf");
    const auto insensitive = QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption;
    if (invoice) {
        const auto body = QRegularExpression(QStringLiteral("<body[^>]*>(.*)</body>"), insensitive).match(content);
        if (body.hasMatch()) content = body.captured(1);
        content.remove(QRegularExpression(QStringLiteral("<table class=\"header-table\">.*?</table>"), insensitive));
    } else {
        const int start = content.indexOf(QStringLiteral("<table"), 0, Qt::CaseInsensitive);
        const int end = content.lastIndexOf(QStringLiteral("</table>"), -1, Qt::CaseInsensitive);
        if (start >= 0 && end >= start) content = content.mid(start, end + 8 - start);
    }
    // Normalize legacy table colors without changing any cell value.
    content.remove(QRegularExpression(QStringLiteral("\\s+bgcolor=['\"][^'\"]*['\"]"), insensitive));
    content.remove(QRegularExpression(QStringLiteral("\\s+style=['\"][^'\"]*['\"]"), insensitive));
    content.replace(QRegularExpression(QStringLiteral("<table\\b[^>]*>"), insensitive),
        QStringLiteral("<table width='100%' border='0' cellspacing='0' cellpadding='7'>"));
    content.replace(QRegularExpression(QStringLiteral("<th\\b([^>]*)>"), insensitive),
        QStringLiteral("<th\\1 bgcolor='#0a2748' style='color:#ffffff;'>"));
    int row = 0, position = 0;
    const QRegularExpression rowPattern(QStringLiteral("<tr\\b[^>]*>"), insensitive);
    while (true) {
        const auto match = rowPattern.match(content, position);
        if (!match.hasMatch()) break;
        const QString replacement = QStringLiteral("<tr bgcolor='%1'>").arg(row++ % 2 ? "#f4f6f8" : "#ffffff");
        content.replace(match.capturedStart(), match.capturedLength(), replacement);
        position = match.capturedStart() + replacement.size();
    }
    const QString html = QStringLiteral(
        "<html><head><style>body{font-family:'Segoe UI';font-size:9pt;color:#24364b;}"
        "h1{font-size:22pt;color:#0a2748;margin:0;}td{vertical-align:middle;}"
        "th{font-size:9pt;}p{margin-top:5px;margin-bottom:10px;}</style></head><body>"
        "<table width='100%' cellspacing='0' cellpadding='0'><tr>"
        "<td width='14%'><img src='qrc:/machines/images/logo.png' width='86' height='86'></td>"
        "<td width='59%'><h1>FashionNova</h1><p>%1</p></td>"
        "<td width='27%' align='right'>RAPPORT FASHIONOVA<br>Édité le %2</td></tr></table>"
        "<hr color='#c9a36a'><br>%3"
        "<p style='font-size:8pt;color:#65758a;'>FashionNova · Document généré depuis l’application</p>"
        "</body></html>")
        .arg(title.toHtmlEscaped(), QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy à HH:mm")), content);
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(parent, QStringLiteral("Export PDF"), output.errorString());
        return false;
    }
    {
        QPdfWriter writer(&output);
        writer.setTitle(QStringLiteral("FashionNova - ") + title);
        writer.setCreator(QStringLiteral("FashionNova"));
        writer.setResolution(144);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageOrientation(invoice ? QPageLayout::Portrait : QPageLayout::Landscape);
        writer.setPageMargins(QMarginsF(12, 12, 12, 12));
        QTextDocument document;
        document.setDefaultFont(QFont(QStringLiteral("Segoe UI"), 9));
        document.setDocumentMargin(0);
        document.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("qrc:/machines/images/logo.png")),
                             QImage(QStringLiteral(":/machines/images/logo.png")));
        document.setHtml(html);
        document.print(&writer);
    }
    if (!output.commit()) {
        QMessageBox::critical(parent, QStringLiteral("Export PDF"), output.errorString());
        return false;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    return true;
}
}

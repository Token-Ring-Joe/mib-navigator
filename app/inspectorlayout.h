#ifndef INSPECTORLAYOUT_H
#define INSPECTORLAYOUT_H

#include <QString>

// QTextDocument supports proportional table widths and top-aligned cells.
inline QString InspectorColumns(const QString &leftHtml, const QString &rightHtml, int leftPercent)
{
    if (rightHtml.isEmpty()) return leftHtml;
    return QStringLiteral(
        "<table width=\"100%\" cellpadding=\"5\" cellspacing=\"0\"><tr>"
        "<td width=\"%1%\" valign=\"top\">%3</td>"
        "<td width=\"%2%\" valign=\"top\">%4</td></tr></table>")
        .arg(QString::number(leftPercent), QString::number(100 - leftPercent), leftHtml, rightHtml);
}

#endif

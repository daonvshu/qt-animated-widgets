#pragma once

#include "../document/styleeditoritem.h"

#include <QList>
#include <QStringList>

class QObject;

class StyleCodeGenerator {
public:
    static QString generate(const StyleEditorItem& item, const QString& projectDirectory = {});
    static StyleCodePreview generatePreview(const StyleEditorItem& item, const QString& projectDirectory, const QObject* widget);

private:
    struct StatementEntry {
        bool scopedStyle = false;
        bool wrappedInBraces = true;
        QString header;
        QStringList body;
        QString footer;
        QString raw;
    };

    static bool parseScopedStyleBlock(const QString& statement, StatementEntry& entry);
    static void appendStatement(QList<StatementEntry>& entries, const QString& statement);
    static QString renderStatements(const QList<StatementEntry>& entries);
    static QString formatStyleSheetValue(const animatedwidgets::styleeditor::StyleProperty& property, const QVariant& value);
    static QString styleSheetValue(const animatedwidgets::styleeditor::StyleProperty& property, const QVariant& value, const QObject& widget);
    static QString combineStyleSheet(const QString& selector, const QString& declarations,
                                     const QList<QPair<QString, QString>>& extraBlocks, const QString& custom);
};

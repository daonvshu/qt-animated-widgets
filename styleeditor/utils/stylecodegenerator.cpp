#include "stylecodegenerator.h"
#include "styleresourceutils.h"

#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/styleeditor/utils/stylecodeexpressions.h"
#include "animatedwidgets/styleeditor/utils/stylepropertystateutils.h"

#include <QJsonDocument>
#include <QMetaProperty>
#include <QObject>
#include <QRegularExpression>
#include <QStringList>

using animatedwidgets::styleeditor::StyleCodeExpressions;
using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyType;

QString StyleCodeGenerator::generate(const StyleEditorItem& item, const QString& projectDirectory) {
    return generatePreview(item, projectDirectory, nullptr).cpp;
}

QString StyleCodeGenerator::themeSetup(const QJsonObject& theme) {
    if (theme.isEmpty())
        return {};
    const auto bytes = QJsonDocument(theme).toJson(QJsonDocument::Compact);
    const auto expression = StyleCodeExpressions::text(QString::fromUtf8(bytes));
    return QStringLiteral(
        "// Include <animatedwidgets/theme/themecontext.h>, <animatedwidgets/theme/themescope.h>\n"
        "// and <animatedwidgets/theme/themebinding.h>.\n"
        "{\n"
        "    auto& context = animatedwidgets::ThemeContext::defaultContext();\n"
        "    const auto theme = animatedwidgets::Theme::fromJson(%1.toUtf8(), context.codecContext());\n"
        "    if (theme.isValid()) {\n"
        "        if (!theme.nativeStyleSheet().isEmpty())\n"
        "            widget->setStyleSheet(theme.nativeStyleSheet() + QLatin1Char('\\n') + widget->styleSheet());\n"
        "        if (auto* scope = animatedwidgets::ThemeScope::create(widget, theme, &context))\n"
        "            scope->apply();\n"
        "    }\n"
        "}\n")
        .arg(expression);
}

StyleCodePreview StyleCodeGenerator::generatePreview(const StyleEditorItem& item, const QString& projectDirectory,
                                                       const QObject* widget, const QJsonObject& theme) {
    StyleCodePreview code;
    code.cpp = QStringLiteral("// %1\nauto* widget = new %2(parent);\n").arg(item.displayName.simplified(), item.typeName);
    code.cpp += themeSetup(theme);
    code.mixedCpp = code.cpp;
    if (!item.styleSheet.isEmpty()) {
        code.cpp += QStringLiteral("widget->setStyleSheet(widget->styleSheet() + QLatin1Char('\\n') + %1);\n")
                        .arg(StyleCodeExpressions::text(item.styleSheet));
    }

    const QString selector = widget ? QString::fromLatin1(widget->metaObject()->className()).replace(QStringLiteral("::"), QStringLiteral("--"))
                                    : QString();

    QString declarations;
    QList<QPair<QString, QString>> extraBlocks;
    QList<StatementEntry> cppStatements;
    QList<StatementEntry> mixedStatements;
    const auto appendDeclaration = [&](const QString& targetSelector, const QString& propertyName, const QString& declarationValue) {
        const QString line = QStringLiteral("    qproperty-%1: %2;\n").arg(propertyName, declarationValue);
        if (targetSelector == selector) {
            declarations += line;
            return;
        }
        for (auto& block : extraBlocks) {
            if (block.first == targetSelector) {
                block.second += line;
                return;
            }
        }
        extraBlocks.append({targetSelector, line});
    };

    for (const StyleProperty& property : item.properties) {
        if (!property.apply || (!property.codeExpression && !property.codeStatement))
            continue;
        if (!animatedwidgets::styleeditor::StylePropertyStateUtils::isExplicitOverride(property))
            continue;

        QVariant value = property.value;
        if (property.type == StylePropertyType::Icon && !value.toString().isEmpty()) {
            const QString reference = StyleResourceUtils::relativePath(projectDirectory, value.toString());
            if (reference.isEmpty())
                continue;
            value = reference;
        } else if (property.type == StylePropertyType::SurfaceFill && !value.toString().isEmpty()) {
            bool ok = false;
            animatedwidgets::SurfaceFill fill = animatedwidgets::SurfaceFill::fromCssString(value.toString(), &ok);
            if (ok && fill.isImage() && !fill.imageSource().isEmpty()) {
                const QString reference = StyleResourceUtils::relativePath(projectDirectory, fill.imageSource());
                if (!reference.isEmpty()) {
                    fill.setImageSource(reference);
                    value = fill.toCssString();
                }
            }
        }
        QString statement;
        if (property.codeStatement) {
            statement = property.codeStatement(value);
        } else {
            QString setter = property.name;
            setter[0] = setter.at(0).toUpper();
            statement = QStringLiteral("widget->set%1(%2);\n").arg(setter, property.codeExpression(value));
        }
        if (!statement.isEmpty())
            appendStatement(cppStatements, statement);

        QString targetSelector;
        QString targetProperty;
        QString declarationValue;
        if (!property.styleSheetProperty.isEmpty()) {
            targetSelector = !property.styleSheetSelector.isEmpty() ? property.styleSheetSelector : selector;
            targetProperty = property.styleSheetProperty;
            if (!targetSelector.isEmpty())
                declarationValue = formatStyleSheetValue(property, value);
        } else if (widget) {
            targetSelector = selector;
            targetProperty = property.name;
            declarationValue = styleSheetValue(property, value, *widget);
        }

        if (declarationValue.isEmpty()) {
            if (!statement.isEmpty())
                appendStatement(mixedStatements, statement);
        } else {
            appendDeclaration(targetSelector, targetProperty, declarationValue);
        }
    }

    code.cpp += renderStatements(cppStatements);

    code.styleSheet = combineStyleSheet(selector, declarations, extraBlocks, item.styleSheet);
    if (!code.styleSheet.isEmpty()) {
        code.mixedCpp += QStringLiteral(
            "\n// Include <QFile> and add the generated style sheet to the Qt resources at this path.\n"
            "QFile styleFile(QStringLiteral(\":/styles/widget.qss\"));\n"
            "if (styleFile.open(QIODevice::ReadOnly)) {\n"
            "    widget->setStyleSheet(widget->styleSheet() + QLatin1Char('\\n') + QString::fromUtf8(styleFile.readAll()));\n"
            "}\n");
    }
    code.mixedCpp += renderStatements(mixedStatements);
    if (!theme.isEmpty()) {
        const auto sync = QStringLiteral("widget->ensurePolished();\nanimatedwidgets::ThemeBinding::ensureCurrent(widget);\n");
        code.cpp += sync;
        code.mixedCpp += sync;
    }
    return code;
}

bool StyleCodeGenerator::parseScopedStyleBlock(const QString& statement, StatementEntry& entry) {
    QString trimmed = statement;
    if (trimmed.endsWith(QLatin1Char('\n')))
        trimmed.chop(1);

    const QStringList lines = trimmed.split(QLatin1Char('\n'));
    if (lines.size() >= 3
        && lines.first() == QLatin1String("widget->effects()->setGlass([](animatedwidgets::GlassStyle& style) {")
        && lines.last() == QLatin1String("});")) {
        QStringList body;
        body.reserve(lines.size() - 2);
        for (int i = 1; i < lines.size() - 1; ++i)
            body.append(lines.at(i));

        entry.scopedStyle = true;
        entry.wrappedInBraces = false;
        entry.header = lines.first();
        entry.body = body;
        entry.footer = lines.last();
        return true;
    }

    if (lines.size() < 5 || lines.first() != QLatin1String("{") || lines.last() != QLatin1String("}"))
        return false;

    const QString& header = lines.at(1);
    const QString& footer = lines.at(lines.size() - 2);
    const bool validHeader = header.startsWith(QLatin1String("    auto style = "))
        && header.endsWith(QLatin1Char(';'));
    if (!validHeader || !footer.startsWith(QLatin1String("    widget->")) || !footer.endsWith(QLatin1Char(';')))
        return false;

    QStringList body;
    body.reserve(lines.size() - 4);
    for (int i = 2; i < lines.size() - 2; ++i) {
        if (lines.at(i) == QLatin1String("}"))
            return false;
        body.append(lines.at(i));
    }

    entry.scopedStyle = true;
    entry.wrappedInBraces = true;
    entry.header = header;
    entry.body = body;
    entry.footer = footer;
    return true;
}

void StyleCodeGenerator::appendStatement(QList<StatementEntry>& entries, const QString& statement) {
    StatementEntry parsed;
    if (parseScopedStyleBlock(statement, parsed)) {
        for (StatementEntry& existing : entries) {
            if (existing.scopedStyle && existing.header == parsed.header && existing.footer == parsed.footer) {
                existing.body.append(parsed.body);
                return;
            }
        }
        entries.append(parsed);
        return;
    }

    StatementEntry raw;
    raw.raw = statement;
    entries.append(raw);
}

QString StyleCodeGenerator::renderStatements(const QList<StatementEntry>& entries) {
    QString result;
    for (const StatementEntry& entry : entries) {
        if (!entry.scopedStyle) {
            result += entry.raw;
            continue;
        }
        if (entry.wrappedInBraces) {
            result += QStringLiteral("{\n%1\n%2\n%3\n}\n")
                          .arg(entry.header, entry.body.join(QLatin1Char('\n')), entry.footer);
        } else {
            result += QStringLiteral("%1\n%2\n%3\n")
                          .arg(entry.header, entry.body.join(QLatin1Char('\n')), entry.footer);
        }
    }
    return result;
}

QString StyleCodeGenerator::formatStyleSheetValue(const StyleProperty& property, const QVariant& value) {
    switch (property.type) {
    case StylePropertyType::Color: {
        const QColor color = value.value<QColor>();
        if (!color.isValid())
            return {};
        if (color.alpha() == 255)
            return color.name();
        return QStringLiteral("rgba(%1, %2, %3, %4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
    }
    case StylePropertyType::Size: {
        const QSize size = value.toSize();
        if (!size.isValid())
            return {};
        return QStringLiteral("%1px %2px").arg(size.width()).arg(size.height());
    }
    case StylePropertyType::Icon: {
        QString path = value.toString();
        if (path.isEmpty() || path.contains(QLatin1Char('\n')) || path.contains(QLatin1Char('\r')))
            return {};
        path.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
        path.replace(QLatin1Char('"'), QStringLiteral("\\\""));
        return QStringLiteral("url(\"%1\")").arg(path);
    }
    case StylePropertyType::SurfaceFill: {
        QString css = value.toString().trimmed();
        if (css.contains(QLatin1Char('\n')) || css.contains(QLatin1Char('\r')))
            return {};
        if (css.isEmpty())
            return QStringLiteral("\"none\"");
        css.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
        css.replace(QLatin1Char('"'), QStringLiteral("\\\""));
        return QStringLiteral("\"%1\"").arg(css);
    }
    case StylePropertyType::Integer:
        return QString::number(value.toInt());
    case StylePropertyType::Boolean:
        return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    case StylePropertyType::Real:
        return qIsFinite(value.toDouble()) ? StyleCodeExpressions::real(value.toDouble()) : QString();
    case StylePropertyType::Enum: {
        if (!property.codeExpression)
            return {};
        const QString key = property.codeExpression(value).section(QStringLiteral("::"), -1);
        return key.isEmpty() ? QString() : QStringLiteral("\"%1\"").arg(key);
    }
    default:
        return {};
    }
}

QString StyleCodeGenerator::styleSheetValue(const StyleProperty& property, const QVariant& value, const QObject& widget) {
    if (property.codeStatement)
        return {};
    const int index = widget.metaObject()->indexOfProperty(property.name.toLatin1().constData());
    if (index < 0)
        return {};
    const QMetaProperty meta = widget.metaObject()->property(index);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    if (!meta.isWritable() || !meta.isDesignable(&widget))
#else
    if (!meta.isWritable() || !meta.isDesignable())
#endif
        return {};

    if (property.type == StylePropertyType::Color || property.type == StylePropertyType::Size
        || property.type == StylePropertyType::Icon || property.type == StylePropertyType::SurfaceFill)
        return formatStyleSheetValue(property, value);

    // Keep Qt's built-in state and data setters (such as range, value and checked) in C++.
    if (!QByteArray(meta.enclosingMetaObject()->className()).startsWith("animatedwidgets::")
        || property.name == QStringLiteral("realValue") || property.name == QStringLiteral("secondaryValue")
        || property.name == QStringLiteral("hasError") || property.name == QStringLiteral("passwordVisible")) {
        return {};
    }
    switch (property.type) {
    case StylePropertyType::Integer:
    case StylePropertyType::Boolean:
    case StylePropertyType::Real:
        return formatStyleSheetValue(property, value);
    case StylePropertyType::Enum: {
        const QByteArray key = property.codeExpression(value).section(QStringLiteral("::"), -1).toLatin1();
        bool valid = false;
        if (meta.isEnumType())
            meta.enumerator().keyToValue(key.constData(), &valid);
        return valid ? QStringLiteral("\"%1\"").arg(QString::fromLatin1(key)) : QString();
    }
    default:
        return {};
    }
}

QString StyleCodeGenerator::combineStyleSheet(const QString& selector, const QString& declarations,
                                              const QList<QPair<QString, QString>>& extraBlocks, const QString& custom) {
    const QString customRules = custom.trimmed();
    QStringList blocks;

    // Braces in comments and quoted values do not introduce a selector block.
    static const QRegularExpression token(QStringLiteral(R"css(/\*[\s\S]*?\*/|"(?:\\[\s\S]|[^"\\])*"|'(?:\\[\s\S]|[^'\\])*'|\{)css"));
    bool customHasSelector = false;
    auto matches = token.globalMatch(customRules);
    while (matches.hasNext()) {
        if (matches.next().captured() == QStringLiteral("{")) {
            customHasSelector = true;
            break;
        }
    }

    if (!selector.isEmpty()) {
        if (customHasSelector) {
            if (!declarations.isEmpty())
                blocks.append(QStringLiteral("%1 {\n%2}").arg(selector, declarations));
        } else if (!declarations.isEmpty() || !customRules.isEmpty()) {
            QString body = declarations;
            if (!customRules.isEmpty()) {
                if (!body.isEmpty())
                    body += QLatin1Char('\n');
                const auto lines = customRules.split(QLatin1Char('\n'));
                for (const QString& line : lines) {
                    if (!line.trimmed().isEmpty())
                        body += QStringLiteral("    ") + line;
                    body += QLatin1Char('\n');
                }
            }
            blocks.append(QStringLiteral("%1 {\n%2}").arg(selector, body));
        }
    }

    for (const auto& block : extraBlocks) {
        if (!block.first.isEmpty() && !block.second.isEmpty())
            blocks.append(QStringLiteral("%1 {\n%2}").arg(block.first, block.second));
    }

    if (customHasSelector && !customRules.isEmpty())
        blocks.append(customRules);
    else if (selector.isEmpty() && !customRules.isEmpty())
        blocks.append(customRules);

    return blocks.join(QStringLiteral("\n\n"));
}

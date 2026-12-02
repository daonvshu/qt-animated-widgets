#include "stylecodegenerator.h"
#include "styleresourceutils.h"

#include "animatedwidgets/styleeditor/utils/stylecodeexpressions.h"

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

StyleCodePreview StyleCodeGenerator::generatePreview(const StyleEditorItem& item, const QString& projectDirectory, const QObject* widget) {
    StyleCodePreview code;
    code.cpp = QStringLiteral("// %1\nauto* widget = new %2(parent);\n").arg(item.displayName.simplified(), item.typeName);
    code.mixedCpp = code.cpp;
    if (!item.styleSheet.isEmpty()) {
        code.cpp += QStringLiteral("widget->setStyleSheet(widget->styleSheet() + QLatin1Char('\\n') + %1);\n")
                        .arg(StyleCodeExpressions::text(item.styleSheet));
    }

    QString declarations;
    QString mixedStatements;
    for (const StyleProperty& property : item.properties) {
        if (!property.apply || (!property.codeExpression && !property.codeStatement))
            continue;
        if (property.defaultValue.isValid() && property.value == property.defaultValue)
            continue;

        QVariant value = property.value;
        if (property.type == StylePropertyType::Icon && !value.toString().isEmpty()) {
            const QString reference = StyleResourceUtils::relativePath(projectDirectory, value.toString());
            if (reference.isEmpty())
                continue;
            value = reference;
        }
        QString statement;
        if (property.codeStatement) {
            statement = property.codeStatement(value);
        } else {
            QString setter = property.name;
            setter[0] = setter.at(0).toUpper();
            statement = QStringLiteral("widget->set%1(%2);\n").arg(setter, property.codeExpression(value));
        }
        code.cpp += statement;

        const QString declarationValue = widget ? styleSheetValue(property, value, *widget) : QString();
        if (declarationValue.isEmpty())
            mixedStatements += statement;
        else
            declarations += QStringLiteral("    qproperty-%1: %2;\n").arg(property.name, declarationValue);
    }

    const QString selector = widget ? QString::fromLatin1(widget->metaObject()->className()).replace(QStringLiteral("::"), QStringLiteral("--"))
                                    : QString();
    code.styleSheet = combineStyleSheet(selector, declarations, item.styleSheet);
    if (!code.styleSheet.isEmpty()) {
        code.mixedCpp += QStringLiteral(
            "\n// Include <QFile> and add the generated style sheet to the Qt resources at this path.\n"
            "QFile styleFile(QStringLiteral(\":/styles/widget.qss\"));\n"
            "if (styleFile.open(QIODevice::ReadOnly)) {\n"
            "    widget->setStyleSheet(widget->styleSheet() + QLatin1Char('\\n') + QString::fromUtf8(styleFile.readAll()));\n"
            "}\n");
    }
    code.mixedCpp += mixedStatements;
    return code;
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

    // The progress bar's appearance setters rebuild its own style sheet.
    if (widget.inherits("animatedwidgets::ProgressBar")
        && (property.type == StylePropertyType::Color || property.name == QStringLiteral("borderWidth")
            || property.name == QStringLiteral("cornerRadius"))) {
        return {};
    }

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
    default:
        break;
    }

    // Keep Qt's built-in state and data setters (such as range, value and checked) in C++.
    if (!QByteArray(meta.enclosingMetaObject()->className()).startsWith("animatedwidgets::")
        || property.name == QStringLiteral("realValue") || property.name == QStringLiteral("hasError")
        || property.name == QStringLiteral("passwordVisible")) {
        return {};
    }
    switch (property.type) {
    case StylePropertyType::Integer:
    case StylePropertyType::Boolean:
        return property.codeExpression(value);
    case StylePropertyType::Real:
        return qIsFinite(value.toDouble()) ? StyleCodeExpressions::real(value.toDouble()) : QString();
    case StylePropertyType::Enum: {
        const QByteArray key = property.codeExpression(value).section(QStringLiteral("::"), -1).toLatin1();
        bool valid = false;
        if (meta.isEnumType())
            meta.enumerator().keyToValue(key.constData(), &valid);
        return valid ? QString::fromLatin1(key) : QString();
    }
    default:
        return {};
    }
}

QString StyleCodeGenerator::combineStyleSheet(const QString& selector, const QString& declarations, const QString& custom) {
    const QString customRules = custom.trimmed();
    if (selector.isEmpty() || (declarations.isEmpty() && customRules.isEmpty()))
        return customRules;

    // Braces in comments and quoted values do not introduce a selector block.
    static const QRegularExpression token(QStringLiteral(R"css(/\*[\s\S]*?\*/|"(?:\\[\s\S]|[^"\\])*"|'(?:\\[\s\S]|[^'\\])*'|\{)css"));
    auto matches = token.globalMatch(customRules);
    while (matches.hasNext()) {
        if (matches.next().captured() == QStringLiteral("{")) {
            if (declarations.isEmpty())
                return customRules;
            return QStringLiteral("%1 {\n%2}\n\n%3").arg(selector, declarations, customRules);
        }
    }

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
    return QStringLiteral("%1 {\n%2}").arg(selector, body);
}

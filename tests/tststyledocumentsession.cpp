#include "../styleeditor/document/styledocumentsession.h"
#include "../styleeditor/utils/styledocumentcodec.h"
#include "../styleeditor/utils/stylecodegenerator.h"
#include "../styleeditor/utils/stylepreviewutils.h"

#include <QTemporaryDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QtTest>

class StyleDocumentSessionTest : public QObject {
    Q_OBJECT

private slots:
    void temporaryEditsAndMetadata();
    void saveOpenAndUnchangedCollection();
    void projectThemeDraftAndExport();
    void failedFileOperationsPreserveDocument();
    void newDocumentClearsContent();
    void saveUsesDocumentPath();
    void saveWithoutFileFails();
    void documentNameFollowsFileName();
    void migrateCompatibleProperties();
    void unsetAndTransparentColorsRoundTrip();
    void sparseCodeExportAndReset();
    void codeExportPreservesExplicitColors();
    void previewSettingsRoundTrip();
    void widgetStyleSheetRoundTrip();
    void duplicateLegacyItemIdsAreRepaired();
    void legacyIconHintsAreSplit();
    void legacyPreviewBackground_data();
    void legacyPreviewBackground();
    void previewSizeFallback();
};

void StyleDocumentSessionTest::temporaryEditsAndMetadata() {
    StyleDocumentSession session;
    QSignalSpy changes(&session, &StyleDocumentSession::metadataChanged);

    StyleDocument content = session.document();
    StyleDocumentItem item;
    item.id = QStringLiteral("primary");
    item.widgetTypeId = QStringLiteral("filledbutton");
    item.displayName = QStringLiteral("Primary");
    item.serializedProperties.insert(QStringLiteral("cornerRadius"), 8);
    content.items.append(item);
    content.name = QStringLiteral("Page must not rename the document");
    content.filePath = QStringLiteral("page.json");
    content.modified = false;
    session.updateContent(content);

    QCOMPARE(session.document().name, QStringLiteral("Untitled"));
    QVERIFY(session.document().filePath.isEmpty());
    QVERIFY(session.document().modified);
    QCOMPARE(session.document().items.size(), 1);
    QCOMPARE(changes.count(), 1);
    session.updateContent(session.document());
    QCOMPARE(changes.count(), 1);
}

void StyleDocumentSessionTest::saveOpenAndUnchangedCollection() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("styles.json"));

    StyleDocumentSession session;
    StyleDocument content = session.document();
    StyleDocumentItem item;
    item.id = QStringLiteral("custom");
    item.displayName = QStringLiteral("External widget");
    item.widgetTypeId = QStringLiteral("external-widget");
    item.serializedProperties.insert(QStringLiteral("customSetting"), QStringLiteral("preserved"));
    content.items.append(item);
    session.updateContent(content);

    QString error;
    QVERIFY2(session.saveTo(filePath, error), qPrintable(error));
    QVERIFY(!session.document().modified);
    QCOMPARE(session.document().name, QStringLiteral("styles"));
    QCOMPARE(session.document().filePath, filePath);

    StyleDocumentSession reopened;
    QVERIFY2(reopened.open(filePath, error), qPrintable(error));
    QVERIFY(StyleDocumentCodec::toJson(reopened.document()) == StyleDocumentCodec::toJson(session.document()));
    QSignalSpy changes(&reopened, &StyleDocumentSession::metadataChanged);
    reopened.updateContent(reopened.document());
    QVERIFY(!reopened.document().modified);
    QCOMPARE(changes.count(), 0);

    content = reopened.document();
    content.items[0].serializedProperties.insert(QStringLiteral("customSetting"), QStringLiteral("updated"));
    reopened.updateContent(content);
    QVERIFY(reopened.document().modified);
    QVERIFY2(reopened.saveTo(filePath, error), qPrintable(error));
    QVERIFY2(session.open(filePath, error), qPrintable(error));
    QCOMPARE(session.document().items.at(0).serializedProperties.value(QStringLiteral("customSetting")).toString(), QStringLiteral("updated"));
}

void StyleDocumentSessionTest::projectThemeDraftAndExport() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StyleDocumentSession session;
    StyleDocument content;
    QJsonParseError parseError;
    const auto source = QJsonDocument::fromJson(R"({"version":2,"name":"Ocean","accentColor":"#027abc",
        "nativeStyleSheet":"QLabel { color: blue; }","widgets":{"FilledButton":{"roles":{"primary":{"cornerRadius":8}}}}})", &parseError);
    QVERIFY2(source.isObject(), qPrintable(parseError.errorString()));
    content.projectTheme = source.object();
    QVERIFY(!content.projectTheme.isEmpty());
    const auto expectedTheme = source.toJson(QJsonDocument::Compact);
    content.themeDraft = QStringLiteral("{\"version\":2,");
    session.updateContent(content);
    QVERIFY(session.document().modified);
    QString error;
    const auto path = dir.filePath(QStringLiteral("project.json"));
    QVERIFY2(session.saveTo(path, error), qPrintable(error));
    session.newDocument();
    QVERIFY(session.document().projectTheme.isEmpty());
    QVERIFY(session.document().themeDraft.isNull());
    QVERIFY2(session.open(path, error), qPrintable(error));
    QCOMPARE(QJsonDocument(session.document().projectTheme).toJson(QJsonDocument::Compact), expectedTheme);
    QCOMPARE(session.document().themeDraft, content.themeDraft);
    QVERIFY(!session.document().modified);

    StyleEditorItem item;
    item.typeName = QStringLiteral("animatedwidgets::FilledButton");
    item.styleSheet = QStringLiteral("font-weight: bold;");
    const auto code = StyleCodeGenerator::generatePreview(item, {}, nullptr, session.document().projectTheme);
    const auto setup = StyleCodeGenerator::themeSetup(content.projectTheme);
    QVERIFY(!setup.isEmpty());
    QVERIFY(setup.contains(QStringLiteral("Ocean")));
    QVERIFY(setup.contains(QStringLiteral("primary")));
    QVERIFY(code.cpp.contains(setup) && code.mixedCpp.contains(setup));
    QVERIFY(code.cpp.indexOf(setup) < code.cpp.indexOf(item.styleSheet));
    QVERIFY(code.cpp.contains(QStringLiteral("ThemeBinding::ensureCurrent(widget)")));
    QVERIFY(code.styleSheet.contains(item.styleSheet));

    QFile bad(dir.filePath(QStringLiteral("bad.json")));
    QVERIFY(bad.open(QIODevice::WriteOnly));
    QVERIFY(bad.write(R"({"theme":{"version":2,"name":"bad","cornerRadius":-1}})") > 0);
    bad.close();
    QVERIFY(!session.open(bad.fileName(), error));
    QVERIFY(error.contains(QStringLiteral("cornerRadius")));
    QCOMPARE(QJsonDocument(session.document().projectTheme).toJson(QJsonDocument::Compact), expectedTheme);
    QCOMPARE(session.document().filePath, path);
}

void StyleDocumentSessionTest::failedFileOperationsPreserveDocument() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    StyleDocumentSession session;
    const QJsonObject before = StyleDocumentCodec::toJson(session.document());

    QString error;
    QVERIFY(!session.open(directory.filePath(QStringLiteral("missing.json")), error));
    QVERIFY(!error.isEmpty());
    QVERIFY(StyleDocumentCodec::toJson(session.document()) == before);
    QVERIFY(!session.document().modified);

    error.clear();
    QVERIFY(!session.saveTo(directory.filePath(QStringLiteral("missing/styles.json")), error));
    QVERIFY(!error.isEmpty());
    QVERIFY(StyleDocumentCodec::toJson(session.document()) == before);
    QVERIFY(session.document().filePath.isEmpty());
    QVERIFY(!session.document().modified);
}

void StyleDocumentSessionTest::newDocumentClearsContent() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    StyleDocumentSession session;
    StyleDocument content = session.document();
    StyleDocumentItem item;
    item.id = QStringLiteral("primary");
    item.widgetTypeId = QStringLiteral("filledbutton");
    item.displayName = QStringLiteral("Primary");
    content.items.append(item);
    content.previewBackground = QColor(Qt::blue);
    session.updateContent(content);
    QString error;
    QVERIFY2(session.saveTo(directory.filePath(QStringLiteral("styles.json")), error), qPrintable(error));
    QCOMPARE(session.document().name, QStringLiteral("styles"));

    session.newDocument();
    QVERIFY(session.document().items.isEmpty());
    QVERIFY(!session.document().previewBackground.isValid());
    QVERIFY(session.document().filePath.isEmpty());
    QVERIFY(!session.document().modified);
    QCOMPARE(session.document().name, QStringLiteral("Untitled"));
}

void StyleDocumentSessionTest::saveUsesDocumentPath() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("styles.json"));

    StyleDocumentSession session;
    StyleDocument document = session.document();
    StyleDocumentItem item;
    item.id = QStringLiteral("primary");
    item.widgetTypeId = QStringLiteral("filledbutton");
    item.displayName = QStringLiteral("Primary");
    document.items.append(item);
    session.updateContent(document);

    QString error;
    QVERIFY2(session.saveTo(filePath, error), qPrintable(error));
    document = session.document();
    document.items[0].serializedProperties.insert(QStringLiteral("cornerRadius"), 12);
    session.updateContent(document);
    QVERIFY(session.document().modified);

    QVERIFY2(session.save(error), qPrintable(error));
    QVERIFY(!session.document().modified);
    QCOMPARE(session.document().filePath, filePath);

    StyleDocument reopened;
    QVERIFY2(StyleDocumentCodec::readFile(filePath, reopened, error), qPrintable(error));
    QCOMPARE(reopened.items.at(0).serializedProperties.value(QStringLiteral("cornerRadius")).toInt(), 12);
}

void StyleDocumentSessionTest::saveWithoutFileFails() {
    StyleDocumentSession session;
    QString error;
    QVERIFY(!session.save(error));
    QVERIFY(!error.isEmpty());
    QVERIFY(session.document().filePath.isEmpty());
    QVERIFY(!session.document().modified);
}

void StyleDocumentSessionTest::documentNameFollowsFileName() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    StyleDocumentSession session;
    QString error;
    QVERIFY2(session.saveTo(directory.filePath(QStringLiteral("button theme.json")), error), qPrintable(error));
    QCOMPARE(session.document().name, QStringLiteral("button theme"));
}

void StyleDocumentSessionTest::migrateCompatibleProperties() {
    using animatedwidgets::styleeditor::StyleProperty;
    using animatedwidgets::styleeditor::StylePropertyType;

    int oldCalls = 0;
    StyleProperty radius;
    radius.name = QStringLiteral("cornerRadius");
    radius.type = StylePropertyType::Integer;
    radius.value = 12;
    radius.apply = [&oldCalls](const QVariant&) { ++oldCalls; };

    StyleProperty alignment;
    alignment.name = QStringLiteral("alignment");
    alignment.type = StylePropertyType::Enum;
    alignment.value = QStringLiteral("Right");

    StyleProperty shape;
    shape.name = QStringLiteral("shape");
    shape.type = StylePropertyType::Enum;
    shape.value = QStringLiteral("Circle");

    StyleProperty width;
    width.name = QStringLiteral("borderWidth");
    width.type = StylePropertyType::Text;
    width.value = QStringLiteral("incompatible");
    const QList<StyleProperty> previous{radius, alignment, shape, width};

    int newCalls = 0;
    int appliedRadius = -1;
    radius.value = 4;
    radius.defaultValue = 4;
    radius.apply = [&newCalls, &appliedRadius](const QVariant& value) {
        ++newCalls;
        appliedRadius = value.toInt();
    };
    alignment.value = QStringLiteral("Left");
    alignment.enumNames = QStringList{QStringLiteral("Left"), QStringLiteral("Right")};
    shape.value = QStringLiteral("Rectangle");
    shape.enumNames = QStringList{QStringLiteral("Rectangle")};
    width.type = StylePropertyType::Integer;
    width.value = 1;

    StyleProperty spacing;
    spacing.name = QStringLiteral("spacing");
    spacing.type = StylePropertyType::Integer;
    spacing.value = 8;
    QList<StyleProperty> properties{radius, alignment, shape, width, spacing};
    StyleDocumentCodec::applyCompatibleProperties(properties, previous);

    QCOMPARE(properties.at(0).value.toInt(), 12);
    QCOMPARE(properties.at(0).defaultValue.toInt(), 4);
    QCOMPARE(properties.at(1).value.toString(), QStringLiteral("Right"));
    QCOMPARE(properties.at(2).value.toString(), QStringLiteral("Rectangle"));
    QCOMPARE(properties.at(3).value.toInt(), 1);
    QCOMPARE(properties.at(4).value.toInt(), 8);
    QCOMPARE(appliedRadius, 12);
    QCOMPARE(newCalls, 1);
    QCOMPARE(oldCalls, 0);
    QCOMPARE(previous.at(0).value.toInt(), 12);
}

void StyleDocumentSessionTest::unsetAndTransparentColorsRoundTrip() {
    using animatedwidgets::styleeditor::StyleProperty;
    using animatedwidgets::styleeditor::StylePropertyType;

    StyleProperty automatic;
    automatic.name = QStringLiteral("backgroundHover");
    automatic.type = StylePropertyType::Color;
    automatic.value = QColor();

    StyleProperty transparent = automatic;
    transparent.name = QStringLiteral("backgroundNormal");
    transparent.value = QColor(24, 48, 96, 0);
    const QJsonObject stored = StyleDocumentCodec::serializeProperties({automatic, transparent});
    QVERIFY(stored.value(automatic.name).isNull());
    QCOMPARE(stored.value(transparent.name).toString(), QStringLiteral("#00183060"));

    int calls = 0;
    QColor applied(Qt::white);
    automatic.value = QColor(Qt::blue);
    automatic.apply = [&calls, &applied](const QVariant& value) {
        ++calls;
        applied = value.value<QColor>();
    };
    transparent.value = QColor(Qt::white);
    QList<StyleProperty> properties{automatic, transparent};
    StyleDocumentCodec::applySerializedProperties(properties, stored);
    QVERIFY(!properties.at(0).value.value<QColor>().isValid());
    QVERIFY(!applied.isValid());
    QCOMPARE(calls, 1);
    QCOMPARE(properties.at(1).value.value<QColor>(), QColor(24, 48, 96, 0));

    properties[0].value = QColor(Qt::blue);
    StyleDocumentCodec::applySerializedProperties(properties, {});
    QCOMPARE(properties.at(0).value.value<QColor>(), QColor(Qt::blue));
}

void StyleDocumentSessionTest::sparseCodeExportAndReset() {
    using animatedwidgets::styleeditor::StyleProperty;
    using animatedwidgets::styleeditor::StylePropertyType;

    StyleProperty radius;
    radius.name = QStringLiteral("cornerRadius");
    radius.type = StylePropertyType::Integer;
    radius.value = 4;
    radius.defaultValue = 4;
    radius.apply = [](const QVariant&) {};
    radius.codeExpression = [](const QVariant& value) { return QString::number(value.toInt()); };

    StyleProperty duration = radius;
    duration.name = QStringLiteral("animationDuration");
    duration.value = 300;
    duration.defaultValue = 300;

    StyleEditorItem item;
    item.displayName = QStringLiteral("Primary");
    item.typeName = QStringLiteral("animatedwidgets::FilledButton");
    item.properties = {radius, duration};
    const QString defaultCode = QStringLiteral("// Primary\nauto* widget = new animatedwidgets::FilledButton(parent);\n");
    QCOMPARE(StyleCodeGenerator::generate(item), defaultCode);

    item.properties[0].value = 12;
    QCOMPARE(StyleCodeGenerator::generate(item), defaultCode + QStringLiteral("widget->setCornerRadius(12);\n"));
    item.properties[0].value = item.properties.at(0).defaultValue;
    QCOMPARE(StyleCodeGenerator::generate(item), defaultCode);

    item.properties[0].defaultValue = QVariant();
    QCOMPARE(StyleCodeGenerator::generate(item), defaultCode + QStringLiteral("widget->setCornerRadius(4);\n"));
}

void StyleDocumentSessionTest::codeExportPreservesExplicitColors() {
    using animatedwidgets::styleeditor::StyleProperty;
    using animatedwidgets::styleeditor::StylePropertyType;

    StyleProperty background;
    background.name = QStringLiteral("backgroundHover");
    background.type = StylePropertyType::Color;
    background.value = QColor();
    background.defaultValue = QColor();
    background.apply = [](const QVariant&) {};
    background.codeExpression = [](const QVariant& value) {
        const QColor color = value.value<QColor>();
        return color.isValid() ? QStringLiteral("QColor(\"%1\")").arg(color.name(QColor::HexArgb)) : QStringLiteral("QColor()");
    };

    StyleEditorItem item;
    item.properties = {background};
    QVERIFY(!StyleCodeGenerator::generate(item).contains(QStringLiteral("setBackgroundHover")));

    QJsonObject stored;
    stored.insert(background.name, QStringLiteral("#00000000"));
    StyleDocumentCodec::applySerializedProperties(item.properties, stored);
    QVERIFY(StyleCodeGenerator::generate(item).contains(QStringLiteral("widget->setBackgroundHover(QColor(\"#00000000\"));")));

    item.properties[0].defaultValue = QColor(Qt::blue);
    stored.insert(background.name, QJsonValue(QJsonValue::Null));
    StyleDocumentCodec::applySerializedProperties(item.properties, stored);
    QVERIFY(StyleCodeGenerator::generate(item).contains(QStringLiteral("widget->setBackgroundHover(QColor());")));
}

void StyleDocumentSessionTest::widgetStyleSheetRoundTrip() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    StyleEditorItem item;
    item.id = QStringLiteral("primary");
    item.displayName = QStringLiteral("Primary");
    item.widgetTypeId = QStringLiteral("examplebutton");
    item.typeName = QStringLiteral("ExampleButton");
    item.styleSheet = QStringLiteral("QPushButton {\n    image: url(\":/icons/edit.svg\");\n}");

    StyleDocumentItem other;
    other.id = QStringLiteral("secondary");
    other.widgetTypeId = item.widgetTypeId;
    StyleDocument document;
    document.items = {item, other};

    QString error;
    const QString path = directory.filePath(QStringLiteral("styles.json"));
    QVERIFY2(StyleDocumentCodec::writeFile(path, document, error), qPrintable(error));
    StyleDocument reopened;
    QVERIFY2(StyleDocumentCodec::readFile(path, reopened, error), qPrintable(error));
    QCOMPARE(reopened.items.size(), 2);
    QCOMPARE(reopened.items.first().styleSheet, item.styleSheet);
    QVERIFY(reopened.items.last().styleSheet.isEmpty());

    const QString code = StyleCodeGenerator::generate(item);
    QVERIFY(code.contains(QStringLiteral("widget->setStyleSheet(")));
    QVERIFY(code.contains(QStringLiteral("QPushButton {\\n")));
    QVERIFY(code.contains(QStringLiteral("url(\\\":/icons/edit.svg\\\");")));
    item.styleSheet.clear();
    QVERIFY(!StyleCodeGenerator::generate(item).contains(QStringLiteral("setStyleSheet")));
}

void StyleDocumentSessionTest::duplicateLegacyItemIdsAreRepaired() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    StyleDocument document;
    StyleDocumentItem item;
    item.widgetTypeId = QStringLiteral("filledbutton");
    item.displayName = QStringLiteral("First");
    document.items.append(item);
    item.displayName = QStringLiteral("Second");
    document.items.append(item);
    item.id = QStringLiteral("distinct");
    document.items.append(item);

    QString error;
    const QString path = directory.filePath(QStringLiteral("styles.json"));
    QVERIFY2(StyleDocumentCodec::writeFile(path, document, error), qPrintable(error));
    QVERIFY2(StyleDocumentCodec::readFile(path, document, error), qPrintable(error));
    QCOMPARE(document.items.at(0).id, QStringLiteral("filledbutton"));
    const QString repairedId = document.items.at(1).id;
    QVERIFY(!repairedId.isEmpty());
    QVERIFY(repairedId != document.items.at(0).id);
    QCOMPARE(document.items.at(1).displayName, QStringLiteral("Second"));
    QCOMPARE(document.items.at(2).id, QStringLiteral("distinct"));

    QVERIFY2(StyleDocumentCodec::writeFile(path, document, error), qPrintable(error));
    QVERIFY2(StyleDocumentCodec::readFile(path, document, error), qPrintable(error));
    QCOMPARE(document.items.at(1).id, repairedId);
}

void StyleDocumentSessionTest::legacyIconHintsAreSplit() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    StyleDocument document;
    StyleDocumentItem item;
    item.widgetTypeId = QStringLiteral("passwordlineedit");
    item.serializedProperties = {{QStringLiteral("iconHint"), true}, {QStringLiteral("trailingIconHint"), false}};
    document.items.append(item);
    item.widgetTypeId = QStringLiteral("compositecombobox");
    item.serializedProperties = {{QStringLiteral("editor.iconHint"), true}};
    document.items.append(item);
    item.widgetTypeId = QStringLiteral("multiselectcombobox");
    item.serializedProperties = {{QStringLiteral("iconHint"), true}};
    document.items.append(item);
    item.widgetTypeId = QStringLiteral("spinbox");
    document.items.append(item);

    QString error;
    const QString path = directory.filePath(QStringLiteral("styles.json"));
    QVERIFY2(StyleDocumentCodec::writeFile(path, document, error), qPrintable(error));
    QVERIFY2(StyleDocumentCodec::readFile(path, document, error), qPrintable(error));
    QCOMPARE(document.items.size(), 4);
    const QJsonObject input = {{QStringLiteral("leadingIconHint"), true}, {QStringLiteral("trailingIconHint"), false}};
    QCOMPARE(document.items.at(0).serializedProperties, input);
    const QJsonObject combo = {{QStringLiteral("editor.itemIconHint"), true}, {QStringLiteral("editor.arrowIconHint"), true}};
    QCOMPARE(document.items.at(1).serializedProperties, combo);
    const QJsonObject multi = {{QStringLiteral("tagIconHint"), true}, {QStringLiteral("clearIconHint"), true},
                               {QStringLiteral("arrowIconHint"), true}, {QStringLiteral("popupIconHint"), true}};
    QCOMPARE(document.items.at(2).serializedProperties, multi);
    const QJsonObject spin = {{QStringLiteral("iconHint"), true}};
    QCOMPARE(document.items.at(3).serializedProperties, spin);
}

void StyleDocumentSessionTest::previewSettingsRoundTrip() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    StyleDocument document;
    StyleDocumentItem item;
    item.id = QStringLiteral("primary");
    item.widgetTypeId = QStringLiteral("filledbutton");
    item.displayName = QStringLiteral("Primary");
    document.items.append(item);
    QVERIFY(!StyleDocumentCodec::toJson(document).contains(QStringLiteral("preview")));
    QVERIFY(!StyleDocumentCodec::toJson(document).value(QStringLiteral("items")).toArray().first().toObject().contains(QStringLiteral("preview")));

    document.items[0].previewSettings.size = QSize(240, 56);
    document.items[0].previewSettings.widthAuto = true;
    document.previewBackground = QColor(24, 48, 96, 0);
    item.id = QStringLiteral("secondary");
    item.previewSettings.size = QSize(180, 40);
    document.items.append(item);
    const QJsonObject json = StyleDocumentCodec::toJson(document);
    QCOMPARE(json.value(QStringLiteral("preview")).toObject().value(QStringLiteral("background")).toString(), QStringLiteral("#00183060"));
    for (const QJsonValue& value : json.value(QStringLiteral("items")).toArray())
        QVERIFY(!value.toObject().value(QStringLiteral("preview")).toObject().contains(QStringLiteral("background")));

    StyleDocumentSession session;
    session.updateContent(document);
    QVERIFY(session.document().modified);
    QString error;
    const QString path = directory.filePath(QStringLiteral("preview.json"));
    QVERIFY2(session.saveTo(path, error), qPrintable(error));

    StyleDocumentSession reopened;
    QVERIFY2(reopened.open(path, error), qPrintable(error));
    QCOMPARE(reopened.document().items.first().previewSettings.size, QSize(-1, 56));
    QCOMPARE(reopened.document().previewBackground, QColor(24, 48, 96, 0));
    QCOMPARE(reopened.document().items.at(1).previewSettings.size, QSize(180, 40));
    QVERIFY(reopened.document().items.first().previewSettings.widthAuto);
    QVERIFY(!reopened.document().items.first().previewSettings.heightAuto);

    StyleEditorItem editorItem;
    static_cast<StyleDocumentItem&>(editorItem) = reopened.document().items.first();
    editorItem.typeName = QStringLiteral("ExampleButton");
    QVERIFY(!StyleCodeGenerator::generate(editorItem).contains(QStringLiteral("widget->set")));

    document = reopened.document();
    document.previewBackground = QColor();
    QSignalSpy changes(&reopened, &StyleDocumentSession::metadataChanged);
    reopened.updateContent(document);
    QVERIFY(reopened.document().modified);
    QCOMPARE(changes.count(), 1);
    reopened.updateContent(document);
    QCOMPARE(changes.count(), 1);
    QVERIFY2(reopened.saveTo(path, error), qPrintable(error));
    QVERIFY2(session.open(path, error), qPrintable(error));
    QVERIFY(!session.document().previewBackground.isValid());
    QVERIFY(!StyleDocumentCodec::toJson(session.document()).contains(QStringLiteral("preview")));
    QCOMPARE(session.document().items.first().previewSettings.size, QSize(-1, 56));

    document.items[0].previewSettings = {};
    reopened.updateContent(document);
    QVERIFY2(reopened.saveTo(path, error), qPrintable(error));
    QVERIFY2(session.open(path, error), qPrintable(error));
    QVERIFY(!session.document().items.first().previewSettings.size.isValid());
    QVERIFY(!session.document().items.first().previewSettings.widthAuto);
    QVERIFY(!session.document().items.first().previewSettings.heightAuto);
}

void StyleDocumentSessionTest::legacyPreviewBackground_data() {
    QTest::addColumn<QJsonObject>("sharedPreview");
    QTest::addColumn<QColor>("expected");

    QTest::newRow("first-valid-legacy-background") << QJsonObject() << QColor(24, 48, 96, 0);
    QTest::newRow("shared-background-takes-precedence")
        << QJsonObject{{QStringLiteral("background"), QStringLiteral("#ff112233")}} << QColor(QStringLiteral("#ff112233"));
    QTest::newRow("explicit-theme-takes-precedence")
        << QJsonObject{{QStringLiteral("background"), QJsonValue(QJsonValue::Null)}} << QColor();
}

void StyleDocumentSessionTest::legacyPreviewBackground() {
    QFETCH(QJsonObject, sharedPreview);
    QFETCH(QColor, expected);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    StyleDocument document;
    for (int index = 0; index < 3; ++index) {
        StyleDocumentItem item;
        item.id = QString::number(index);
        item.widgetTypeId = QStringLiteral("filledbutton");
        document.items.append(item);
    }
    QJsonObject root = StyleDocumentCodec::toJson(document);
    root.insert(QStringLiteral("preview"), sharedPreview);
    QJsonArray items = root.value(QStringLiteral("items")).toArray();
    const QStringList backgrounds = {QStringLiteral("invalid"), QStringLiteral("#00183060"), QStringLiteral("#ffabcdef")};
    for (int index = 0; index < items.size(); ++index) {
        QJsonObject item = items.at(index).toObject();
        item.insert(QStringLiteral("preview"), QJsonObject{{QStringLiteral("background"), backgrounds.at(index)}});
        items[index] = item;
    }
    root.insert(QStringLiteral("items"), items);

    const QString path = directory.filePath(QStringLiteral("legacy.json"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray contents = QJsonDocument(root).toJson();
    QCOMPARE(file.write(contents), qint64(contents.size()));
    file.close();

    QString error;
    QVERIFY2(StyleDocumentCodec::readFile(path, document, error), qPrintable(error));
    QCOMPARE(document.previewBackground, expected);
    QVERIFY(!document.modified);
    for (const QJsonValue& value : StyleDocumentCodec::toJson(document).value(QStringLiteral("items")).toArray())
        QVERIFY(!value.toObject().contains(QStringLiteral("preview")));
}

void StyleDocumentSessionTest::previewSizeFallback() {
    QCOMPARE(StylePreviewUtils::resolveSize(QSize(220, 60), QSize(150, 42), QSize(80, 30)), QSize(220, 60));
    QCOMPARE(StylePreviewUtils::resolveSize({}, QSize(150, 42), QSize(80, 30)), QSize(150, 42));
    QCOMPARE(StylePreviewUtils::resolveSize({}, {}, QSize(80, 30)), QSize(80, 30));
    QCOMPARE(StylePreviewUtils::resolveSize({}, {}, {}), QSize(150, 42));
    QCOMPARE(StylePreviewUtils::resolveSize(QSize(9000, 7000), {}, {}), QSize(4096, 4096));
    QCOMPARE(StylePreviewUtils::resolveSize(QSize(220, 60), QSize(150, 42), QSize(80, 30), true, false), QSize(80, 60));
    QCOMPARE(StylePreviewUtils::resolveSize(QSize(220, 60), QSize(150, 42), QSize(80, 30), false, true), QSize(220, 30));
}

QTEST_APPLESS_MAIN(StyleDocumentSessionTest)

#include "tststyledocumentsession.moc"

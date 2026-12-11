#include "animatedwidgets/styleeditor/api/styleeditorplugin.h"
#include "../styleeditor/plugins/stylepluginregistry.h"
#include "../styleeditor/preview/stylepreviewcatalog.h"

#include <QDir>
#include <QLibrary>
#include <QPluginLoader>
#include <QSet>
#include <QtTest>

class StylePluginRegistryTest : public QObject {
    Q_OBJECT

private slots:
    void independentPluginCatalogs();
    void displayOrder();
};

void StylePluginRegistryTest::independentPluginCatalogs() {
    QVERIFY(StylePreviewCatalog::findType(QStringLiteral("filledbutton")));
    QVERIFY(!StylePreviewCatalog::findType(QStringLiteral("external.example")));

    const QMap<QString, int> expected = {{QStringLiteral("animatedwidgets.buttons"), 8},    {QStringLiteral("animatedwidgets.labels"), 5},
                                         {QStringLiteral("animatedwidgets.selections"), 2},
                                         {QStringLiteral("animatedwidgets.switches"), 1},   {QStringLiteral("animatedwidgets.progressbars"), 2},
                                         {QStringLiteral("animatedwidgets.sliders"), 3},    {QStringLiteral("animatedwidgets.inputs"), 13},
                                         {QStringLiteral("animatedwidgets.scrollbars"), 2},
                                         {QStringLiteral("animatedwidgets.comboboxes"), 7},
                                         {QStringLiteral("animatedwidgets.calendars"), 9},  {QStringLiteral("animatedwidgets.popups"), 4},
                                         {QStringLiteral("animatedwidgets.containers"), 1}};
    QSet<QString> loaded;
    QSet<QString> typeIds;
    const QDir directory(QString::fromUtf8(STYLE_PLUGIN_DIRECTORY));
    for (const QString& file : directory.entryList(QDir::Files)) {
        if (!QLibrary::isLibrary(file))
            continue;
        QPluginLoader loader(directory.absoluteFilePath(file));
        if (loader.metaData().value(QStringLiteral("IID")).toString() != QString::fromLatin1(ANIMATEDWIDGETS_STYLE_EDITOR_PLUGIN_IID))
            continue;
        auto* plugin = qobject_cast<animatedwidgets::styleeditor::StyleEditorPlugin*>(loader.instance());
        QVERIFY2(plugin, qPrintable(loader.errorString()));
        QVERIFY(expected.contains(plugin->pluginId()));
        QVERIFY(!loaded.contains(plugin->pluginId()));
        loaded.insert(plugin->pluginId());
        const auto types = plugin->widgetTypes();
        QCOMPARE(int(types.size()), expected.value(plugin->pluginId()));
        for (const auto& type : types) {
            QVERIFY(!typeIds.contains(type.id));
            QVERIFY(!type.id.isEmpty());
            QVERIFY(!type.name.isEmpty());
            QVERIFY(!type.category.isEmpty());
            QVERIFY(type.typeName.startsWith(QStringLiteral("animatedwidgets::")));
            QVERIFY(type.suggestedSize.isValid());
            QVERIFY(type.create);
            QVERIFY(type.properties);
            const auto* previewType = StylePreviewCatalog::findType(type.id);
            QVERIFY2(previewType, qPrintable(type.id));
            QCOMPARE(previewType->typeName, type.typeName);
            QCOMPARE(previewType->suggestedSize, type.suggestedSize);
            QVERIFY(previewType->create && previewType->properties);
            typeIds.insert(type.id);
        }
    }
    QCOMPARE(int(loaded.size()), int(expected.size()));
    QCOMPARE(int(typeIds.size()), 57);
    QVERIFY(typeIds.contains(QStringLiteral("cardbox")));
    QVERIFY(typeIds.contains(QStringLiteral("progressbar")));
    QVERIFY(typeIds.contains(QStringLiteral("progressbar2")));
    QVERIFY(typeIds.contains(QStringLiteral("slider")));
    QVERIFY(typeIds.contains(QStringLiteral("slider2")));
    QVERIFY(typeIds.contains(QStringLiteral("rangeslider")));
    QVERIFY(typeIds.contains(QStringLiteral("multilinelabel")));
    QVERIFY(typeIds.contains(QStringLiteral("marqueelabel")));
    QVERIFY(typeIds.contains(QStringLiteral("tagwidget")));
    QVERIFY(typeIds.contains(QStringLiteral("textedit")));
    QVERIFY(typeIds.contains(QStringLiteral("textbrowser")));
    QVERIFY(typeIds.contains(QStringLiteral("verticalscrollbar")));
    QVERIFY(typeIds.contains(QStringLiteral("horizontalscrollbar")));
}

void StylePluginRegistryTest::displayOrder() {
    StylePluginRegistry registry;
    registry.load(QString::fromUtf8(STYLE_PLUGIN_DIRECTORY));
    const auto& types = registry.widgetTypes();
    QCOMPARE(int(types.size()), 57);
    const auto* tag = registry.findType(QStringLiteral("tagwidget"));
    QVERIFY(tag);
    QCOMPARE(tag->category, QStringLiteral("Labels"));
    const QList<QPair<QString, double>> expected = {
        {QStringLiteral("Buttons"), 100.0},
        {QStringLiteral("Labels"), 150.0},
        {QStringLiteral("Selections"), 200.0},
        {QStringLiteral("Switches"), 300.0},
        {QStringLiteral("Inputs"), 400.0},
        {QStringLiteral("Combo boxes"), 500.0},
        {QStringLiteral("Sliders"), 600.0},
        {QStringLiteral("Scrollbars"), 650.0},
        {QStringLiteral("Progress bars"), 700.0},
        {QStringLiteral("Calendars"), 900.0},
        {QStringLiteral("Popups"), 1000.0},
        {QStringLiteral("Containers"), 1100.0}
    };
    int categoryIndex = -1;
    QString category;
    double order = 0.0;
    for (const auto& type : types) {
        if (type.category != category) {
            ++categoryIndex;
            QVERIFY(categoryIndex < expected.size());
            QCOMPARE(type.category, expected.at(categoryIndex).first);
            QCOMPARE(type.categoryOrder, expected.at(categoryIndex).second);
            category = type.category;
            order = 0.0;
        }
        QVERIFY(type.order > order);
        order = type.order;
        QCOMPARE(registry.findType(type.id), &type);
    }
    QCOMPARE(categoryIndex + 1, int(expected.size()));
}

QTEST_GUILESS_MAIN(StylePluginRegistryTest)

#include "tststylepluginregistry.moc"

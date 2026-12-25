#include "stylepreviewworker.h"

#include "stylepreviewcanvas.h"
#include "stylepreviewcatalog.h"
#include "stylepreviewchannel.h"
#include "stylepreviewprotocol.h"
#include "../utils/stylecodegenerator.h"
#include "../utils/styledocumentcodec.h"
#include "../utils/stylepreviewutils.h"
#include "../utils/styleresourceutils.h"

#include "animatedwidgets/effects/sheeneffect.h"
#include "animatedwidgets/effects/spotlighteffect.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/style/surfacefill.h"
#include "animatedwidgets/styleeditor/utils/stylepropertystateutils.h"

#include <QApplication>
#include <QLocalSocket>
#include <QSet>
#include <QTimer>
#include <QWindow>

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyStateUtils;
using animatedwidgets::styleeditor::StylePropertyType;

namespace {

const QLatin1String kEffectsGroupPrefix("Effects/");

QString effectGroupKey(const StyleProperty& property) {
    if (!property.group.startsWith(kEffectsGroupPrefix))
        return {};
    return property.group.mid(kEffectsGroupPrefix.size()).trimmed();
}

void clearPreviewEffectOverrides(QWidget* preview, const QString& effectKey) {
    if (!preview || effectKey.isEmpty())
        return;
    auto* effects = preview->findChild<animatedwidgets::SurfaceEffects*>(QString(), Qt::FindDirectChildrenOnly);
    if (!effects)
        return;
    if (effectKey == QLatin1String("Glass"))
        effects->clearGlassOverrides();
    else if (effectKey == QLatin1String("Sheen"))
        effects->resetOverride<animatedwidgets::SheenEffect>();
    else if (effectKey == QLatin1String("Spotlight"))
        effects->resetOverride<animatedwidgets::SpotlightEffect>();
    else
        effects->resetOverride(effectKey.toLower());
}

} // namespace

StylePreviewWorker::StylePreviewWorker(QObject* parent)
    : QObject(parent)
    , m_canvas(std::make_unique<StylePreviewCanvas>())
{
    m_canvas->setAttribute(Qt::WA_DontShowOnScreen, true);
}

StylePreviewWorker::StylePreviewWorker(const QString& serverName, const QString& token)
    : m_canvas(std::make_unique<StylePreviewCanvas>())
{
    auto* socket = new QLocalSocket;
    m_channel = new StylePreviewChannel(socket, this);
    connect(socket, &QLocalSocket::connected, this, [this, token] {
        QJsonObject hello;
        hello.insert(QStringLiteral("type"), QStringLiteral("hello"));
        hello.insert(QStringLiteral("token"), token);
        hello.insert(QStringLiteral("windowId"), QString::number(static_cast<qulonglong>(m_canvas->winId())));
        m_channel->send(hello);
    });
    connect(socket, &QLocalSocket::disconnected, qApp, &QApplication::quit);
    connect(m_channel, &StylePreviewChannel::failed, qApp, &QApplication::quit);
    connect(m_channel, &StylePreviewChannel::messageReceived, this, &StylePreviewWorker::receive);
    QTimer::singleShot(15000, this, [socket] {
        if (socket->state() != QLocalSocket::ConnectedState)
            QApplication::quit();
    });
    socket->connectToServer(serverName);
}

StylePreviewWorker::~StylePreviewWorker() = default;

StylePreviewCanvas* StylePreviewWorker::previewCanvas() const {
    return m_canvas.get();
}

QWidget* StylePreviewWorker::previewWidget() const {
    return m_preview.data();
}

void StylePreviewWorker::receive(const QJsonObject& message) {
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("shutdown"))
        QApplication::quit();
    else if (type == QStringLiteral("attached"))
        attachWindow(message);
    else if (type == QStringLiteral("viewport"))
        resizeCanvas(message);
    else if (type == QStringLiteral("preview"))
        updatePreview(message);
}

void StylePreviewWorker::attachWindow(const QJsonObject& message) {
    if (m_hostWindow)
        return;

    bool valid = false;
    const qulonglong id = message.value(QStringLiteral("hostWindowId")).toString().toULongLong(&valid);
    if (!valid || id == 0 || static_cast<qulonglong>(static_cast<quintptr>(id)) != id
        || message.value(QStringLiteral("width")).toInt() <= 0 || message.value(QStringLiteral("height")).toInt() <= 0) {
        sendError(message, QStringLiteral("The editor returned an invalid preview host."));
        return;
    }

    m_hostWindow.reset(QWindow::fromWinId(static_cast<WId>(id)));
    if (!m_hostWindow) {
        sendError(message, QStringLiteral("This platform could not attach the preview to its host."));
        return;
    }

    // Keep the owning process aware of native parenting and size before the first QWidget show.
    m_canvas->windowHandle()->setParent(m_hostWindow.get());
    resizeCanvas(message);
}

void StylePreviewWorker::resizeCanvas(const QJsonObject& message) {
    if (!m_hostWindow)
        return;
    const QSize size(message.value(QStringLiteral("width")).toInt(), message.value(QStringLiteral("height")).toInt());
    if (!size.isEmpty())
        m_canvas->setGeometry(QRect(QPoint(), size));
}

bool StylePreviewWorker::createPreview(const QJsonObject& data) {
    const QString typeId = data.value(QStringLiteral("typeId")).toString();
    const auto* type = StylePreviewCatalog::findType(typeId);
    if (!type || !type->create || !type->properties)
        return false;

    delete m_preview.data();
    m_item = {};
    m_item.id = data.value(QStringLiteral("id")).toString();
    m_item.widgetTypeId = typeId;
    m_item.typeName = type->typeName;
    m_item.suggestedSize = type->suggestedSize;
    m_preview = type->create(m_canvas.get());
    if (!m_preview)
        return false;
    m_item.properties = type->properties(m_preview);
    m_defaultSizePolicy = m_preview->sizePolicy();
    m_defaultMinimumSize = m_preview->minimumSize();
    m_defaultMaximumSize = m_preview->maximumSize();
    m_canvas->addPreview(m_preview);
    return true;
}

bool StylePreviewWorker::updateResources(const QJsonObject& data) {
    if (data == m_resourceData)
        return false;
    m_resourceData = data;
    m_resources.projectDirectory = data.value(QStringLiteral("directory")).toString();
    m_resources.source = data.value(QStringLiteral("source")).toString();
    m_resources.qrcFiles.clear();
    for (const QJsonValue& file : data.value(QStringLiteral("qrcFiles")).toArray())
        m_resources.qrcFiles.append(file.toString());
    QString error;
    m_resourceEntries = StyleResourceUtils::scanAll(m_resources, error);
    return true;
}

void StylePreviewWorker::updatePreview(const QJsonObject& message) {
    if (!m_hostWindow) {
        sendError(message, QStringLiteral("The preview window has not been attached to its host."));
        return;
    }
    const QJsonObject reply = processPreviewRequest(message);
    if (!reply.isEmpty() && m_channel)
        m_channel->send(reply);
}

QJsonObject StylePreviewWorker::processPreviewRequest(const QJsonObject& message) {
    m_canvas->setBackground(QColor(message.value(QStringLiteral("background")).toString()),
                            QColor(message.value(QStringLiteral("themeBackground")).toString()));
    m_canvas->setBackgroundImage(message.value(QStringLiteral("backgroundImage")).toString());
    m_canvas->setBoundsOverlay(message.value(QStringLiteral("boundsVisible")).toBool(),
                               QColor(message.value(QStringLiteral("boundsColor")).toString()));
    if (message.contains(QStringLiteral("theme"))) {
        QString themeError;
        if (!m_canvas->applyThemeValue(message.value(QStringLiteral("theme")), &themeError))
            return makeErrorReply(message, themeError);
    }
    const QJsonObject data = message.value(QStringLiteral("item")).toObject();
    if (data.isEmpty()) {
        delete m_preview.data();
        m_item = {};
        m_defaultSizePolicy = {};
        m_defaultMinimumSize = {};
        m_defaultMaximumSize = {};
        return {};
    }
    const QString styleSheet = data.value(QStringLiteral("styleSheet")).toString();
    // Removing a stylesheet does not restore properties previously set by qproperty rules.
    const bool created = !m_preview || m_item.id != data.value(QStringLiteral("id")).toString()
        || m_item.widgetTypeId != data.value(QStringLiteral("typeId")).toString() || m_item.styleSheet != styleSheet;
    if (created && !createPreview(data)) {
        delete m_preview.data();
        m_item = {};
        m_defaultSizePolicy = {};
        m_defaultMinimumSize = {};
        m_defaultMaximumSize = {};
        return makeErrorReply(message, QStringLiteral("An isolated preview is unavailable for this widget type."));
    }
    if (!created) {
        m_preview->setSizePolicy(m_defaultSizePolicy);
        m_preview->setMinimumSize(m_defaultMinimumSize);
        m_preview->setMaximumSize(m_defaultMaximumSize);
    }
    m_item.displayName = data.value(QStringLiteral("name")).toString();
    m_item.styleSheet = styleSheet;
    if (created && !styleSheet.isEmpty())
        m_preview->setStyleSheet(m_preview->styleSheet() + QLatin1Char('\n') + styleSheet);
    const bool resourcesChanged = updateResources(message.value(QStringLiteral("resources")).toObject());

    QList<StyleProperty> values = m_item.properties;
    for (StyleProperty& property : values)
        property.apply = {};
    QList<StyleProperty> inherited;
    if (!StylePreviewProtocol::decodeProperties(data.value(QStringLiteral("inheritedProperties")).toArray(), inherited))
        return makeErrorReply(message, QStringLiteral("Could not transfer compatible properties to the new widget type."));
    StyleDocumentCodec::applyCompatibleProperties(values, inherited);
    if (inherited.isEmpty())
        StyleDocumentCodec::applySerializedProperties(values, data.value(QStringLiteral("properties")).toObject());

    // Identify effect groups where any previously overridden property returned to its default value so
    // explicit overrides can be cleared and remaining non-default overrides re-applied cleanly.
    QSet<QString> effectGroupsNeedingReapply;
    for (int index = 0; index < values.size(); ++index) {
        const QString effectKey = effectGroupKey(m_item.properties.at(index));
        if (effectKey.isEmpty())
            continue;
        const bool wasExplicit = !created && StylePropertyStateUtils::isExplicitOverride(m_item.properties.at(index));
        const bool nowExplicit = StylePropertyStateUtils::isExplicitOverride(values.at(index));
        if (wasExplicit && !nowExplicit)
            effectGroupsNeedingReapply.insert(effectKey);
    }
    for (const QString& effectKey : effectGroupsNeedingReapply)
        clearPreviewEffectOverrides(m_preview.data(), effectKey);

    for (int index = 0; index < values.size(); ++index) {
        StyleProperty& property = m_item.properties[index];
        const QString effectKey = effectGroupKey(property);
        const QVariant previousValue = property.value;
        const bool icon = property.type == StylePropertyType::Icon;
        const bool surfaceFill = property.type == StylePropertyType::SurfaceFill;

        if (!effectKey.isEmpty()) {
            property.value = values.at(index).value;
            const bool nowExplicit = StylePropertyStateUtils::isExplicitOverride(property);
            if (!nowExplicit)
                continue;
            const bool changed = created || effectGroupsNeedingReapply.contains(effectKey) || previousValue != property.value;
            if (!changed)
                continue;
            if (property.apply)
                property.apply(property.value);
            continue;
        }

        if (!created && property.value == values.at(index).value && !((icon || surfaceFill) && resourcesChanged))
            continue;
        property.value = values.at(index).value;
        if (property.apply) {
            QVariant value = property.value;
            if (icon) {
                value = StyleResourceUtils::resolve(m_resources, m_resourceEntries, property.value.toString());
            } else if (surfaceFill && !property.value.toString().isEmpty()) {
                bool ok = false;
                animatedwidgets::SurfaceFill fill = animatedwidgets::SurfaceFill::fromCssString(property.value.toString(), &ok);
                if (ok && fill.isImage() && !fill.imageSource().isEmpty()) {
                    const QString resolved = StyleResourceUtils::resolve(m_resources, m_resourceEntries, fill.imageSource());
                    if (!resolved.isEmpty()) {
                        fill.setImageSource(resolved);
                        value = fill.toCssString();
                    }
                }
            }
            property.apply(value);
        }
    }
    StylePreviewUtils::applyState(m_preview, message.value(QStringLiteral("state")).toInt(), m_item.properties);
    m_preview->ensurePolished();

    // Validate theme binding commits for newly created or updated preview widgets before reporting success.
    QString syncError;
    if (!m_canvas->syncPreviewBindings(&syncError))
        return makeErrorReply(message, syncError);

    if (created) {
        m_defaultMinimumSize = m_preview->minimumSize();
        m_defaultMaximumSize = m_preview->maximumSize();
    }
    m_defaultSizePolicy = m_preview->sizePolicy();

    const QJsonObject settings = message.value(QStringLiteral("settings")).toObject();
    const bool widthAuto = settings.value(QStringLiteral("widthAuto")).toBool();
    const bool heightAuto = settings.value(QStringLiteral("heightAuto")).toBool();
    const bool maxWidthAuto = settings.value(QStringLiteral("maxWidthAuto")).toBool(true);
    const bool maxHeightAuto = settings.value(QStringLiteral("maxHeightAuto")).toBool(true);
    const int requestedMaxWidth = settings.value(QStringLiteral("maxWidth")).toInt();
    const int requestedMaxHeight = settings.value(QStringLiteral("maxHeight")).toInt();
    const int rawMode = message.value(QStringLiteral("layoutMode")).toInt(static_cast<int>(StylePreviewLayoutMode::Fixed));
    const StylePreviewLayoutMode layoutMode = rawMode == static_cast<int>(StylePreviewLayoutMode::Layout)
        ? StylePreviewLayoutMode::Layout
        : StylePreviewLayoutMode::Fixed;

    const QSize hint = m_preview->sizeHint();
    const QSize size = StylePreviewUtils::resolveSize(QSize(settings.value(QStringLiteral("width")).toInt(), settings.value(QStringLiteral("height")).toInt()),
                                                     m_item.suggestedSize, hint, widthAuto, heightAuto);
    if (layoutMode == StylePreviewLayoutMode::Fixed) {
        const QSize targetMinSize(widthAuto ? m_defaultMinimumSize.width() : size.width(),
                                  heightAuto ? m_defaultMinimumSize.height() : size.height());
        const QSize targetMaxSize(widthAuto ? m_defaultMaximumSize.width() : size.width(),
                                  heightAuto ? m_defaultMaximumSize.height() : size.height());
        if (m_preview->minimumSize() != targetMinSize)
            m_preview->setMinimumSize(targetMinSize);
        if (m_preview->maximumSize() != targetMaxSize)
            m_preview->setMaximumSize(targetMaxSize);
        m_preview->setSizePolicy(widthAuto ? QSizePolicy::Preferred : QSizePolicy::Fixed,
                                 heightAuto ? QSizePolicy::Preferred : QSizePolicy::Fixed);
        m_preview->resize(size);
    } else {
        const int maxWidth = !maxWidthAuto && requestedMaxWidth > 0
            ? qBound(1, requestedMaxWidth, 4096)
            : m_defaultMaximumSize.width();
        const int maxHeight = !maxHeightAuto && requestedMaxHeight > 0
            ? qBound(1, requestedMaxHeight, 4096)
            : m_defaultMaximumSize.height();
        const int minWidth = qMin(widthAuto ? m_defaultMinimumSize.width() : size.width(), maxWidth);
        const int minHeight = qMin(heightAuto ? m_defaultMinimumSize.height() : size.height(), maxHeight);
        const QSize targetMinSize(minWidth, minHeight);
        const QSize targetMaxSize(maxWidth, maxHeight);
        if (m_preview->minimumSize() != targetMinSize)
            m_preview->setMinimumSize(targetMinSize);
        if (m_preview->maximumSize() != targetMaxSize)
            m_preview->setMaximumSize(targetMaxSize);
        m_preview->setSizePolicy(m_defaultSizePolicy);
    }
    m_canvas->setLayoutMode(layoutMode);
    m_preview->show();
    m_canvas->show();
    m_canvas->refreshLayout();

    const QSize minimumCanvasSize = layoutMode == StylePreviewLayoutMode::Fixed
        ? size
        : m_canvas->minimumLayoutSize();

    QJsonObject reply;
    reply.insert(QStringLiteral("type"), QStringLiteral("updated"));
    reply.insert(QStringLiteral("revision"), message.value(QStringLiteral("revision")));
    reply.insert(QStringLiteral("itemId"), m_item.id);
    reply.insert(QStringLiteral("width"), minimumCanvasSize.width());
    reply.insert(QStringLiteral("height"), minimumCanvasSize.height());
    reply.insert(QStringLiteral("hintWidth"), hint.width());
    reply.insert(QStringLiteral("hintHeight"), hint.height());
    reply.insert(QStringLiteral("properties"), StylePreviewProtocol::encodeProperties(m_item.properties));
    const StyleCodePreview code = StyleCodeGenerator::generatePreview(m_item, m_resources.projectDirectory, m_preview.data());
    reply.insert(QStringLiteral("code"), QJsonObject{
        {QStringLiteral("cpp"), code.cpp},
        {QStringLiteral("mixedCpp"), code.mixedCpp},
        {QStringLiteral("styleSheet"), code.styleSheet}
    });
    return reply;
}

QJsonObject StylePreviewWorker::makeErrorReply(const QJsonObject& request, const QString& error) {
    QJsonObject reply;
    reply.insert(QStringLiteral("type"), QStringLiteral("error"));
    reply.insert(QStringLiteral("revision"), request.value(QStringLiteral("revision")));
    reply.insert(QStringLiteral("message"), error);
    return reply;
}

void StylePreviewWorker::sendError(const QJsonObject& request, const QString& error) {
    if (m_channel)
        m_channel->send(makeErrorReply(request, error));
}

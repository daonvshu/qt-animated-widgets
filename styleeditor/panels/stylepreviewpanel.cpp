#include "stylepreviewpanel.h"

#include "../dialogs/colorpickerdialog.h"
#include "../dialogs/stylesheetpopup.h"
#include "../preview/stylepreviewclient.h"
#include "../preview/stylepreviewprotocol.h"
#include "../settings/styleeditorsettings.h"
#include "../utils/styledocumentcodec.h"
#include "../utils/stylepreviewutils.h"

#include "animatedwidgets/scrollbars/scrollbar.h"
#include "animatedwidgets/utils/smoothscrolling.h"

#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonArray>
#include <QScopedValueRollback>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QWindow>

StylePreviewPanel::StylePreviewPanel(QWidget* parent)
    : QWidget(parent)
{
    createLayout();
}

StylePreviewPanel::~StylePreviewPanel() {
    // Detach the foreign window before the panel's container is destroyed.
    m_client->stop();
    disconnect(m_client, nullptr, this, nullptr);
}

void StylePreviewPanel::createLayout() {
    ui.setupUi(this);
    m_layoutReady = true;
    for (aw::SpinBox* spin : {ui.previewWidthSpin, ui.previewHeightSpin, ui.previewMaxWidthSpin, ui.previewMaxHeightSpin}) {
        spin->setStepButtonSize(QSize(14, 10));
        spin->setStepButtonRightMargin(2);
        spin->setStepIconSize(QSize(8, 8));
        spin->setIconHint(true);
    }
    animatedwidgets::ScrollBar::installOn(*ui.previewScrollArea);
    animatedwidgets::SmoothScrolling::install(ui.previewScrollArea);
    ui.previewScrollArea->viewport()->setAutoFillBackground(false);
    ui.previewHost->setAutoFillBackground(false);

    m_layoutMode = StyleEditorSettings::previewLayoutMode();
    {
        const QScopedValueRollback<bool> updating(m_updatingLayoutMode, true);
        ui.previewLayoutCombo->setCurrentIndex(static_cast<int>(m_layoutMode));
    }

    m_boundsVisible = StyleEditorSettings::showPreviewBounds();
    m_boundsColor = StyleEditorSettings::previewBoundsColor();
    {
        const QSignalBlocker blocker(ui.previewBoundsSwitch);
        ui.previewBoundsSwitch->setChecked(m_boundsVisible);
    }

    const QString savedBackgroundImage = StyleEditorSettings::previewBackgroundImage();
    if (!savedBackgroundImage.isEmpty()) {
        const QFileInfo info(savedBackgroundImage);
        if (info.exists() && info.isFile() && QImageReader(savedBackgroundImage).canRead())
            m_backgroundImagePath = savedBackgroundImage;
    }

    updateLayoutModeControls();

    m_client = new StylePreviewClient(this);
    connect(m_client, &StylePreviewClient::starting, this, [this] { showStatus(QStringLiteral("Starting isolated preview..."), false); });
    connect(m_client, &StylePreviewClient::windowReady, this, &StylePreviewPanel::attachWindow);
    connect(m_client, &StylePreviewClient::windowClosing, this, &StylePreviewPanel::detachWindow);
    connect(m_client, &StylePreviewClient::updated, this, &StylePreviewPanel::receivePreview);
    connect(m_client, &StylePreviewClient::failed, this, [this](const QString& error) { showStatus(error, true); });

    setPreview(nullptr);
}

void StylePreviewPanel::setPreview(const StyleEditorItem* item, const StyleResourceSettings& resources) {
    const QString previousId = m_itemData.value(QStringLiteral("id")).toString();
    const QString previousType = m_itemData.value(QStringLiteral("typeId")).toString();
    m_resources = resources;
    m_itemData = {};
    if (item) {
        m_itemData.insert(QStringLiteral("id"), item->id);
        m_itemData.insert(QStringLiteral("typeId"), item->widgetTypeId);
        m_itemData.insert(QStringLiteral("name"), item->displayName);
        m_itemData.insert(QStringLiteral("styleSheet"), item->styleSheet);
        QJsonObject properties = item->serializedProperties;
        const QJsonObject values = StyleDocumentCodec::serializeProperties(item->properties);
        for (auto it = values.constBegin(); it != values.constEnd(); ++it)
            properties.insert(it.key(), it.value());
        m_itemData.insert(QStringLiteral("properties"), properties);
        m_itemData.insert(QStringLiteral("inheritedProperties"), StylePreviewProtocol::encodeProperties(item->inheritedProperties));
        m_settings = item->previewSettings;
        m_suggestedSize = item->suggestedSize;
    } else {
        m_settings = {};
        m_suggestedSize = {};
    }
    if (previousId != m_itemData.value(QStringLiteral("id")).toString()
        || previousType != m_itemData.value(QStringLiteral("typeId")).toString()) {
        ++m_generation;
        m_sizeHint = {};
    }

    QWidget* const controls[] = {ui.previewLayoutCombo, ui.previewWidthSpin, ui.previewHeightSpin,
                                ui.previewWidthAutoButton, ui.previewHeightAutoButton,
                                ui.previewMaxWidthSpin, ui.previewMaxHeightSpin,
                                ui.previewMaxWidthAutoButton, ui.previewMaxHeightAutoButton,
                                ui.previewBackgroundButton, ui.previewBoundsSwitch,
                                ui.stateCombo, ui.styleSheetButton, ui.resetPreviewButton};
    for (QWidget* control : controls)
        control->setEnabled(item != nullptr);
    if (item) {
        updateSize();
    } else {
        const QScopedValueRollback<bool> updating(m_updatingSize, true);
        ui.previewWidthSpin->clear();
        ui.previewHeightSpin->clear();
        ui.previewMaxWidthSpin->setMinimum(0);
        ui.previewMaxWidthSpin->setValue(0);
        ui.previewMaxHeightSpin->setMinimum(0);
        ui.previewMaxHeightSpin->setValue(0);
        ui.previewWidthAutoButton->setChecked(false);
        ui.previewHeightAutoButton->setChecked(false);
        ui.previewMaxWidthAutoButton->setChecked(true);
        ui.previewMaxHeightAutoButton->setChecked(true);
        showStatus(QStringLiteral("Select a widget style to preview."), false);
    }
    updateBackground();
    updateBackgroundImageControls();
    updateBoundsControls();
    requestPreview();
}

void StylePreviewPanel::updateSize() {
    if (m_itemData.isEmpty())
        return;
    const QScopedValueRollback<bool> updating(m_updatingSize, true);
    const QSize size = StylePreviewUtils::resolveSize(m_settings.size, m_suggestedSize, m_sizeHint,
                                                      m_settings.widthAuto, m_settings.heightAuto);
    ui.previewWidthSpin->setValue(size.width());
    ui.previewHeightSpin->setValue(size.height());
    ui.previewWidthAutoButton->setChecked(m_settings.widthAuto);
    ui.previewHeightAutoButton->setChecked(m_settings.heightAuto);
    ui.previewWidthSpin->setEnabled(!m_settings.widthAuto);
    ui.previewHeightSpin->setEnabled(!m_settings.heightAuto);

    const bool hasMaxWidth = m_settings.maxSize.width() > 0;
    const bool hasMaxHeight = m_settings.maxSize.height() > 0;
    ui.previewMaxWidthSpin->setMinimum(hasMaxWidth ? 1 : 0);
    ui.previewMaxWidthSpin->setValue(hasMaxWidth ? m_settings.maxSize.width() : 0);
    ui.previewMaxHeightSpin->setMinimum(hasMaxHeight ? 1 : 0);
    ui.previewMaxHeightSpin->setValue(hasMaxHeight ? m_settings.maxSize.height() : 0);
    ui.previewMaxWidthAutoButton->setChecked(m_settings.maxWidthAuto);
    ui.previewMaxHeightAutoButton->setChecked(m_settings.maxHeightAuto);
    ui.previewMaxWidthSpin->setEnabled(!m_settings.maxWidthAuto);
    ui.previewMaxHeightSpin->setEnabled(!m_settings.maxHeightAuto);
}

QJsonObject StylePreviewPanel::buildPreviewSnapshot() const {
    QJsonObject snapshot;
    snapshot.insert(QStringLiteral("item"), m_itemData);
    snapshot.insert(QStringLiteral("state"), ui.stateCombo->currentIndex());
    snapshot.insert(QStringLiteral("background"), m_background.isValid() ? m_background.name(QColor::HexArgb) : QString());
    snapshot.insert(QStringLiteral("backgroundImage"), m_backgroundImagePath);
    snapshot.insert(QStringLiteral("themeBackground"), m_themeBackground.isValid() ? m_themeBackground.name(QColor::HexArgb) : QString());
    if (!m_previewTheme.isUndefined())
        snapshot.insert(QStringLiteral("theme"), m_previewTheme);
    snapshot.insert(QStringLiteral("boundsVisible"), m_boundsVisible);
    snapshot.insert(QStringLiteral("boundsColor"), resolvedBoundsColor().name(QColor::HexArgb));
    snapshot.insert(QStringLiteral("layoutMode"), static_cast<int>(m_layoutMode));

    QJsonObject settings;
    settings.insert(QStringLiteral("width"), m_settings.size.width());
    settings.insert(QStringLiteral("height"), m_settings.size.height());
    settings.insert(QStringLiteral("widthAuto"), m_settings.widthAuto);
    settings.insert(QStringLiteral("heightAuto"), m_settings.heightAuto);
    settings.insert(QStringLiteral("maxWidth"), m_settings.maxSize.width());
    settings.insert(QStringLiteral("maxHeight"), m_settings.maxSize.height());
    settings.insert(QStringLiteral("maxWidthAuto"), m_settings.maxWidthAuto);
    settings.insert(QStringLiteral("maxHeightAuto"), m_settings.maxHeightAuto);
    snapshot.insert(QStringLiteral("settings"), settings);
    QJsonObject resources;
    resources.insert(QStringLiteral("directory"), m_resources.projectDirectory);
    resources.insert(QStringLiteral("source"), m_resources.source);
    resources.insert(QStringLiteral("qrcFiles"), QJsonArray::fromStringList(m_resources.qrcFiles));
    snapshot.insert(QStringLiteral("resources"), resources);
    return snapshot;
}

void StylePreviewPanel::requestPreview() {
    if (!m_client)
        return;
    m_client->request(buildPreviewSnapshot());
}

void StylePreviewPanel::attachWindow(quintptr windowId) {
    detachWindow();
    QWindow* window = QWindow::fromWinId(static_cast<WId>(windowId));
    if (!window) {
        m_client->stop();
        showStatus(QStringLiteral("This platform could not embed the preview window."), true);
        return;
    }
    m_foreignWindow = window;
    m_container = QWidget::createWindowContainer(window, ui.previewHost);
    m_container->hide();
    m_container->setAttribute(Qt::WA_NativeWindow);
    m_container->setFocusPolicy(Qt::StrongFocus);
    m_container->setMinimumSize(1, 1);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    policy.setRetainSizeWhenHidden(true);
    m_container->setSizePolicy(policy);
    m_container->installEventFilter(this);
    ui.previewWidgetLayout->addWidget(m_container);
    ui.previewStatusLabel->hide();
    ui.previewRetryButton->hide();
    ui.previewWidgetLayout->activate();

    const WId hostWindowId = m_container->winId();
    window->setParent(m_container->windowHandle());
    policy.setRetainSizeWhenHidden(false);
    m_container->setSizePolicy(policy);
    m_client->confirmWindow(static_cast<quintptr>(hostWindowId), m_container->size());
}

void StylePreviewPanel::detachWindow() {
    QPointer<QWindow> window = m_foreignWindow;
    m_foreignWindow = nullptr;
    if (window) {
        window->hide();
        window->setParent(nullptr);
    }
    if (m_container) {
        m_container->removeEventFilter(this);
        ui.previewWidgetLayout->removeWidget(m_container);
        delete m_container.data();
    }
    m_container = nullptr;
    delete window.data();
}

void StylePreviewPanel::receivePreview(const QJsonObject& message) {
    const QString itemId = message.value(QStringLiteral("itemId")).toString();
    if (m_itemData.isEmpty() || itemId != m_itemData.value(QStringLiteral("id")).toString())
        return;
    QList<animatedwidgets::styleeditor::StyleProperty> properties;
    if (!StylePreviewProtocol::decodeProperties(message.value(QStringLiteral("properties")).toArray(), properties)) {
        showStatus(QStringLiteral("The preview plugin returned invalid property metadata."), true);
        return;
    }
    m_sizeHint = QSize(message.value(QStringLiteral("hintWidth")).toInt(), message.value(QStringLiteral("hintHeight")).toInt());
    updateSize();
    if (m_container) {
        m_container->setMinimumSize(message.value(QStringLiteral("width")).toInt(1), message.value(QStringLiteral("height")).toInt(1));
        m_container->show();
    }
    ui.previewStatusLabel->hide();
    ui.previewRetryButton->hide();
    const QJsonObject code = message.value(QStringLiteral("code")).toObject();
    emit previewUpdated(itemId, properties, {
        code.value(QStringLiteral("cpp")).toString(),
        code.value(QStringLiteral("mixedCpp")).toString(),
        code.value(QStringLiteral("styleSheet")).toString(),
        code.value(QStringLiteral("styleSources")).toString()
    });
}

void StylePreviewPanel::showStatus(const QString& text, bool retry) {
    if (m_container)
        m_container->hide();
    ui.previewStatusLabel->setText(text);
    ui.previewStatusLabel->show();
    ui.previewRetryButton->setVisible(retry);
}

void StylePreviewPanel::updateBackground() {
    if (!m_layoutReady || m_updatingBackground)
        return;
    const QScopedValueRollback<bool> updating(m_updatingBackground, true);
    const QColor color = m_background.isValid() ? m_background
        : m_themeBackground.isValid() ? m_themeBackground : palette().color(QPalette::Window);
    const QString rgba = QStringLiteral("rgba(%1, %2, %3, %4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
    const QString style = QStringLiteral("QFrame#previewCanvas {\n    background-color: %1;\n}").arg(rgba);
    if (ui.previewCanvas->styleSheet() != style)
        ui.previewCanvas->setStyleSheet(style);

    ui.previewBackgroundButton->setBackgroundNormal(color);
    ui.previewBackgroundButton->setBackgroundHover(color);
    ui.previewBackgroundButton->setBackgroundPressed(color);
    ui.previewBackgroundButton->setContentNormal(color.lightness() < 128 ? QColor(Qt::white) : QColor(Qt::black));
    ui.previewBackgroundButton->setText(m_background.isValid() ? QString() : QStringLiteral("Grid"));
    ui.previewBackgroundButton->setToolTip(m_background.isValid() ? color.name(QColor::HexArgb) : QStringLiteral("Checkerboard background"));
    updateBoundsControls();
}

void StylePreviewPanel::updateBackgroundImageControls() {
    if (!m_layoutReady)
        return;

    const bool hasItem = !m_itemData.isEmpty();
    const bool hasImage = !m_backgroundImagePath.isEmpty();
    {
        const QSignalBlocker blocker(ui.previewBackgroundImageButton);
        ui.previewBackgroundImageButton->setChecked(hasImage);
    }
    ui.previewBackgroundImageButton->setEnabled(hasItem);
    ui.previewBackgroundImageButton->setToolTip(
        hasImage ? QStringLiteral("Preview background image: %1\nClick to choose another image.")
                       .arg(QFileInfo(m_backgroundImagePath).fileName())
                 : QStringLiteral("Choose a background image for the preview area."));
    ui.previewBackgroundImageClearButton->setVisible(hasImage);
    ui.previewBackgroundImageClearButton->setEnabled(hasItem && hasImage);
}

QColor StylePreviewPanel::resolvedBoundsColor() const {
    if (m_boundsColor.isValid())
        return m_boundsColor;
    const QColor canvasColor = m_background.isValid() ? m_background
        : m_themeBackground.isValid() ? m_themeBackground : palette().color(QPalette::Window);
    return canvasColor.lightness() < 128 ? QColor(QStringLiteral("#8390ff")) : QColor(QStringLiteral("#5b67f1"));
}

void StylePreviewPanel::updateBoundsControls() {
    if (!m_layoutReady)
        return;
    const QColor swatchColor = m_boundsColor.isValid() ? m_boundsColor
        : m_themeBackground.isValid() ? m_themeBackground : palette().color(QPalette::Window);
    ui.previewBoundsColorButton->setBackgroundNormal(swatchColor);
    ui.previewBoundsColorButton->setBackgroundHover(swatchColor);
    ui.previewBoundsColorButton->setBackgroundPressed(swatchColor);
    ui.previewBoundsColorButton->setText(m_boundsColor.isValid() ? QString() : QStringLiteral("Auto"));
    ui.previewBoundsColorButton->setToolTip(m_boundsColor.isValid() ? m_boundsColor.name(QColor::HexArgb) : QStringLiteral("Automatic dashed bounds outline color"));
    ui.previewBoundsColorButton->setEnabled(!m_itemData.isEmpty() && m_boundsVisible);
}

void StylePreviewPanel::updateLayoutModeControls() {
    if (!m_layoutReady)
        return;
    const bool layoutMode = m_layoutMode != StylePreviewLayoutMode::Fixed;
    ui.maxSizeGroup->setVisible(layoutMode);
    ui.previewWidthLabel->setText(layoutMode ? QStringLiteral("Min W") : QStringLiteral("W"));
    ui.previewHeightLabel->setText(layoutMode ? QStringLiteral("Min H") : QStringLiteral("H"));
    ui.previewWidthSpin->setToolTip(layoutMode ? QStringLiteral("Preview minimum width in pixels (1-4096)")
                                               : QStringLiteral("Preview width in pixels (1-4096)"));
    ui.previewHeightSpin->setToolTip(layoutMode ? QStringLiteral("Preview minimum height in pixels (1-4096)")
                                                : QStringLiteral("Preview height in pixels (1-4096)"));
    ui.previewWidthAutoButton->setToolTip(layoutMode ? QStringLiteral("Auto minimum width")
                                                     : QStringLiteral("Auto width"));
    ui.previewHeightAutoButton->setToolTip(layoutMode ? QStringLiteral("Auto minimum height")
                                                      : QStringLiteral("Auto height"));
}

QColor StylePreviewPanel::previewBackground() const {
    return m_background;
}

void StylePreviewPanel::setPreviewBackground(const QColor& color) {
    if (m_background == color)
        return;
    m_background = color;
    updateBackground();
    requestPreview();
}

QString StylePreviewPanel::previewBackgroundImage() const {
    return m_backgroundImagePath;
}

void StylePreviewPanel::setPreviewBackgroundImage(const QString& filePath) {
    const QString normalized = filePath.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(filePath).absoluteFilePath());
    if (m_backgroundImagePath == normalized) {
        updateBackgroundImageControls();
        return;
    }
    m_backgroundImagePath = normalized;
    StyleEditorSettings::setPreviewBackgroundImage(m_backgroundImagePath);
    updateBackgroundImageControls();
    requestPreview();
}

void StylePreviewPanel::setThemeBackground(const QColor& color) {
    if (m_themeBackground == color)
        return;
    m_themeBackground = color;
    updateBackground();
    requestPreview();
}

QJsonValue StylePreviewPanel::previewTheme() const {
    return m_previewTheme;
}

void StylePreviewPanel::setPreviewTheme(const QJsonValue& theme) {
    if (m_previewTheme == theme && m_previewTheme.type() == theme.type())
        return;
    m_previewTheme = theme;
    emit previewThemeChanged();
    requestPreview();
}

void StylePreviewPanel::clearPreviewTheme() {
    setPreviewTheme(QJsonValue::Null);
}

void StylePreviewPanel::applySizeInput() {
    if (m_itemData.isEmpty() || m_updatingSize)
        return;
    QSize requested = m_settings.size;
    if (!m_settings.widthAuto)
        requested.setWidth(ui.previewWidthSpin->value());
    if (!m_settings.heightAuto)
        requested.setHeight(ui.previewHeightSpin->value());
    if (requested == m_settings.size) {
        updateSize();
        return;
    }
    m_settings.size = requested;
    requestPreview();
    emit settingsEdited(m_settings);
}

void StylePreviewPanel::applyMaxSizeInput() {
    if (m_itemData.isEmpty() || m_updatingSize)
        return;
    QSize requested = m_settings.maxSize;
    if (!m_settings.maxWidthAuto && ui.previewMaxWidthSpin->value() > 0)
        requested.setWidth(ui.previewMaxWidthSpin->value());
    if (!m_settings.maxHeightAuto && ui.previewMaxHeightSpin->value() > 0)
        requested.setHeight(ui.previewMaxHeightSpin->value());
    if (requested == m_settings.maxSize) {
        updateSize();
        return;
    }
    m_settings.maxSize = requested;
    requestPreview();
    emit settingsEdited(m_settings);
}

void StylePreviewPanel::on_previewLayoutCombo_currentIndexChanged(int index) {
    if (m_updatingLayoutMode)
        return;
    const StylePreviewLayoutMode mode = index == static_cast<int>(StylePreviewLayoutMode::Layout)
        ? StylePreviewLayoutMode::Layout
        : StylePreviewLayoutMode::Fixed;
    if (m_layoutMode == mode)
        return;
    m_layoutMode = mode;
    StyleEditorSettings::setPreviewLayoutMode(mode);
    updateLayoutModeControls();
    requestPreview();
}

void StylePreviewPanel::on_previewWidthSpin_valueChanged(int) {
    applySizeInput();
}

void StylePreviewPanel::on_previewHeightSpin_valueChanged(int) {
    applySizeInput();
}

void StylePreviewPanel::applyAdaptiveSetting(bool width, bool enabled) {
    if (m_itemData.isEmpty())
        return;
    const QSize current = StylePreviewUtils::resolveSize(m_settings.size, m_suggestedSize, m_sizeHint,
                                                         m_settings.widthAuto, m_settings.heightAuto);
    const bool changed = width ? m_settings.widthAuto != enabled : m_settings.heightAuto != enabled;
    if (!changed)
        return;
    if (width) {
        m_settings.widthAuto = enabled;
        if (!enabled && m_settings.size.width() <= 0)
            m_settings.size.setWidth(current.width());
    } else {
        m_settings.heightAuto = enabled;
        if (!enabled && m_settings.size.height() <= 0)
            m_settings.size.setHeight(current.height());
    }
    updateSize();
    requestPreview();
    emit settingsEdited(m_settings);
}

void StylePreviewPanel::on_previewWidthAutoButton_toggled(bool checked) {
    applyAdaptiveSetting(true, checked);
}

void StylePreviewPanel::on_previewHeightAutoButton_toggled(bool checked) {
    applyAdaptiveSetting(false, checked);
}

void StylePreviewPanel::applyMaxAdaptiveSetting(bool width, bool enabled) {
    if (m_itemData.isEmpty())
        return;
    const bool changed = width ? m_settings.maxWidthAuto != enabled : m_settings.maxHeightAuto != enabled;
    if (!changed)
        return;
    const QSize fallback = StylePreviewUtils::resolveSize(m_settings.size, m_suggestedSize, m_sizeHint, false, false);
    if (width) {
        m_settings.maxWidthAuto = enabled;
        if (!enabled && m_settings.maxSize.width() <= 0)
            m_settings.maxSize.setWidth(fallback.width());
    } else {
        m_settings.maxHeightAuto = enabled;
        if (!enabled && m_settings.maxSize.height() <= 0)
            m_settings.maxSize.setHeight(fallback.height());
    }
    updateSize();
    requestPreview();
    emit settingsEdited(m_settings);
}

void StylePreviewPanel::on_previewMaxWidthSpin_valueChanged(int) {
    applyMaxSizeInput();
}

void StylePreviewPanel::on_previewMaxHeightSpin_valueChanged(int) {
    applyMaxSizeInput();
}

void StylePreviewPanel::on_previewMaxWidthAutoButton_toggled(bool checked) {
    applyMaxAdaptiveSetting(true, checked);
}

void StylePreviewPanel::on_previewMaxHeightAutoButton_toggled(bool checked) {
    applyMaxAdaptiveSetting(false, checked);
}

void StylePreviewPanel::on_previewBackgroundButton_clicked() {
    if (m_itemData.isEmpty() || m_colorPopup)
        return;
    const QColor color = m_background.isValid() ? m_background : m_themeBackground;
    auto* popup = new ColorPickerDialog(color, window());
    m_colorPopup = popup;
    const quint64 generation = m_generation;
    connect(popup, &ColorPickerDialog::colorAccepted, this, [this, generation](const QColor& color) {
        if (m_itemData.isEmpty() || generation != m_generation || color == m_background)
            return;
        setPreviewBackground(color);
        emit backgroundEdited(m_background);
    });
    emit dialogRequested(popup);
}

void StylePreviewPanel::on_previewBackgroundImageButton_clicked() {
    if (m_itemData.isEmpty()) {
        updateBackgroundImageControls();
        return;
    }

    const QString initialDir = !m_backgroundImagePath.isEmpty()
        ? QFileInfo(m_backgroundImagePath).absolutePath()
        : QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Choose preview background image"),
        initialDir,
        QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.webp *.gif *.svg);;All files (*.*)"));

    if (filePath.isEmpty() || !QImageReader(filePath).canRead()) {
        updateBackgroundImageControls();
        return;
    }
    setPreviewBackgroundImage(filePath);
}

void StylePreviewPanel::on_previewBackgroundImageClearButton_clicked() {
    if (m_backgroundImagePath.isEmpty())
        return;
    setPreviewBackgroundImage(QString());
}

void StylePreviewPanel::on_previewBoundsSwitch_toggled(bool checked) {
    if (m_boundsVisible == checked)
        return;
    m_boundsVisible = checked;
    StyleEditorSettings::setShowPreviewBounds(checked);
    updateBoundsControls();
    requestPreview();
}

void StylePreviewPanel::on_previewBoundsColorButton_clicked() {
    if (m_itemData.isEmpty() || !m_boundsVisible || m_colorPopup)
        return;
    auto* popup = new ColorPickerDialog(resolvedBoundsColor(), window());
    m_colorPopup = popup;
    connect(popup, &ColorPickerDialog::colorAccepted, this, [this](const QColor& color) {
        if (color == m_boundsColor)
            return;
        m_boundsColor = color;
        StyleEditorSettings::setPreviewBoundsColor(color);
        updateBoundsControls();
        requestPreview();
    });
    emit dialogRequested(popup);
}

void StylePreviewPanel::on_stateCombo_currentIndexChanged(int) {
    emit previewStateChanged();
}

void StylePreviewPanel::on_styleSheetButton_clicked() {
    if (m_itemData.isEmpty() || m_styleSheetPopup)
        return;

    const QString itemId = m_itemData.value(QStringLiteral("id")).toString();
    const QString styleSheet = m_itemData.value(QStringLiteral("styleSheet")).toString();
    const quint64 generation = m_generation;
    auto* popup = new StyleSheetPopup(m_itemData.value(QStringLiteral("name")).toString(), styleSheet, window());
    m_styleSheetPopup = popup;
    connect(popup, &StyleSheetPopup::styleSheetEdited, this, [this, itemId, generation](const QString& edited) {
        if (generation == m_generation && m_itemData.value(QStringLiteral("styleSheet")).toString() != edited)
            emit styleSheetEdited(itemId, edited);
    });
    emit dialogRequested(popup);
}

void StylePreviewPanel::on_resetPreviewButton_clicked() {
    if (m_itemData.isEmpty())
        return;
    m_settings = {};
    const bool backgroundChanged = m_background.isValid();
    m_background = QColor();
    updateSize();
    updateBackground();
    requestPreview();
    emit settingsEdited(m_settings);
    if (backgroundChanged)
        emit backgroundEdited(m_background);
}

void StylePreviewPanel::on_previewRetryButton_clicked() {
    m_client->restart();
}

bool StylePreviewPanel::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_container && (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
        const QPointer<QWidget> container = m_container;
        m_client->setViewportSize(container->size());
        if (!container)
            return true;
    }
    return QWidget::eventFilter(watched, event);
}

void StylePreviewPanel::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        updateBackground();
}

void StylePreviewPanel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    updateBackground();
}

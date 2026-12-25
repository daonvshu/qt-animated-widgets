#include "glasspage.h"
#include "ui_glasspage.h"

#include "animatedwidgets/buttons/borderedbutton.h"
#include "animatedwidgets/buttons/filledbutton.h"
#include "animatedwidgets/buttons/outlinebutton.h"
#include "animatedwidgets/comboboxes/combobox.h"
#include "animatedwidgets/comboboxes/multiselectcombobox.h"
#include "animatedwidgets/containers/cardbox.h"
#include "animatedwidgets/effects/surfaceeffects.h"
#include "animatedwidgets/inputs/lineedit.h"
#include "animatedwidgets/inputs/spinbox.h"
#include "animatedwidgets/labels/tagwidget.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QRadialGradient>
#include <QVBoxLayout>

namespace {

class GlassSceneBackdrop final : public QWidget {
public:
    explicit GlassSceneBackdrop(QWidget* parent = nullptr)
        : QWidget(parent)
    {
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        QLinearGradient base(rect().topLeft(), rect().bottomRight());
        base.setColorAt(0.0, QColor(QStringLiteral("#0ea5e9")));
        base.setColorAt(0.45, QColor(QStringLiteral("#6366f1")));
        base.setColorAt(1.0, QColor(QStringLiteral("#ec4899")));
        painter.fillRect(rect(), base);

        const auto paintOrb = [&](const QPointF& center, qreal radius, const QColor& color) {
            QRadialGradient orb(center, radius);
            orb.setColorAt(0.0, color);
            orb.setColorAt(1.0, Qt::transparent);
            painter.setPen(Qt::NoPen);
            painter.setBrush(orb);
            painter.drawEllipse(center, radius, radius);
        };
        paintOrb(QPointF(width() * 0.22, height() * 0.28), qMin(width(), height()) * 0.34, QColor(253, 224, 71, 210));
        paintOrb(QPointF(width() * 0.78, height() * 0.30), qMin(width(), height()) * 0.30, QColor(52, 211, 153, 215));
        paintOrb(QPointF(width() * 0.55, height() * 0.80), qMin(width(), height()) * 0.36, QColor(251, 146, 60, 215));

        painter.setPen(QPen(QColor(255, 255, 255, 42), 1.0));
        for (int x = 32; x < width(); x += 48)
            painter.drawLine(x, 0, x, height());
        for (int y = 32; y < height(); y += 48)
            painter.drawLine(0, y, width(), y);
    }
};

class AccentHeaderCardRenderer final : public animatedwidgets::ShadowSurfaceRenderer {
public:
    QMarginsF contentInsets(const animatedwidgets::ShadowSurfaceLayoutOption&) const override {
        return QMarginsF(0, 12, 0, 0);
    }

    void drawBorder(const animatedwidgets::ShadowSurfacePaintContext& ctx) const override {
        QPen pen = ctx.geometry.borderPen;
        if (pen.style() == Qt::NoPen)
            return;

        pen.setStyle(Qt::DashLine);
        ctx.painter.strokePath(ctx.geometry.borderPath, pen);
    }

    void drawOverlay(const animatedwidgets::ShadowSurfacePaintContext& ctx) const override {
        const QRectF area = ctx.option.contentRect;
        if (area.width() < 24 || ctx.option.contentInsets.top() < 6)
            return;

        const QRectF bar(area.left(), area.top(), qMin(area.width(), 56.0), 4.0);
        ctx.painter.setPen(Qt::NoPen);
        ctx.painter.setBrush(QColor(QStringLiteral("#3478f6")));
        ctx.painter.drawRoundedRect(bar, 2.0, 2.0);
    }
};

class AccentDotTagRenderer final : public animatedwidgets::TagRenderer {
public:
    QMarginsF contentInsets(const animatedwidgets::TagLayoutOption& option) const override {
        if (option.content.direction == Qt::RightToLeft)
            return QMarginsF(0, 0, 10, 0);
        return QMarginsF(10, 0, 0, 0);
    }

    void drawBorder(const animatedwidgets::TagPaintContext& ctx) const override {
        QPen pen = ctx.geometry.borderPen;
        if (pen.style() == Qt::NoPen)
            return;

        pen.setStyle(Qt::DashLine);
        ctx.painter.strokePath(ctx.geometry.borderPath, pen);
    }

    void drawOverlay(const animatedwidgets::TagPaintContext& ctx) const override {
        const QRectF area = ctx.option.contentRect;
        if (area.width() < 12 || area.height() < 8)
            return;

        const bool rtl = ctx.option.content.direction == Qt::RightToLeft;
        const qreal x = rtl ? area.right() - 8.0 : area.left() + 8.0;
        ctx.painter.setPen(Qt::NoPen);
        ctx.painter.setBrush(QColor(QStringLiteral("#3478f6")));
        ctx.painter.drawEllipse(QPointF(x, area.center().y()), 3.0, 3.0);
    }
};

} // namespace

GlassPage::GlassPage(QWidget* parent)
    : QWidget(parent)
    , m_ui(new Ui::GlassPage)
{
    m_ui->setupUi(this);
    buildShowcase();
    applySettings();

    connect(m_ui->glassEnabledCheck, &QCheckBox::toggled, this, &GlassPage::applySettings);
    connect(m_ui->shadowEnabledCheck, &QCheckBox::toggled, this, &GlassPage::applySettings);
    connect(m_ui->darkOverlayCheck, &QCheckBox::toggled, this, &GlassPage::applySettings);
    connect(m_ui->customRendererCheck, &QCheckBox::toggled, this, &GlassPage::applySettings);
    connect(m_ui->blurSlider, &QSlider::valueChanged, this, &GlassPage::applySettings);
    connect(m_ui->opacitySlider, &QSlider::valueChanged, this, &GlassPage::applySettings);
}

GlassPage::~GlassPage() = default;

void GlassPage::buildShowcase() {
    auto* scene = new GlassSceneBackdrop(m_ui->sceneHost);
    m_ui->sceneHostLayout->addWidget(scene);

    auto* sceneLayout = new QHBoxLayout(scene);
    sceneLayout->setContentsMargins(28, 28, 28, 28);
    sceneLayout->setSpacing(24);

    m_leftCard = new animatedwidgets::CardBox(scene);
    auto* leftLayout = new QVBoxLayout(m_leftCard);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(12);

    auto* leftTitle = new QLabel(tr("CardBox + Glass Buttons"), m_leftCard);
    QFont titleFont = leftTitle->font();
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleFont.setBold(true);
    leftTitle->setFont(titleFont);
    leftLayout->addWidget(leftTitle);

    auto* leftDesc = new QLabel(tr("ShadowWidget drop shadow with optional frosted glass and translucent background overlays."), m_leftCard);
    leftDesc->setWordWrap(true);
    leftLayout->addWidget(leftDesc);

    auto* buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(10);
    m_filledButton = new animatedwidgets::FilledButton(m_leftCard);
    m_filledButton->setText(tr("Primary Action"));
    m_borderedButton = new animatedwidgets::BorderedButton(m_leftCard);
    m_borderedButton->setText(tr("Secondary"));
    m_outlineButton = new animatedwidgets::OutlineButton(m_leftCard);
    m_outlineButton->setText(tr("Outline"));
    buttonRow->addWidget(m_filledButton);
    buttonRow->addWidget(m_borderedButton);
    buttonRow->addWidget(m_outlineButton);
    leftLayout->addLayout(buttonRow);

    auto* tagRow = new QHBoxLayout;
    m_tagWidget = new animatedwidgets::TagWidget(m_leftCard);
    m_tagWidget->setText(tr("Frosted Tag"));
    tagRow->addWidget(m_tagWidget);
    tagRow->addStretch(1);
    leftLayout->addLayout(tagRow);
    leftLayout->addStretch(1);

    m_rightCard = new animatedwidgets::CardBox(scene);
    auto* rightLayout = new QVBoxLayout(m_rightCard);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(12);

    auto* rightTitle = new QLabel(tr("Glass Inputs & Host-Synced Popups"), m_rightCard);
    rightTitle->setFont(titleFont);
    rightLayout->addWidget(rightTitle);

    m_lineEdit = new animatedwidgets::LineEdit(m_rightCard);
    m_lineEdit->setPlaceholderText(tr("Frosted LineEdit"));
    rightLayout->addWidget(m_lineEdit);

    m_spinBox = new animatedwidgets::SpinBox(m_rightCard);
    m_spinBox->setRange(0, 100);
    m_spinBox->setValue(42);
    rightLayout->addWidget(m_spinBox);

    m_comboBox = new animatedwidgets::ComboBox(m_rightCard);
    m_comboBox->addItems({tr("Frosted Glass"), tr("Clear Acrylic"), tr("Smoked Slate"), tr("Soft Mist"), tr("Deep Indigo")});
    rightLayout->addWidget(m_comboBox);

    m_multiCombo = new animatedwidgets::MultiSelectComboBox(m_rightCard);
    m_multiCombo->setStrings({tr("Shadow"), tr("Backdrop Blur"), tr("Edge Highlight"), tr("Popup Sync"), tr("Realtime")});
    m_multiCombo->setSelectedIndexes({0, 1});
    rightLayout->addWidget(m_multiCombo);
    rightLayout->addStretch(1);

    sceneLayout->addWidget(m_leftCard, 1);
    sceneLayout->addWidget(m_rightCard, 1);
}

void GlassPage::applySettings() {
    const bool enabled = m_ui->glassEnabledCheck->isChecked();
    const bool shadowVisible = m_ui->shadowEnabledCheck->isChecked();
    const bool dark = m_ui->darkOverlayCheck->isChecked();
    const bool customRenderer = m_ui->customRendererCheck->isChecked();
    const int blurRadius = m_ui->blurSlider->value();
    const int opacityPercent = m_ui->opacitySlider->value();
    const int alpha = qRound(opacityPercent * 2.55);

    m_ui->blurLabel->setText(tr("Blur: %1 px").arg(blurRadius));
    m_ui->opacityLabel->setText(tr("Overlay: %1%").arg(opacityPercent));

    animatedwidgets::GlassStyle style;
    style.enabled = enabled;
    style.blurRadius = blurRadius;
    style.saturation = 1.25;
    style.brightness = dark ? 0.85 : 1.05;
    style.edgeHighlight = true;

    const QColor cardBg = dark ? QColor(20, 24, 38, alpha) : QColor(255, 255, 255, alpha);
    const QColor cardBorder = dark ? QColor(255, 255, 255, 58) : QColor(255, 255, 255, 130);
    const QColor controlBg = dark ? QColor(28, 34, 52, qMin(255, alpha + 24)) : QColor(255, 255, 255, qMin(255, alpha + 36));
    const QColor controlBorder = dark ? QColor(255, 255, 255, 72) : QColor(255, 255, 255, 150);
    const QColor textColor = dark ? QColor(QStringLiteral("#f1f5f9")) : QColor(QStringLiteral("#1e293b"));

    static const auto cardRenderer = QSharedPointer<AccentHeaderCardRenderer>::create();
    for (auto* card : {m_leftCard, m_rightCard}) {
        if (customRenderer)
            card->setSurfaceRenderer(cardRenderer);
        else
            card->resetSurfaceRenderer();
        card->setShadowVisible(shadowVisible);
        card->setBackgroundColor(cardBg);
        card->setBorderColor(cardBorder);
        card->effects()->setGlass(style);
        for (auto* label : card->findChildren<QLabel*>(QString(), Qt::FindDirectChildrenOnly)) {
            QPalette pal = label->palette();
            pal.setColor(QPalette::WindowText, textColor);
            label->setPalette(pal);
        }
    }

    m_filledButton->effects()->setGlass(style);
    m_filledButton->setBackgroundNormal(QColor(52, 120, 246, qMin(255, alpha + 70)));
    m_borderedButton->effects()->setGlass(style);
    m_borderedButton->setBackgroundNormal(controlBg);
    m_borderedButton->setBorderNormal(controlBorder);
    m_borderedButton->setContentNormal(textColor);
    m_outlineButton->effects()->setGlass(style);
    m_outlineButton->setBorderNormal(controlBorder);
    m_outlineButton->setContentNormal(textColor);

    static const auto tagRenderer = QSharedPointer<AccentDotTagRenderer>::create();
    if (customRenderer)
        m_tagWidget->setTagRenderer(tagRenderer);
    else
        m_tagWidget->resetTagRenderer();
    m_tagWidget->effects()->setGlass(style);
    m_tagWidget->setBackground(controlBg);
    m_tagWidget->setBorder(controlBorder);
    m_tagWidget->setContent(textColor);

    m_lineEdit->effects()->setGlass(style);
    m_lineEdit->setBackgroundNormal(controlBg);
    m_lineEdit->setBackgroundFocus(controlBg);
    m_lineEdit->setBorderNormal(controlBorder);
    m_lineEdit->setTextColor(textColor);

    m_spinBox->effects()->setGlass(style);
    m_spinBox->setBackgroundNormal(controlBg);
    m_spinBox->setBackgroundFocus(controlBg);
    m_spinBox->setBorderNormal(controlBorder);
    m_spinBox->setTextColor(textColor);

    animatedwidgets::DefaultPopupMenuStyle popupStyle = m_comboBox->popupStyle();
    popupStyle.popupBackground = dark ? QColor(22, 27, 42, qMin(255, alpha + 55)) : QColor(255, 255, 255, qMin(255, alpha + 55));
    popupStyle.popupBorder = cardBorder;

    animatedwidgets::DefaultPopupMenuListStyle popupListStyle = m_comboBox->popupListStyle();
    popupListStyle.itemText = textColor;
    popupListStyle.itemHoverBackground = dark ? QColor(255, 255, 255, 28) : QColor(15, 23, 42, 22);
    popupListStyle.itemSelectedBackground = dark ? QColor(96, 165, 250, 72) : QColor(52, 120, 246, 52);

    m_comboBox->effects()->setGlass(style);
    m_comboBox->setBackgroundNormal(controlBg);
    m_comboBox->setBackgroundFocus(controlBg);
    m_comboBox->setBorderNormal(controlBorder);
    m_comboBox->setTextColor(textColor);
    m_comboBox->setPopupStyle(popupStyle);
    m_comboBox->setPopupListStyle(popupListStyle);

    m_multiCombo->effects()->setGlass(style);
    m_multiCombo->setBackgroundNormal(controlBg);
    m_multiCombo->setBackgroundFocus(controlBg);
    m_multiCombo->setBorderNormal(controlBorder);
    m_multiCombo->setPopupStyle(popupStyle);
    m_multiCombo->setPopupListStyle(popupListStyle);
}

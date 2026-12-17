#include "stylepropertyinspector.h"

#include "stylepropertytreeadapter.h"
#include "stylepropertytreemodel.h"
#include "../dialogs/colorpickerdialog.h"
#include "../dialogs/styleiconresourcepopup.h"
#include "../dialogs/stylestringlistpopup.h"
#include "../dialogs/stylesurfacefillpopup.h"
#include "../utils/styleresourceutils.h"
#include "animatedwidgets/style/surfacefill.h"

#include <virtualitemviews/virtualtreeview.h>

#include <QIcon>
#include <QSignalBlocker>

using animatedwidgets::styleeditor::StyleProperty;
using animatedwidgets::styleeditor::StylePropertyType;

StylePropertyInspector::StylePropertyInspector(viv::VirtualTreeView* tree, QObject* parent)
    : QObject(parent)
    , m_tree(tree)
{
    m_model = new StylePropertyTreeModel(m_tree);
    m_adapter = new StylePropertyTreeAdapter(m_model);

    m_tree->setAdapter(m_adapter, true);
    m_tree->setModel(m_model);
    m_tree->setItemHeightMode(viv::VirtualItemView::ItemHeightMode::Variable);
    m_tree->setEstimatedItemHeight(30);
    m_tree->setAutoMeasureItemHeight(true);
    m_tree->setRowSpacing(0);
    m_tree->setIndentation(14);
    m_tree->setIndentLeafItems(false);
    m_tree->setRowGridLinesVisible(false);
    m_tree->setVisualStateBackgroundVisible(true);
    m_tree->setVisualStateCornerRadius(6);
    m_tree->setBranchIconSize(12);
    m_tree->setExpandedBranchIcon(QIcon(QStringLiteral(":/styleeditor/icons/chevrondown.svg")));
    m_tree->setCollapsedBranchIcon(QIcon(QStringLiteral(":/styleeditor/icons/chevronright.svg")));
    m_tree->setFrameShape(QFrame::NoFrame);
    m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tree->setSelectionMode(viv::VirtualItemView::SelectionMode::NoSelection);
    m_tree->setExpansionAnimationEnabled(true);
    m_tree->setExpansionAnimationDuration(300);

    connect(m_tree, &viv::VirtualTreeView::collapsed, this, [this](const QModelIndex& index) {
        if (index.isValid() && !index.parent().isValid())
            m_collapsedGroups.insert(index.data(StylePropertyTreeModel::GroupNameRole).toString());
    });
    connect(m_tree, &viv::VirtualTreeView::expanded, this, [this](const QModelIndex& index) {
        if (index.isValid() && !index.parent().isValid())
            m_collapsedGroups.remove(index.data(StylePropertyTreeModel::GroupNameRole).toString());
    });
    connect(m_tree, &viv::VirtualTreeView::clicked, this, [this](const QModelIndex& index) {
        if (index.isValid() && !index.parent().isValid())
            m_tree->toggleExpanded(index);
    });

    connect(m_adapter, &StylePropertyTreeAdapter::valueEdited, this, &StylePropertyInspector::changeValue);
    connect(m_adapter, &StylePropertyTreeAdapter::colorRequested, this, [this](const QString& name, const QColor& color) {
        showColorPopup(name, color, m_generation);
    });
    connect(m_adapter, &StylePropertyTreeAdapter::iconRequested, this, [this](const QString& name, const QString& reference) {
        showIconPopup(name, reference, m_generation);
    });
    connect(m_adapter, &StylePropertyTreeAdapter::stringListRequested, this,
            [this](const QString& name, const QString& label, const QString& description, const QStringList& items) {
                showStringListPopup(name, label, description, items, m_generation);
            });
    connect(m_adapter, &StylePropertyTreeAdapter::surfaceFillRequested, this,
            [this](const QString& name, const QString& label, const QString& css) {
                showSurfaceFillPopup(name, label, css, m_generation);
            });
    connect(m_adapter, &StylePropertyTreeAdapter::resetRequested, this, [this](const QString& name) {
        if (const StyleProperty* property = m_model->propertyByName(name))
            changeValue(name, property->defaultValue);
    });
}

void StylePropertyInspector::setProperties(const QList<StyleProperty>& properties) {
    const QSignalBlocker blocker(m_tree);
    const bool animated = m_tree->expansionAnimationEnabled();
    const qint64 scrollOffset = m_tree->verticalOffset();
    m_tree->setExpansionAnimationEnabled(false);

    ++m_generation;
    m_model->rebuild(properties, [this](const StyleProperty& property) {
        return previewPathForProperty(property);
    });

    for (int row = 0; row < m_model->rowCount(); ++row) {
        const QModelIndex group = m_model->index(row, 0);
        const QString groupName = group.data(StylePropertyTreeModel::GroupNameRole).toString();
        m_tree->setExpanded(group, !m_collapsedGroups.contains(groupName));
    }

    m_tree->setExpansionAnimationEnabled(animated);
    m_tree->flushPendingRelayout();
    m_tree->setVerticalOffset(scrollOffset);
}

void StylePropertyInspector::updateValues(const QList<StyleProperty>& properties) {
    m_model->updateValues(properties, [this](const StyleProperty& property) {
        return previewPathForProperty(property);
    });
}

void StylePropertyInspector::clear() {
    setProperties({});
}

void StylePropertyInspector::setResourceSettings(const StyleResourceSettings& settings) {
    m_resources = settings;
    QString error;
    m_resourceEntries = StyleResourceUtils::scanAll(settings, error);
    m_model->updateIconPreviews([this](const StyleProperty& property) {
        return previewPathForProperty(property);
    });
}

QString StylePropertyInspector::previewPathForProperty(const StyleProperty& property) const {
    if (property.type == StylePropertyType::Icon)
        return StyleResourceUtils::resolve(m_resources, m_resourceEntries, property.value.toString());
    if (property.type == StylePropertyType::SurfaceFill) {
        bool ok = false;
        const animatedwidgets::SurfaceFill fill = animatedwidgets::SurfaceFill::fromCssString(property.value.toString(), &ok);
        if (ok && fill.isImage() && !fill.imageSource().isEmpty())
            return StyleResourceUtils::resolve(m_resources, m_resourceEntries, fill.imageSource());
    }
    return {};
}

void StylePropertyInspector::showIconPopup(const QString& name, const QString& reference, quint64 generation) {
    if (m_iconPopup || !m_model->isPropertyEnabled(name))
        return;

    auto* popup = new StyleIconResourcePopup(m_resources, reference, m_tree->window());
    m_iconPopup = popup;
    connect(popup, &StyleIconResourcePopup::iconAccepted, this, [this, popup, name, generation](const QString& selected) {
        if (generation != m_generation || !m_model->isPropertyEnabled(name))
            return;
        setResourceSettings(popup->settings());
        emit resourceSettingsEdited(m_resources);
        changeValue(name, selected);
    });
    emit dialogRequested(popup);
}

void StylePropertyInspector::showColorPopup(const QString& name, const QColor& color, quint64 generation) {
    if (m_colorPopup || !m_model->isPropertyEnabled(name))
        return;

    auto* popup = new ColorPickerDialog(color, m_tree->window());
    m_colorPopup = popup;
    connect(popup, &ColorPickerDialog::colorAccepted, this, [this, name, generation](const QColor& selected) {
        if (generation == m_generation && m_model->isPropertyEnabled(name))
            changeValue(name, selected);
    });
    emit dialogRequested(popup);
}

void StylePropertyInspector::showStringListPopup(const QString& name, const QString& label, const QString& description, const QStringList& items,
                                                 quint64 generation) {
    if (m_stringListPopup || !m_model->isPropertyEnabled(name))
        return;

    auto* popup = new StyleStringListPopup(label, description, items, m_tree->window());
    m_stringListPopup = popup;
    connect(popup, &StyleStringListPopup::itemsAccepted, this, [this, name, generation](const QStringList& edited) {
        if (generation == m_generation && m_model->isPropertyEnabled(name))
            changeValue(name, QVariant(edited));
    });
    emit dialogRequested(popup);
}

void StylePropertyInspector::showSurfaceFillPopup(const QString& name, const QString& label, const QString& css, quint64 generation) {
    if (m_surfaceFillPopup || !m_model->isPropertyEnabled(name))
        return;

    const QString title = label.isEmpty() ? QStringLiteral("Background fill") : QStringLiteral("Background fill — %1").arg(label);
    auto* popup = new StyleSurfaceFillPopup(title, css, m_resources, m_resourceEntries, m_tree->window());
    m_surfaceFillPopup = popup;
    connect(popup, &StyleSurfaceFillPopup::fillAccepted, this, [this, popup, name, generation](const QString& edited) {
        if (generation != m_generation || !m_model->isPropertyEnabled(name))
            return;
        const StyleResourceSettings updatedResources = popup->resourceSettings();
        if (updatedResources.projectDirectory != m_resources.projectDirectory
            || updatedResources.source != m_resources.source
            || updatedResources.qrcFiles != m_resources.qrcFiles) {
            setResourceSettings(updatedResources);
            emit resourceSettingsEdited(m_resources);
        }
        changeValue(name, edited);
    });
    emit dialogRequested(popup);
}

void StylePropertyInspector::changeValue(const QString& name, const QVariant& value) {
    const StyleProperty* property = m_model->propertyByName(name);
    if (!property)
        return;

    StyleProperty previewProperty = *property;
    previewProperty.value = value;
    const QString previewPath = previewPathForProperty(previewProperty);
    if (!m_model->updatePropertyValue(name, value, previewPath))
        return;

    emit valueEdited(name, value);
}

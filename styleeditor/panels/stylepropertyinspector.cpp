#include "stylepropertyinspector.h"

#include "stylepropertytreeadapter.h"
#include "stylepropertytreemodel.h"
#include "../dialogs/colorpickerdialog.h"
#include "../dialogs/styleeffectpopup.h"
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
    connect(m_adapter, &StylePropertyTreeAdapter::effectAddRequested, this, [this] {
        showAddEffectPopup(m_generation);
    });
    connect(m_adapter, &StylePropertyTreeAdapter::effectSettingsRequested, this, [this](const QString& effectId) {
        showEditEffectPopup(effectId, m_generation);
    });
    connect(m_adapter, &StylePropertyTreeAdapter::effectRemoveRequested, this, &StylePropertyInspector::removeEffect);
}

void StylePropertyInspector::setProperties(const QList<StyleProperty>& properties) {
    closeEffectPopupSilently();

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
    const QString previewId = m_model->previewingEffectId();
    if (!previewId.isEmpty()) {
        if (const auto* def = m_model->effectById(previewId)) {
            QList<StyleProperty> filtered;
            filtered.reserve(properties.size());
            for (const StyleProperty& property : properties) {
                if (!def->propertyNames.contains(property.name))
                    filtered.append(property);
            }
            m_model->updateValues(filtered, [this](const StyleProperty& property) {
                return previewPathForProperty(property);
            });
        } else {
            m_model->updateValues(properties, [this](const StyleProperty& property) {
                return previewPathForProperty(property);
            });
        }
    } else {
        m_model->updateValues(properties, [this](const StyleProperty& property) {
            return previewPathForProperty(property);
        });
    }

    if (m_effectPopup) {
        if (m_effectPopup->mode() == StyleEffectPopup::Mode::Edit
            && !m_model->isEffectActive(m_effectPopup->currentEffectId())) {
            closeEffectPopupSilently();
        } else {
            m_effectPopup->syncProperties(m_model->properties());
        }
    }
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

void StylePropertyInspector::dismissEffectPopup() {
    if (!m_effectPopup)
        return;

    QPointer<StyleEffectPopup> popup = m_effectPopup;
    m_effectPopup = nullptr;
    popup->dismissWithoutAnimation();
    if (popup)
        disconnect(popup, nullptr, this, nullptr);
}

void StylePropertyInspector::closeEffectPopupSilently() {
    const bool hadPreview = !m_addOriginals.isEmpty() || !m_model->previewingEffectId().isEmpty();
    m_addOriginals.clear();
    m_model->setPreviewingEffectId(QString());

    if (m_effectPopup) {
        QPointer<StyleEffectPopup> popup = m_effectPopup;
        m_effectPopup = nullptr;
        disconnect(popup, nullptr, this, nullptr);
        popup->close();
    }

    if (hadPreview)
        emit effectPreviewChanged({});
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

QList<QPair<QString, QVariant>> StylePropertyInspector::effectResetChanges(const QString& effectId, bool disableEffect) const {
    QList<QPair<QString, QVariant>> changes;
    const auto* def = m_model->effectById(effectId);
    if (!def)
        return changes;

    if (disableEffect && !def->enabledProperty.isEmpty())
        changes.append({def->enabledProperty, false});
    for (const QString& paramName : def->paramPropertyNames) {
        if (const StyleProperty* prop = m_model->propertyByName(paramName))
            changes.append({paramName, prop->defaultValue});
    }
    return changes;
}

QList<QPair<QString, QVariant>> StylePropertyInspector::effectPropertySnapshot(const QString& effectId) const {
    QList<QPair<QString, QVariant>> snapshot;
    const auto* def = m_model->effectById(effectId);
    if (!def)
        return snapshot;

    for (const QString& propName : def->propertyNames) {
        if (const StyleProperty* prop = m_model->propertyByName(propName))
            snapshot.append({propName, prop->value});
    }
    return snapshot;
}

void StylePropertyInspector::captureAddOriginals(const QString& effectId) {
    if (!effectId.isEmpty() && !m_addOriginals.contains(effectId))
        m_addOriginals.insert(effectId, effectPropertySnapshot(effectId));
}

void StylePropertyInspector::restoreAddOriginals() {
    if (m_addOriginals.isEmpty())
        return;

    QList<QPair<QString, QVariant>> restoreChanges;
    for (auto it = m_addOriginals.cbegin(); it != m_addOriginals.cend(); ++it)
        restoreChanges.append(it.value());
    m_addOriginals.clear();

    m_model->updatePropertyValues(
        restoreChanges,
        [this](const StyleProperty& property) { return previewPathForProperty(property); },
        true);
}

void StylePropertyInspector::updateLocalPreviewValues(const QList<QPair<QString, QVariant>>& changes,
                                                      const QString& activeEffectId) {
    if (!changes.isEmpty()) {
        m_model->updatePropertyValues(
            changes,
            [this](const StyleProperty& property) { return previewPathForProperty(property); },
            true);
    }
    if (m_effectPopup)
        m_effectPopup->syncProperties(m_model->properties());
    emit effectPreviewChanged(effectPropertySnapshot(activeEffectId));
}

void StylePropertyInspector::showAddEffectPopup(quint64 generation) {
    if (m_effectPopup && m_effectPopup->mode() == StyleEffectPopup::Mode::Add) {
        m_effectPopup->raise();
        m_effectPopup->activateWindow();
        return;
    }

    const auto available = m_model->availableEffects();
    if (available.isEmpty())
        return;

    dismissEffectPopup();
    if (generation != m_generation)
        return;

    const auto freshAvailable = m_model->availableEffects();
    if (freshAvailable.isEmpty())
        return;

    QList<StyleEffectPopup::EffectEntry> entries;
    entries.reserve(freshAvailable.size());
    for (const auto& def : freshAvailable)
        entries.append({def.id, def.title, def.paramPropertyNames});

    const QString initialId = freshAvailable.first().id;
    m_addOriginals.clear();
    captureAddOriginals(initialId);
    m_model->setPreviewingEffectId(initialId);

    QList<QPair<QString, QVariant>> initialChanges;
    if (!freshAvailable.first().enabledProperty.isEmpty())
        initialChanges.append({freshAvailable.first().enabledProperty, true});
    updateLocalPreviewValues(initialChanges, initialId);

    auto* popup = new StyleEffectPopup(StyleEffectPopup::Mode::Add, entries, initialId, m_model->properties(), m_tree->window());
    popup->setAnchorWidget(m_tree->parentWidget() ? m_tree->parentWidget() : m_tree);
    m_effectPopup = popup;

    connect(popup, &StyleEffectPopup::effectCandidateChanged, this,
            [this, generation](const QString& previousId, const QString& nextId) {
                if (generation != m_generation)
                    return;
                QList<QPair<QString, QVariant>> changes;
                if (m_addOriginals.contains(previousId))
                    changes.append(m_addOriginals.value(previousId));
                captureAddOriginals(nextId);
                m_model->setPreviewingEffectId(nextId);
                if (const auto* nextDef = m_model->effectById(nextId)) {
                    if (!nextDef->enabledProperty.isEmpty())
                        changes.append({nextDef->enabledProperty, true});
                }
                updateLocalPreviewValues(changes, nextId);
            });
    connect(popup, &StyleEffectPopup::propertyEdited, this, [this, generation](const QString& name, const QVariant& value) {
        if (generation != m_generation || !m_effectPopup)
            return;
        const StyleProperty* property = m_model->propertyByName(name);
        if (!property)
            return;
        StyleProperty previewProperty = *property;
        previewProperty.value = value;
        if (!m_model->updatePropertyValue(name, value, previewPathForProperty(previewProperty)))
            return;
        m_effectPopup->syncProperties(m_model->properties());
        emit effectPreviewChanged(effectPropertySnapshot(m_effectPopup->currentEffectId()));
    });
    connect(popup, &StyleEffectPopup::resetEffectRequested, this, [this, generation](const QString& effectId) {
        if (generation != m_generation)
            return;
        updateLocalPreviewValues(effectResetChanges(effectId, false), effectId);
    });
    connect(popup, &StyleEffectPopup::effectAdded, this, [this, generation](const QString& effectId) {
        if (generation != m_generation)
            return;
        const QList<QPair<QString, QVariant>> committedValues = effectPropertySnapshot(effectId);
        m_addOriginals.remove(effectId);
        restoreAddOriginals();
        m_model->setPreviewingEffectId(QString());
        emit effectPreviewChanged({});
        if (!committedValues.isEmpty())
            emit valuesEdited(committedValues);
    });
    connect(popup, &StyleEffectPopup::addCancelled, this, [this, generation](const QString&) {
        if (generation != m_generation)
            return;
        m_model->setPreviewingEffectId(QString());
        restoreAddOriginals();
        emit effectPreviewChanged({});
    });

    emit dialogRequested(popup);
}

void StylePropertyInspector::showEditEffectPopup(const QString& effectId, quint64 generation) {
    const auto* def = m_model->effectById(effectId);
    if (!def || !m_model->isEffectActive(effectId))
        return;

    if (m_effectPopup && m_effectPopup->mode() == StyleEffectPopup::Mode::Edit && m_effectPopup->currentEffectId() == effectId) {
        m_effectPopup->raise();
        m_effectPopup->activateWindow();
        return;
    }

    dismissEffectPopup();
    if (generation != m_generation)
        return;

    const auto* freshDef = m_model->effectById(effectId);
    if (!freshDef || !m_model->isEffectActive(effectId))
        return;

    const StyleEffectPopup::EffectEntry entry{freshDef->id, freshDef->title, freshDef->paramPropertyNames};
    auto* popup = new StyleEffectPopup(StyleEffectPopup::Mode::Edit, {entry}, effectId, m_model->properties(), m_tree->window());
    popup->setAnchorWidget(m_tree->parentWidget() ? m_tree->parentWidget() : m_tree);
    m_effectPopup = popup;

    connect(popup, &StyleEffectPopup::propertyEdited, this, [this, generation](const QString& name, const QVariant& value) {
        if (generation == m_generation)
            changeValue(name, value);
    });
    connect(popup, &StyleEffectPopup::resetEffectRequested, this, [this, generation](const QString& id) {
        if (generation == m_generation)
            changeValues(effectResetChanges(id, false), true);
    });

    emit dialogRequested(popup);
}

void StylePropertyInspector::removeEffect(const QString& effectId) {
    if (m_effectPopup && m_effectPopup->currentEffectId() == effectId)
        dismissEffectPopup();

    const QList<QPair<QString, QVariant>> changes = effectResetChanges(effectId, true);
    if (!changes.isEmpty())
        changeValues(changes, true);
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

    if (m_effectPopup)
        m_effectPopup->syncProperties(m_model->properties());

    emit valueEdited(name, value);
}

void StylePropertyInspector::changeValues(const QList<QPair<QString, QVariant>>& changes, bool force) {
    if (changes.isEmpty())
        return;

    const bool changed = m_model->updatePropertyValues(
        changes,
        [this](const StyleProperty& property) { return previewPathForProperty(property); },
        force);
    if (!changed)
        return;

    if (m_effectPopup)
        m_effectPopup->syncProperties(m_model->properties());

    emit valuesEdited(changes);
}

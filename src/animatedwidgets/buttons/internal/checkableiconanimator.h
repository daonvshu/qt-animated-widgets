#pragma once

#include "animatedwidgets/core/valuetransition.h"

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QRectF>
#include <QSize>

#include <array>

class QPainter;

namespace animatedwidgets {

class CheckableIconAnimator final : public QObject {
    Q_OBJECT

public:
    enum State { Unchecked = 0, PartiallyChecked = 1, Checked = 2 };

    // Tracks live per-slot blend contributions across arbitrary two-state or three-state reversals
    // without freezing colors, iconHint, or opacity into an offscreen snapshot.
    struct BlendWeights {
        std::array<qreal, 3> start = {1.0, 0.0, 0.0};
        int target = Unchecked;

        std::array<qreal, 3> at(qreal mix, bool running) const;
        void beginTransition(int nextState, qreal currentMix, bool running);
        void snapTo(int state);

        // Visits active (non-zero weight) layers in a fixed slot order independent of target
        // so SourceOver compositing stays continuous across mid-flight reversals.
        template<typename Visitor>
        void forEachActiveLayer(qreal mix, bool running, Visitor&& visit) const {
            const auto weights = at(mix, running);
            for (int slot = Unchecked; slot <= Checked; ++slot) {
                if (weights[slot] > 0.0)
                    visit(slot, weights[slot]);
            }
        }
    };

    explicit CheckableIconAnimator(QObject* parent = nullptr);

    void setIcon(int state, const QPixmap& icon);
    void setIcon(int state, const QIcon& icon);
    QPixmap icon(int state) const;
    void setColor(int state, const QColor& color);
    QColor color(int state) const;
    bool setStateAppearance(int state, const QColor& color, qreal opacity);
    static bool appearanceChangeAffectsRendering(bool colorChanged, bool opacityChanged,
                                                 bool iconHint, qreal slotWeight);
    qreal stateOpacity(int state) const;
    qreal stateWeight(int state) const;

    bool iconHint() const;
    void setIconHint(bool enabled);

    QSize iconSize() const;
    void setIconSize(const QSize& size);
    int duration() const;
    void setDuration(int duration);

    int state() const;
    void setState(int state);
    void setStateImmediate(int state);
    void reset();

    void paint(QPainter& painter, const QRectF& rect, qreal opacity = 1.0) const;

signals:
    void changed();

private:
    QIcon m_icons[3];
    QPixmap m_iconPixmaps[3];
    QColor m_colors[3];
    qreal m_opacities[3] = {1.0, 1.0, 1.0};
    QSize m_iconSize = QSize(18, 18);
    BlendWeights m_blend;
    bool m_iconHint = false;
    ValueTransition m_progress;
};

} // namespace animatedwidgets

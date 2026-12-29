#pragma once

#include <QColor>
#include <QGradient>
#include <QImage>
#include <QMargins>
#include <QMetaType>
#include <QObject>
#include <QPixmap>
#include <QPointF>
#include <QString>
#include <QVector>

namespace animatedwidgets {

class SurfaceFill {
    Q_GADGET

public:
    enum class Type {
        None,
        Solid,
        LinearGradient,
        MeshGradient,
        RadialGradient,
        ConicalGradient,
        AuroraGradient,
        Image
    };
    Q_ENUM(Type)

    struct MeshPoint {
        QPointF position;
        QColor color;

        bool operator==(const MeshPoint& other) const {
            return qFuzzyCompare(position.x() + 1.0, other.position.x() + 1.0)
                && qFuzzyCompare(position.y() + 1.0, other.position.y() + 1.0)
                && color == other.color;
        }

        bool operator!=(const MeshPoint& other) const {
            return !(*this == other);
        }
    };

    struct AuroraRibbon {
        QPointF center = QPointF(0.5, 0.5);
        qreal radiusX = 0.65;
        qreal radiusY = 0.24;
        qreal angle = -20.0;
        QColor color = QColor(QStringLiteral("#7dd3fc"));

        bool operator==(const AuroraRibbon& other) const {
            return qFuzzyCompare(center.x() + 1.0, other.center.x() + 1.0)
                && qFuzzyCompare(center.y() + 1.0, other.center.y() + 1.0)
                && qFuzzyCompare(radiusX + 1.0, other.radiusX + 1.0)
                && qFuzzyCompare(radiusY + 1.0, other.radiusY + 1.0)
                && qFuzzyCompare(angle + 1.0, other.angle + 1.0)
                && color == other.color;
        }

        bool operator!=(const AuroraRibbon& other) const {
            return !(*this == other);
        }
    };

    enum class ImageFillMode {
        Cover,
        Contain,
        Stretch,
        NinePatch
    };
    Q_ENUM(ImageFillMode)

    SurfaceFill() = default;

    static SurfaceFill none();
    static SurfaceFill solid(const QColor& color, qreal opacity = 1.0);
    static SurfaceFill linearGradient(qreal angleDegrees, const QGradientStops& stops,
                                      qreal opacity = 1.0, QGradient::Spread spread = QGradient::PadSpread);
    static SurfaceFill linearGradient(qreal angleDegrees, const QColor& startColor, const QColor& endColor,
                                      qreal opacity = 1.0, QGradient::Spread spread = QGradient::PadSpread);
    static SurfaceFill meshGradient(const QVector<MeshPoint>& points, qreal opacity = 1.0);
    static SurfaceFill radialGradient(const QGradientStops& stops, const QPointF& center = QPointF(0.5, 0.5),
                                      qreal radius = 0.5, qreal opacity = 1.0,
                                      QGradient::Spread spread = QGradient::PadSpread);
    static SurfaceFill radialGradient(const QColor& innerColor, const QColor& outerColor,
                                      const QPointF& center = QPointF(0.5, 0.5), qreal radius = 0.5,
                                      qreal opacity = 1.0, QGradient::Spread spread = QGradient::PadSpread);
    static SurfaceFill conicalGradient(const QGradientStops& stops, const QPointF& center = QPointF(0.5, 0.5),
                                       qreal angleDegrees = 0.0, qreal opacity = 1.0);
    static SurfaceFill conicalGradient(const QColor& startColor, const QColor& endColor,
                                       const QPointF& center = QPointF(0.5, 0.5), qreal angleDegrees = 0.0,
                                       qreal opacity = 1.0);
    static SurfaceFill auroraGradient(const QColor& baseColor, const QVector<AuroraRibbon>& ribbons,
                                      qreal opacity = 1.0);
    static SurfaceFill fromImage(const QPixmap& pixmap, ImageFillMode mode = ImageFillMode::Cover,
                                 const QMargins& ninePatchMargins = QMargins(), qreal opacity = 1.0);
    static SurfaceFill fromImage(const QString& source, ImageFillMode mode = ImageFillMode::Cover,
                                 const QMargins& ninePatchMargins = QMargins(), qreal opacity = 1.0);

    Type type() const;
    bool isEmpty() const;
    bool isGradient() const;
    bool isImage() const;
    bool isOpaque() const;

    QColor solidColor() const;
    void setSolidColor(const QColor& color);

    const QVector<MeshPoint>& meshPoints() const;
    void setMeshPoints(const QVector<MeshPoint>& points);

    QColor auroraBaseColor() const;
    void setAuroraBaseColor(const QColor& color);
    const QVector<AuroraRibbon>& auroraRibbons() const;
    void setAuroraRibbons(const QVector<AuroraRibbon>& ribbons);

    QPointF center() const;
    void setCenter(const QPointF& normalizedCenter);
    qreal radius() const;
    void setRadius(qreal normalizedRadius);
    qreal angle() const;
    void setAngle(qreal degrees);
    const QGradientStops& stops() const;
    void setStops(const QGradientStops& stops);
    QGradient::Spread spread() const;
    void setSpread(QGradient::Spread spread);

    QPixmap image() const;
    void setImage(const QPixmap& pixmap);
    QString imageSource() const;
    void setImageSource(const QString& source);
    QPixmap resolvedPixmap() const;
    ImageFillMode imageFillMode() const;
    void setImageFillMode(ImageFillMode mode);
    QMargins ninePatchMargins() const;
    void setNinePatchMargins(const QMargins& margins);
    QColor imageOverlay() const;
    void setImageOverlay(const QColor& overlay);

    qreal opacity() const;
    void setOpacity(qreal opacity);

    qreal grainStrength() const;
    void setGrainStrength(qreal strength);
    qreal grainScale() const;
    void setGrainScale(qreal scale);
    SurfaceFill withGrain(qreal strength, qreal scale = 1.0) const;

    SurfaceFill adjusted(int darkerFactor, qreal opacityMultiplier = 1.0) const;
    // Explicit signed directional shift: intensity in [-1, 1] (negative lightens, zero keeps, positive darkens).
    SurfaceFill withIntensity(qreal intensity) const;
    // Scales overall fill opacity once without re-scaling stop or solid color alpha (effective alpha = old * mult).
    SurfaceFill withDisabledOpacity(qreal opacityMultiplier) const;
    SurfaceFill withImageOverlay(const QColor& overlay, qreal opacityMultiplier = 1.0) const;
    SurfaceFill withResolvedImageFile(const QString& resolvedPath) const;
    SurfaceFill detachedCopy() const;

    static QColor deriveColor(const QColor& color, qreal intensity);
    static QColor applyDisabledOpacity(const QColor& color, qreal opacityMultiplier);

    QString toCssString() const;
    static SurfaceFill fromCssString(const QString& text, bool* ok = nullptr);

    bool operator==(const SurfaceFill& other) const;
    bool operator!=(const SurfaceFill& other) const;

private:
    static QGradientStops normalizedStops(const QGradientStops& stops);
    static QVector<MeshPoint> normalizedMeshPoints(const QVector<MeshPoint>& points);
    static QVector<AuroraRibbon> normalizedAuroraRibbons(const QVector<AuroraRibbon>& ribbons);
    static qreal normalizedAngle(qreal degrees);

    Type m_type = Type::None;
    QColor m_solidColor;
    QVector<MeshPoint> m_meshPoints;
    QColor m_auroraBaseColor;
    QVector<AuroraRibbon> m_auroraRibbons;
    QPointF m_center = QPointF(0.5, 0.5);
    qreal m_radius = 0.5;
    qreal m_angle = 0.0;
    QGradientStops m_stops;
    QGradient::Spread m_spread = QGradient::PadSpread;
    QImage m_image;
    QString m_imageSource;
    ImageFillMode m_imageFillMode = ImageFillMode::Cover;
    QMargins m_ninePatchMargins;
    QColor m_imageOverlay;
    qreal m_opacity = 1.0;
    qreal m_grainStrength = 0.0;
    qreal m_grainScale = 1.0;
};

} // namespace animatedwidgets

Q_DECLARE_METATYPE(animatedwidgets::SurfaceFill)

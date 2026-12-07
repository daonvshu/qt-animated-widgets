#pragma once

#include "animatedwidgets/namespacealias.h"
#include "animatedwidgets/labels/labelbase.h"

#include <QScopedPointer>
#include <QMargins>

class QPainter;
class QTextLayout;

namespace animatedwidgets {

class MultilineLabel : public LabelBase {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText)
    Q_PROPERTY(int maximumLineCount READ maximumLineCount WRITE setMaximumLineCount)
    Q_PROPERTY(Qt::Alignment alignment READ alignment WRITE setAlignment)
    Q_PROPERTY(Qt::TextElideMode elideMode READ elideMode WRITE setElideMode)
    Q_PROPERTY(int contentHorizontalPadding READ contentHorizontalPadding WRITE setContentHorizontalPadding)
    Q_PROPERTY(int contentVerticalPadding READ contentVerticalPadding WRITE setContentVerticalPadding)

public:
    explicit MultilineLabel(QWidget* parent = nullptr);
    ~MultilineLabel() override;

    QString text() const;
    void setText(const QString& text);

    // A maximum of zero allows all lines.
    int maximumLineCount() const;
    void setMaximumLineCount(int count);

    Qt::Alignment alignment() const;
    void setAlignment(Qt::Alignment alignment);
    Qt::TextElideMode elideMode() const;
    void setElideMode(Qt::TextElideMode mode);

    int contentHorizontalPadding() const;
    void setContentHorizontalPadding(int padding);
    int contentVerticalPadding() const;
    void setContentVerticalPadding(int padding);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;

protected:
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    virtual void drawBackground(QPainter& painter);
    virtual void drawText(QPainter& painter, const QRect& textRect);

private:
    QMargins textMargins() const;
    QString layoutText() const;
    qreal layoutLines(QTextLayout& layout, int width) const;
    QString elidedLine(const QString& tail, int width) const;
    struct Private;
    QScopedPointer<Private> d;
};

} // namespace animatedwidgets

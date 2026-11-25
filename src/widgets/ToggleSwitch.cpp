#include "ToggleSwitch.h"

#include <QPainter>
#include <QPaintEvent>
#include <QSizePolicy>

ToggleSwitch::ToggleSwitch(QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize ToggleSwitch::sizeHint() const
{
    return QSize(29, 16);
}

QSize ToggleSwitch::minimumSizeHint() const
{
    return sizeHint();
}

void ToggleSwitch::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF trackRect(1.0, 2.0, width() - 2.0, height() - 4.0);
    // Green indicates enabled state; amber identifies primary actions.
    const QColor trackColor = isChecked()
        ? QColor(QStringLiteral("#16995F"))
        : QColor(QStringLiteral("#263749"));
    const QColor borderColor = hasFocus()
        ? QColor(QStringLiteral("#D9B765"))
        : (
            isChecked()
                ? QColor(QStringLiteral("#128469"))
                : QColor(QStringLiteral("#4A5D70"))
        );

    painter.setPen(QPen(borderColor, 1.0));
    painter.setBrush(trackColor);
    painter.drawRoundedRect(trackRect, trackRect.height() / 2.0, trackRect.height() / 2.0);

    const qreal knobDiameter = height() - 8.0;
    const qreal knobX = isChecked()
        ? width() - knobDiameter - 4.0
        : 4.0;
    const QRectF knobRect(knobX, 4.0, knobDiameter, knobDiameter);

    painter.setPen(Qt::NoPen);
    painter.setBrush(isEnabled()
        ? QColor(QStringLiteral("#FFFFFF"))
        : QColor(QStringLiteral("#718498")));
    painter.drawEllipse(knobRect);
}

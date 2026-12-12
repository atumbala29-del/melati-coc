#pragma once

#include <QPushButton>
#include <QToolButton>

namespace Command
{
QString style(QString base);
void header(QPainter &p, const QRect &area);
void glyph(QPainter &p, int tile, QPoint center, int side);
void text(QPainter &p, QRect area, const QString &value, int pixels, QColor color,
          bool bold = false, Qt::Alignment alignment = Qt::AlignLeft | Qt::AlignVCenter);

class Brand final : public QWidget
{
protected:
    void paintEvent(QPaintEvent *) override;
};

class Navigation final : public QToolButton
{
protected:
    void paintEvent(QPaintEvent *event) override;
};

class Button final : public QPushButton
{
public:
    using QPushButton::QPushButton;

protected:
    void paintEvent(QPaintEvent *event) override;
};
}

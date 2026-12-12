#pragma once

#include <QPixmap>
#include <QWidget>

namespace Orbit
{
// Keep all controls native. Only the artwork behind the page heading is rasterized.
class Banner final : public QWidget
{
    Q_OBJECT
public:
    explicit Banner(QWidget *parent = nullptr);
    void applyTheme(bool compact = false, int scale = 100);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_backdrop;
    bool m_orbit = false;
};

QPixmap mark(qreal scale);
QString style(QString base);
}

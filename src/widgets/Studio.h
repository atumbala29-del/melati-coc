#pragma once

#include <QAbstractItemView>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <utility>

// Shared presentation primitives. No runtime, license, or profile logic lives here.
namespace Studio
{
enum Icon { Overview, Settings, Army, Library, Log, Play, Stop, Target,
            Plus, Capture, Test, Trash, Up, Down, Save, Folder, More,
            Shield, Check, Monitor, Layers, Copy, Refresh, Clock };

inline QIcon icon(Icon glyph, const QColor &color = QColor("#DDE7EF"))
{
    const auto paint = [glyph](const QColor &ink) {
        QPixmap pixmap(48, 48);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(2, 2);
        p.setPen(QPen(ink, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        const auto line = [&p](int x, int y, int xx, int yy) { p.drawLine(QPointF(x,y),QPointF(xx,yy)); };
        switch (glyph) {
        case Overview:
            for (int x : {4, 13}) for (int y : {4, 13}) p.drawRoundedRect(QRectF(x,y,7,7),2,2);
            break;
        case Settings:
            for (int y : {6, 12, 18}) line(3,y,21,y);
            p.setBrush(ink); p.drawEllipse(QPointF(8,6),2,2); p.drawEllipse(QPointF(16,12),2,2); p.drawEllipse(QPointF(9,18),2,2); break;
        case Army:
            p.drawEllipse(QPointF(12,7),3,3); p.drawArc(QRectF(6,13,12,9),0,180*16);
            p.drawEllipse(QPointF(4,9),2,2); p.drawEllipse(QPointF(20,9),2,2);
            p.drawArc(QRectF(0,14,7,7),0,180*16); p.drawArc(QRectF(17,14,7,7),0,180*16); break;
        case Library:
            p.drawRoundedRect(QRectF(3,4,18,16),3,3); p.drawEllipse(QPointF(8,9),1.5,1.5);
            line(4,18,10,12); line(10,12,14,16); line(14,16,18,11); line(18,11,21,14); break;
        case Log:
            p.drawRoundedRect(QRectF(3,4,18,16),3,3); line(7,9,10,12); line(10,12,7,15); line(13,15,18,15); break;
        case Play:
        case Test: {
            QPainterPath path; path.moveTo(8,5); path.lineTo(19,12); path.lineTo(8,19); path.closeSubpath();
            p.setBrush(ink); p.setPen(Qt::NoPen); p.drawPath(path); break; }
        case Stop: p.setBrush(ink); p.setPen(Qt::NoPen); p.drawRoundedRect(QRectF(6,6,12,12),2,2); break;
        case Target: p.drawEllipse(QPointF(12,12),7,7); p.drawEllipse(QPointF(12,12),3,3); line(12,2,12,6); line(18,12,22,12); break;
        case Plus: line(5,12,19,12); line(12,5,12,19); break;
        case Capture: p.drawRoundedRect(QRectF(3,6,18,14),3,3); p.drawEllipse(QPointF(12,13),4,4); line(8,6,9,3); line(9,3,15,3); line(15,3,16,6); break;
        case Trash: line(4,6,20,6); line(9,3,15,3); line(6,6,7,21); line(7,21,17,21); line(17,21,18,6); line(10,10,10,17); line(14,10,14,17); break;
        case Up: line(12,19,12,5); line(6,11,12,5); line(12,5,18,11); break;
        case Down: line(12,5,12,19); line(6,13,12,19); line(12,19,18,13); break;
        case Save: p.drawRoundedRect(QRectF(4,3,16,18),2,2); p.drawRect(QRectF(8,3,8,6)); p.drawRoundedRect(QRectF(8,14,8,7),1,1); break;
        case Folder: p.drawRoundedRect(QRectF(3,7,18,13),2,2); line(3,7,3,4); line(3,4,10,4); line(10,4,13,7); break;
        case More: p.setBrush(ink); for (int x : {5,12,19}) p.drawEllipse(QPointF(x,12),1,1); break;
        case Shield: { QPainterPath path; path.moveTo(12,3); path.lineTo(20,6); path.lineTo(19,14); path.quadTo(17,19,12,22); path.quadTo(7,19,5,14); path.lineTo(4,6); path.closeSubpath(); p.drawPath(path); line(8,12,11,15); line(11,15,16,9); break; }
        case Check: line(5,12,10,17); line(10,17,20,7); break;
        case Monitor: p.drawRoundedRect(QRectF(3,3,18,14),2,2); line(12,17,12,21); line(8,21,16,21); break;
        case Layers: line(3,8,12,3); line(12,3,21,8); line(21,8,12,13); line(12,13,3,8); line(3,13,12,18); line(12,18,21,13); line(3,17,12,22); line(12,22,21,17); break;
        case Copy: p.drawRoundedRect(QRectF(8,8,13,13),2,2); line(4,16,3,16); line(3,16,3,3); line(3,3,16,3); line(16,3,16,4); break;
        case Refresh: p.drawArc(QRectF(4,4,16,16),40*16,280*16); line(20,4,20,10); line(14,10,20,10); break;
        case Clock: p.drawEllipse(QPointF(12,12),9,9); line(12,6,12,12); line(12,12,16,14); break;
        }
        pixmap.setDevicePixelRatio(2.0);
        return pixmap;
    };
    QIcon result;
    result.addPixmap(paint(color), QIcon::Normal, QIcon::Off);
    result.addPixmap(paint(QColor("#0D1925")), QIcon::Normal, QIcon::On);
    result.addPixmap(paint(QColor("#788DA0")), QIcon::Disabled, QIcon::Off);
    return result;
}

inline QLabel *label(const QString &text, const char *name = "HintText", bool wrap = false)
{
    auto *result = new QLabel(text);
    result->setObjectName(name);
    result->setWordWrap(wrap);
    result->setTextFormat(Qt::PlainText);
    result->setMinimumWidth(0);
    return result;
}

inline QFrame *card(const char *name = "Card")
{
    auto *result = new QFrame;
    result->setObjectName(name);
    return result;
}

inline QVBoxLayout *cardLayout(QWidget *widget, int margin = 8)
{
    auto *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(margin, margin, margin, margin);
    layout->setSpacing(6);
    return layout;
}

inline void pageHeading(QVBoxLayout *layout, const QString &title, const QString &subtitle)
{
    auto *copy = new QVBoxLayout;
    copy->setSpacing(3);
    copy->addWidget(label(title, "PageTitle"));
    copy->addWidget(label(subtitle, "PageSubtitle", true));
    layout->addLayout(copy);
}

inline QPushButton *action(const QString &text, Icon glyph, const char *name = "GhostButton")
{
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    const QString kind = QString::fromLatin1(name);
    const QColor ink = kind == "PrimaryButton" ? QColor("#FFFFFF")
        : kind.contains("Danger") ? QColor("#F17E88") : QColor("#DDE7EF");
    button->setIcon(icon(glyph, ink));
    button->setIconSize(QSize(16,16));
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumWidth(0);
    return button;
}

inline QPushButton *iconAction(Icon glyph, const QString &description, bool danger = false)
{
    auto *button = action(QString(), glyph, danger ? "IconDangerButton" : "IconButton");
    button->setToolTip(description);
    button->setAccessibleName(description);
    button->setFixedSize(26,26);
    return button;
}

class ComboBox : public QComboBox
{
public:
    explicit ComboBox(QWidget *parent = nullptr) : QComboBox(parent) {
        setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        setMinimumContentsLength(5);
        setMinimumWidth(0);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
protected:
    void wheelEvent(QWheelEvent *event) override {
        if (view() && view()->isVisible()) QComboBox::wheelEvent(event);
        else event->ignore();
    }
};

}

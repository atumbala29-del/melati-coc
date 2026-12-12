#include "Command.h"
#include "../UiLanguage.h"

#include <QButtonGroup>
#include <QFile>
#include <QFontMetrics>
#include <QPainter>
#include <QPixmapCache>

namespace
{
QPixmap texture(const QString &name)
{
    const QString key = ":/themes/command/" + name + ".png";
    QPixmap cached;
    if (!QPixmapCache::find(key, &cached)) {
        cached.load(key);
        QPixmapCache::insert(key, cached);
    }
    return cached;
}

// Stretch only the center so angled caps and the selected check stay round.
void strip(QPainter &p, QRect r, const QString &name, int cap)
{
    const QPixmap sprite = texture(name);
    if (sprite.isNull()) return;
    const int edge = qMin(r.width()/2, qRound(qreal(cap) * r.height()/sprite.height()));
    const int w = sprite.width(), h = sprite.height();
    p.drawPixmap(QRect(r.left(),r.top(),edge,r.height()),sprite,QRect(0,0,cap,h));
    p.drawPixmap(r.adjusted(edge,0,-edge,0),sprite,QRect(cap,0,w-2*cap,h));
    p.drawPixmap(QRect(r.right()-edge+1,r.top(),edge,r.height()),sprite,QRect(w-cap,0,cap,h));
}

void focus(QPainter &p, const QWidget *w)
{
    if (!w->hasFocus()) return;
    p.setPen(QPen(QColor("#FFF2BE"),1,Qt::DashLine));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(w->rect().adjusted(5,3,-6,-4),5,5);
}
}

void Command::text(QPainter &p, QRect area, const QString &value, int pixels,
                   QColor color, bool bold, Qt::Alignment alignment)
{
    if (area.isEmpty()) return;
    QFont font = p.font();
    font.setWeight(bold ? QFont::Bold : QFont::Normal);
    font.setPixelSize(qMax(10,pixels));
    const int advance = QFontMetrics(font).horizontalAdvance(value);
    if (advance > area.width())
        font.setPixelSize(qMax(10,pixels*area.width()/advance));
    p.setFont(font);
    p.setPen(color);
    p.drawText(area,alignment,QFontMetrics(font).elidedText(value,Qt::ElideRight,area.width()));
}

void Command::glyph(QPainter &p, int tile, QPoint center, int side)
{
    const QRect src(tile%8*48,tile/8*48,48,48);
    p.drawPixmap(QRect(center.x()-side/2,center.y()-side/2,side,side),texture("icons"),src);
}

void Command::header(QPainter &p, const QRect &area)
{
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.fillRect(area,QColor("#000D16"));
    const int h = area.height();
    const int right = area.width()+12*h/110;
    const int w = qMin(right,h*890/110);
    p.drawPixmap(QRect(right-w,1,w,h-1),texture("deck"));
    QLinearGradient shade(0,0,area.width(),0);
    shade.setColorAt(0,QColor("#000D16"));
    if (area.width()<700) {
        shade.setColorAt(.33,QColor("#000D16"));
        shade.setColorAt(.69,QColor(0,13,22,105));
    } else {
        shade.setColorAt(.22,QColor("#000D16"));
        shade.setColorAt(.37,Qt::transparent);
    }
    shade.setColorAt(1,Qt::transparent);
    p.fillRect(area,shade);
    p.drawPixmap(QRect(0,h*12/110,59*h/110,52*h/110),texture("accent"));
}

void Command::Brand::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setRenderHint(QPainter::Antialiasing);
    const int h = height()*109/132;
    p.drawPixmap(rect(),texture("brand"));
    text(p,QRect(0,h,width(),height()-h),"v1.0.0",height()*14/132,QColor("#D4EBFF"),false,Qt::AlignCenter);
}

void Command::Navigation::paintEvent(QPaintEvent *event)
{
    if (!UiLanguage::isCommand()) return QToolButton::paintEvent(event);
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (isChecked()) strip(p,rect().adjusted(0,-5,0,5),"nav",22);
    else if (underMouse()) p.fillRect(rect(), QColor("#082C40"));
    const int index = group() ? group()->id(this) : -1;
    const bool fromAtlas = index>=0 && index<5;
    const int side = fromAtlas ? height()*48/51 : height()/2;
    const int left = width()/3;
    const QRect mark(width()/5-side/2,(height()-side)/2,side,side);
    const int tile=28+index;
    auto pic = fromAtlas ? texture("icons").copy(tile%8*48,tile/8*48,48,48)
                         : icon().pixmap(mark.size(),devicePixelRatioF());
    if (isChecked()) {
        QPainter tint(&pic);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(pic.rect(),QColor("#FFDA66"));
    }
    p.drawPixmap(mark,pic);
    Command::text(p,rect().adjusted(left,0,-8,0),QToolButton::text(),qMax(12,height()/3),Qt::white,true);
    focus(p,this);
}

void Command::Button::paintEvent(QPaintEvent *event)
{
    if (!UiLanguage::isCommand()) return QPushButton::paintEvent(event);
    const QString name = objectName();
    const bool start = name=="DashStartButton", stop = name=="DashStopButton";
    const bool action = start || stop || name=="DashAttackButton";
    const int h = height();
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) p.setOpacity(action ? .71 : .74);
    if (isDown()) p.translate(0,1);
    if (name=="DashDisclosure") {
        const QString title = UiLanguage::isEnglish() ? "Advanced Settings" : "Pengaturan Tambahan";
        Command::text(p,rect().adjusted(0,0,-h,0),title,h*2/3,Qt::white,true);
        p.setPen(QPen(QColor("#55FFDD"),2));
        const int x=width()-h/2, y=h/2, d=isChecked() ? 3 : -3;
        p.drawPolyline(QPolygon({{x-5,y+d},{x,y-d},{x+5,y+d}}));
    } else if (action) {
        strip(p,rect(),start ? "start" : stop ? "stop" : "attack",36);
        const int pixels = qMax(12,h*22/81);
        QFont f = p.font();
        f.setPixelSize(pixels);
        f.setBold(true);
        const int length = qMin(width()-h,QFontMetrics(f).horizontalAdvance(QPushButton::text()));
        const int left = (width()-length-h/2)/2;
        glyph(p,start ? 21 : stop ? 22 : 20,QPoint(left+h/6,h/2),h*48/81);
        Command::text(p,QRect(left+h/2-1,0,length+3,h),QPushButton::text(),pixels,
                      start || stop ? Qt::white : QColor("#FFE8A5"),true,Qt::AlignCenter);
    } else {
        strip(p,rect(),isChecked() ? "active" : "idle",43);
        QString caption = QPushButton::text();
        if (name=="DashboardModeUpgradeFarm" || name=="DashboardAfterUpgrade") caption="UPGRADE + FARM";
        if (name=="DashboardModeRank") caption="RANK";
        if (name=="DashboardAfterFarm") caption=UiLanguage::isEnglish() ? "FARM ONLY" : "FARM SAJA";
        int margin = isChecked() ? h : h/3;
        Command::text(p,rect().adjusted(margin,0,-margin,0),caption,qMax(11,h*16/43),Qt::white,true,Qt::AlignCenter);
    }
    if (underMouse() && isEnabled())
        p.fillRect(rect().adjusted(6,4,-6,-4),QColor(120,224,255,20));
    focus(p,this);
}

QString Command::style(QString base)
{
    QFile overrides(":/themes/command/Command.qss");
    if (!overrides.open(QIODevice::ReadOnly)) return base;
    // Retain the shared editor geometry and replace its legacy teal palette.
    static const std::pair<const char *,const char *> colors[] = {
        {"#0B1D24","#000D16"},{"#0F252D","#02121E"},{"#0D232A","#031421"},
        {"#142D35","#062333"},{"#102830","#031827"},{"#132E36","#071D2C"},
        {"#122B33","#062232"},{"#31565E","#145674"},{"#45636B","#365A72"},
        {"#162F37","#0A2131"},{"#1B3941","#093149"},{"#21434A","#0A3A50"},
        {"#12534F","#00564E"},{"#0A2027","#020F1A"},{"#3B5C64","#196285"},
        {"#70E9DE","#04F8CB"},{"#F8DB83","#FFDB64"},{"#B7C9CD","#C0D6E6"}
    };
    for (const auto &entry : colors)
        base.replace(entry.first,entry.second,Qt::CaseInsensitive);
    return base + '\n' + QString::fromUtf8(overrides.readAll());
}

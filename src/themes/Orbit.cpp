#include "Orbit.h"
#include "Command.h"
#include "../UiLanguage.h"

#include <QFile>
#include <QHash>
#include <QLayout>
#include <QLabel>
#include <QStyle>
#include <QPolygonF>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QRegularExpression>

namespace
{
void light(QPainter &p, QPointF center, qreal radius, QColor color)
{
    QRadialGradient gradient(center,radius);
    gradient.setColorAt(0,color);
    color.setAlpha(0);
    gradient.setColorAt(1,color);
    p.setBrush(gradient);
    p.setPen(Qt::NoPen);
    p.drawEllipse(center,radius,radius);
}

void drawOrbit(QPainter &p, QPointF center, qreal radius)
{
    p.save();
    p.translate(center);
    p.scale(radius/50.0,radius/50.0);
    p.rotate(-14);
    light(p,{-32,-30},116,QColor(83,91,255,155));
    light(p,{21,-20},95,QColor(157,84,255,142));

    // Far arcs pass behind the planet. Vary the density to give the rings depth.
    const auto rings = [&p](bool front) {
        p.setBrush(Qt::NoBrush);
        for (int i=0; i<33; ++i) {
            const qreal r = 74 + i*1.53;
            const int opacity = i==0 || i==16 || i==23 ? 210 : (i%7<3 ? 77 : 23);
            QColor c = i<16 ? QColor("#86E5FF") : QColor("#D2BDFF");
            c.setAlpha(front ? opacity : opacity/2);
            p.setPen(QPen(c, i==16 ? 1.6 : .72));
            p.drawArc(QRectF(-r,-.214*r,r*2,.428*r),front ? 180*16 : 0,180*16);
        }
        for (const qreal r : {132.,164.,219.}) {
            p.setPen(QPen(QColor(149,174,255,115),.7));
            p.drawArc(QRectF(-r,-.214*r,2*r,.428*r),front ? 180*16 : 0,180*16);
        }
    };
    rings(false);

    QPainterPath globe;
    globe.addEllipse(QPointF(),50,50);
    QRadialGradient surface(-26,-42,98);
    surface.setColorAt(0,QColor("#C4FEFF"));
    surface.setColorAt(.11,QColor("#6CCFFB"));
    surface.setColorAt(.32,QColor("#6378EA"));
    surface.setColorAt(.6,QColor("#5044B9"));
    surface.setColorAt(.86,QColor("#231C5E"));
    surface.setColorAt(1,QColor("#100F34"));
    p.fillPath(globe,surface);
    p.save();
    p.setClipPath(globe,Qt::IntersectClip);
    p.setBrush(Qt::NoBrush);
    QRandomGenerator noise(191);
    for (int i=-58; i<53; ++i) {
        const qreal y = i + noise.generateDouble();
        const int alpha = 10+noise.bounded(39);
        p.setPen(QPen(i%5<2 ? QColor(207,236,255,alpha) : QColor(48,29,151,alpha),.4+noise.generateDouble()));
        QPainterPath band;
        band.moveTo(-52,y);
        band.cubicTo(-32,y+11,-10,y+9,5,y+9);
        band.cubicTo(25,y+10,37,y+6,53,y);
        p.drawPath(band);
    }
    QRadialGradient shadow(24,26,75);
    shadow.setColorAt(0,QColor(5,7,38,240));
    shadow.setColorAt(.62,QColor(4,8,47,184));
    shadow.setColorAt(1,QColor(27,21,121,0));
    p.fillPath(globe,shadow);
    QRadialGradient rim(0,0,50);
    rim.setColorAt(0,QColor(134,142,255,0));
    rim.setColorAt(.85,QColor(134,142,255,0));
    rim.setColorAt(.97,QColor(110,162,255,67));
    rim.setColorAt(1,QColor(187,232,255,181));
    p.fillPath(globe,rim);
    p.restore();
    rings(true);
    for (auto pt : {QPointF(-130,-5),QPointF(158,9),QPointF(73,5)}) {
        light(p,pt,8,QColor(121,232,255,163));
        p.setBrush(QColor("#D7FAFF"));
        p.drawEllipse(pt,1.8,1.8);
    }
    p.restore();
}

QPixmap sky(const QSize &size, qreal dpr, bool tools)
{
    const qreal w=size.width(), h=size.height();
    QPixmap image(size*dpr);
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(.5,.5,w-1,h-1),13,13);
    QLinearGradient background(0,0,w,h);
    background.setColorAt(0,QColor("#1B2047"));
    background.setColorAt(.35,QColor("#151C40"));
    background.setColorAt(.81,QColor("#211E55"));
    background.setColorAt(1,QColor("#171731"));
    p.fillPath(clip,background);
    p.setClipPath(clip);
    // Leave a clear area for the section picker and scope badge on Tools.
    const qreal cx = tools ? qMin(.49*w,w-425.0) : .70*w;
    light(p,{cx-103,0},231,QColor(45,85,219,110));
    light(p,{cx+126,h+40},216,QColor(136,42,245,147));
    QRandomGenerator stars(101);
    for (int i=0; i<size.width()/3; ++i) {
        const qreal x = stars.generateDouble()*w, y = stars.generateDouble()*h;
        if (x < w*.32) continue;
        const qreal r = stars.generateDouble()*.84+.14;
        const int alpha = 42+stars.bounded(160);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(206,233,255,alpha));
        p.drawEllipse(QPointF(x,y),r,r);
        if (i%23==0) {
            light(p,{x,y},6,QColor(102,154,255,118));
            p.setPen(QPen(QColor(207,219,255,165),.7));
            p.drawLine(QPointF(x-3,y),QPointF(x+3,y));
            p.drawLine(QPointF(x,y-3),QPointF(x,y+3));
        }
    }
    drawOrbit(p,{cx,h*.59},qMin(h*.62,w*(tools ? .040 : .063)));
    QLinearGradient fade(0,0,w,0);
    fade.setColorAt(0,QColor(26,31,70,243));
    fade.setColorAt(tools ? .29 : .41,QColor(21,28,64,198));
    fade.setColorAt(tools ? .41 : .61,QColor(23,27,67,0));
    fade.setColorAt(.80,QColor(18,20,45,0));
    fade.setColorAt(1,QColor(16,18,44,205));
    p.fillPath(clip,fade);
    p.setClipping(false);
    p.setPen(QPen(QColor("#434778"),1));
    p.setBrush(Qt::NoBrush);
    p.drawPath(clip);
    return image;
}
}

Orbit::Banner::Banner(QWidget *parent) : QWidget(parent)
{
    setObjectName("PageBanner");
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
}

void Orbit::Banner::applyTheme(bool compact, int scale)
{
    m_orbit=UiLanguage::isOrbit();
    const bool command = UiLanguage::isCommand();
    const QMargins padding = compact ? QMargins(14,5,12,5) : QMargins(19,12,16,12);
    layout()->setContentsMargins(command ? QMargins(62*scale/100,2,12,12) : m_orbit ? padding : QMargins());
    const bool small = command && scale<85;
    if (property("small").toBool()!=small) {
        setProperty("small",small);
        for (auto *caption : findChildren<QLabel *>()) {
            caption->style()->unpolish(caption);
            caption->style()->polish(caption);
            caption->updateGeometry();
        }
    }
    for (int i=0; i<layout()->count(); ++i) {
        if (auto *copy=layout()->itemAt(i)->layout())
            layout()->setAlignment(copy,command ? Qt::AlignVCenter : Qt::Alignment{});
    }
    setMinimumHeight(command ? 110*scale/100 : m_orbit ? (compact ? 52 : 72) : 0);
    if (auto *accent = findChild<QWidget *>("TgHeadingAccent"))
        accent->setVisible(!m_orbit && !command);
    for (int i=0; i<layout()->count(); ++i) {
        auto *item = layout()->itemAt(i);
        if (item->widget() && item->widget()->objectName()=="TgProfilePill")
            item->setAlignment(m_orbit || findChild<QWidget *>("ToolsSectionPicker") ? Qt::AlignVCenter : Qt::AlignTop);
    }
    m_backdrop=QPixmap();
    updateGeometry();
    update();
}

void Orbit::Banner::paintEvent(QPaintEvent *)
{
    if (UiLanguage::isCommand()) {
        QPainter painter(this);
        Command::header(painter,rect());
        return;
    }
    if (!m_orbit) return;
    const qreal ratio=devicePixelRatioF();
    if (m_backdrop.size()!=size()*ratio || m_backdrop.devicePixelRatio()!=ratio)
        m_backdrop = sky(size(),ratio,findChild<QWidget *>("ToolsSectionPicker")!=nullptr);
    QPainter painter(this);
    painter.drawPixmap(0,0,m_backdrop);
}

QPixmap Orbit::mark(qreal scale)
{
    QPixmap image(QSize(38,38)*scale);
    image.setDevicePixelRatio(scale);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient color(4,4,32,34);
    color.setColorAt(0,QColor("#8CFCFF"));
    color.setColorAt(.5,QColor("#779CFF"));
    color.setColorAt(1,QColor("#C59BFF"));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QBrush(color),1.1));
    p.drawPolygon(QPolygonF{{19,1},{34,9.6},{34,28.4},{19,37},{4,28.4},{4,9.6}});
    p.setBrush(color);
    p.setPen(Qt::NoPen);
    p.drawPolygon(QPolygonF{{8,25},{8,10},{19,17},{30,10},{30,25},{25.6,27.5},
                          {25.6,18.4},{19,22.6},{12.4,18.4},{12.4,27.5}});
    p.drawPolygon(QPolygonF{{15.8,25},{19,26.8},{22.2,25},{22.2,28.9},{19,30.7},{15.8,28.9}});
    return image;
}

QString Orbit::style(QString base)
{
    if (UiLanguage::isCommand()) return Command::style(base);
    if (!UiLanguage::isOrbit()) return base;
    QFile overrides(":/themes/orbit/Orbit.qss");
    if (!overrides.open(QIODevice::ReadOnly)) return base;

    // Resolve the shared editor and legacy style colors once on a theme change.
    // Match only literal colors, never arbitrary fragments of widget selectors.
    static const QHash<QString,QString> palette = [] {
        QHash<QString,QString> colors;
        auto group = [&](const QString &value,const QString &sources) {
            for (const auto &s : sources.split(' '))
                colors.insert("#"+s,"#"+value);
        };
        group("090D1B","0B1521 0B1D24 101923");
        group("0E1428","101E2D 0D232A 0A2027 0B2028 0F2031 0C252D 081C23 0E232A");
        group("151C31","112232 122B33 102830 182535 162F37 112A32 0F252D");
        group("1A223D","152638 132E36 19353D 142D35");
        group("263251","21454D 253A4D 21434A 1B3941 263B50 1C2D3E");
        group("232F51","1C4149 17363E 16343C 1D444A");
        group("2E395C","30465B 31565E 344B52 3B555D");
        group("3A486B","45636B 52676D 49727A 48627B");
        group("EEF2FF","EDF5F7 ECF1F7 DDE7EF E8EEF5");
        group("CDD7F5","D3E3E7");
        group("AAB6D5","B7C9CD A6B7C7 ABC2C7");
        group("8E9BBE","72869A 71858C 879FA5 90A5A9 81959C 8094A5");
        group("1B233B","20343B 243A41");
        group("69EEFF","70E9DE 00E6CF ABF8EF");
        group("62D9FF","00CDBB 00A99A");
        group("99A9FF","318F88 408C87 246E5B");
        group("1D2D51","103A3C 103238 0A252A 083D3D 233B36");
        group("304481","154B4D 12534F 174344 14615C 095750 087B73 087A70");
        group("C2B2FF","F8DB83 F1CA68 D9B765 E5B94F E3BE73 E6C878");
        group("7D70EC","A98A47 92743C 786742 786035");
        group("312958","4C4328 4C4428 393527 342C1D 5A4A2F");
        group("473E79","51462D 6A552B");
        group("A1F9FA","F6D881 F4D379");
        group("7DA3FF","C69736 B88A2F");
        group("091127","261D09");
        group("FFABB9","FFB1AF F17E88");
        group("F27296","E65C65");
        group("3C203C","502C32 2A2025 37262C 40282E");
        group("633253","71343D 66373E");
        return colors;
    }();
    static const QRegularExpression hex("#[0-9a-fA-F]{6}\\b");
    auto it=hex.globalMatch(base);
    QString result;
    result.reserve(base.size()+4096);
    qsizetype start=0;
    while (it.hasNext()) {
        const auto match=it.next();
        result+=QStringView(base).mid(start,match.capturedStart()-start);
        result+=palette.value(match.captured().toUpper(),match.captured());
        start=match.capturedEnd();
    }
    result+=QStringView(base).mid(start);
    result+=QString::fromUtf8(overrides.readAll());
    return result;
}

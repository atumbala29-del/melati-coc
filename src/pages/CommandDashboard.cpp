#include "DashboardPage.h"
#include "../UiLanguage.h"
#include "../themes/Command.h"
#include "../widgets/ToggleSwitch.h"

#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

namespace
{
enum Panel { License, Session, Controls, Modes, Upgrades, Advanced, PanelCount };
const int designWidth[] = {618,559,1194,1194,640,537};
const QColor gold("#FFDA68"), mint("#00FFD1"), ice("#CCE3F5");

QPolygonF bevel(QRectF r, qreal cut)
{
    const qreal l=r.left(), t=r.top(), b=r.bottom(), e=r.right();
    return {{l+cut,t},{e-cut,t},{e,t+cut},{e,b-cut},{e-cut,b},{l+cut,b},{l,b-cut},{l,t+cut}};
}

void frame(QPainter &p, QRect box, int bar)
{
    const QRectF bounds = QRectF(box).adjusted(.8,.8,-.8,-.8);
    const auto outline = bevel(bounds,bar/6.);
    QLinearGradient surface(bounds.topLeft(),bounds.bottomRight());
    surface.setColorAt(0,QColor("#031928"));
    surface.setColorAt(.35,QColor("#000C17"));
    surface.setColorAt(.73,QColor("#001A27"));
    surface.setColorAt(1,QColor("#000D19"));
    p.setPen(Qt::NoPen);
    p.setBrush(surface);
    p.drawPolygon(outline);
    p.save();
    p.setClipRect(QRect(box.x(),box.y(),box.width(),bar));
    QLinearGradient header(bounds.left(),bounds.top(),bounds.left(),bounds.top()+bar);
    header.setColorAt(0,QColor("#0B354A"));
    header.setColorAt(.22,QColor("#051E30"));
    header.setColorAt(1,QColor(1,18,30,45));
    p.setBrush(header);
    p.drawPolygon(outline);
    p.restore();
    p.setBrush(Qt::NoBrush);
    QLinearGradient rim(bounds.topLeft(), bounds.topRight());
    rim.setColorAt(0,QColor("#00DFFF"));
    rim.setColorAt(.03,QColor("#20F1FF"));
    rim.setColorAt(.22,QColor("#589DC2"));
    rim.setColorAt(.6,QColor("#195579"));
    rim.setColorAt(1,QColor("#00D8FA"));
    p.setPen(QPen(rim,1.15));
    p.drawPolygon(outline);
    p.setPen(QColor("#215069"));
    if (bar<box.height()) p.drawLine(box.left()+4,box.top()+bar,box.right()-4,box.top()+bar);
    QLinearGradient gleam(bounds.left(),0,bounds.left()+box.width()*.24,0);
    gleam.setColorAt(0,QColor("#1BE7FF"));
    gleam.setColorAt(.3,QColor("#21C6EA"));
    gleam.setColorAt(1,Qt::transparent);
    p.setPen(QPen(gleam,1.8));
    p.drawLine(box.left()+8,box.top()+1,box.left()+box.width()/4,box.top()+1);
    QRadialGradient halo(bounds.topLeft(),bar*1.7);
    halo.setColorAt(0,QColor(13,219,247,42));
    halo.setColorAt(1,Qt::transparent);
    p.setBrush(halo);
    p.setPen(Qt::NoPen);
    p.drawPolygon(outline);
}

void chip(QPainter &p, QRect box, QColor accent)
{
    p.setPen(accent);
    const QColor shade = accent.darker(670);
    p.setBrush(shade);
    p.drawPolygon(bevel(box,box.height()*.31));
}
}

// The two layouts share the actual widgets. Empty placeholders preserve the
// original nested layouts, their order and stretches across live theme changes.
class DashboardPage::CommandView final : public QWidget
{
    struct Control {
        QWidget *widget;
        QWidget *placeholder;
        QLayout *home;
        Panel panel;
        QRect design;
        int pixels;
        Qt::Alignment alignment;
        Qt::Alignment originalAlignment;
        QString originalStyle;
        bool wrapped;
    };
    DashboardPage *d;
    QList<Control> controls;
    QRect boxes[PanelCount];
    int scale = 70;
    bool mounted = false;
    int px(int n) const { return qRound(n*scale/100.); }
    QRect map(Panel panel, QRect r) const
    {
        const QRect &box=boxes[panel];
        const auto x=[&](int n){return qRound(n*box.width()/qreal(designWidth[panel]));};
        return {box.x()+x(r.x()),box.y()+px(r.y()),x(r.width()),px(r.height())};
    }

    void add(QWidget *w, Panel panel, QRect design, int pixels=0, Qt::Alignment alignment=Qt::AlignCenter)
    {
        auto *parent = w->parentWidget();
        auto *anchor = new QWidget(parent);
        anchor->hide();
        auto *label = qobject_cast<QLabel *>(w);
        controls.append({w,anchor,parent->layout(),panel,design,pixels,alignment,
                         label ? label->alignment() : Qt::Alignment{},w->styleSheet(),label && label->wordWrap()});
    }

    void arrange()
    {
        const bool stack = width()<790;
        const int top = stack ? 376 : 188;
        const int bottom = top+377;
        const int gap=px(17);
        const int left = stack ? width() : (width()-gap)*618/1177;
        const int lower = stack ? width() : (width()-gap)*640/1177;
        boxes[License]={0,0,left,px(170)};
        boxes[Session]={stack ? 0 : left+gap,stack ? px(188) : 0,
                        stack ? width() : width()-left-gap,px(170)};
        boxes[Controls]={0,px(top),width(),px(141)};
        boxes[Modes]={0,px(top+157),width(),px(203)};
        boxes[Upgrades]={0,px(bottom),lower,px(314)};
        boxes[Advanced]={stack ? 0 : lower+gap,px(bottom+(stack ? 331 : 0)),
                         stack ? width() : width()-lower-gap,px(d->m_advancedButton->isChecked() ? 314 : 64)};
        setFixedHeight(qMax(boxes[Advanced].bottom(),boxes[Upgrades].bottom())+1);
        if (!mounted) return;
        d->m_commandUpgrade->setGeometry(boxes[Upgrades]);
        for (const Control &c : controls) {
            QRect area=map(c.panel,c.design);
            if (width()<675 && c.widget==d->m_runtimeStateBadge)
                area=map(Controls,{1052,9,122,31});
            if (width()<675 && c.widget==d->m_runtimeContextLabel)
                area.adjust(14,0,-6,0);
            if (c.panel==Upgrades) area.translate(-boxes[Upgrades].topLeft());
            if (qobject_cast<ToggleSwitch *>(c.widget)) {
                area.setLeft(area.right()-px(60)+1);
            } else if (c.pixels) {
                auto *label=static_cast<QLabel *>(c.widget);
                const int fontSize=qMax(10,px(c.pixels));
                QColor color = c.pixels>=19 ? Qt::white : ice;
                if (label==d->m_sessionDuration) color=gold;
                if (label==d->m_runtimeStateBadge || label==d->m_licenseStatusLabel) color=mint;
                QString css=QString("QLabel { background:transparent; padding:0; border:0; color:%1; font-size:%2px; font-weight:%3; }")
                    .arg(color.name()).arg(fontSize).arg(c.pixels>=19 || color!=ice ? 700 : 400);
                if (label==d->m_licenseStatusLabel)
                    css+="QLabel[active=false] { color:#FFDA68; }";
                if (css!=label->styleSheet()) label->setStyleSheet(css);
            }
            c.widget->setGeometry(area);
        }
        update();
    }

public:
    explicit CommandView(DashboardPage *page) : d(page)
    {
        setObjectName("CommandDashboard");
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        hide();
        d->m_commandUpgrade=new QWidget(this);
        d->m_commandUpgrade->setObjectName("CommandUpgradeTargets");
        const auto left=Qt::AlignLeft|Qt::AlignVCenter;
#ifdef MELATI_DEVELOPER_OFFLINE
        add(d->m_targetLabel,License,{401,95,207,34},17,left);
#else
        add(d->m_licenseStatusLabel,License,{435,9,165,31},14);
        add(d->m_licenseRemainingLabel,License,{142,75,225,31},22,left);
        add(d->m_licenseVerifiedLabel,License,{142,126,225,29},14,left);
        add(d->m_licenseExpiryLabel,License,{404,76,202,30},14,left);
        add(d->m_licenseDeviceLabel,License,{404,126,202,29},14,left);
#endif
        add(d->m_sessionDuration,Session,{451,10,84,30},15);
        add(d->m_sessionAttackCount,Session,{20,117,116,29},22);
        add(d->m_sessionWallCount,Session,{148,117,116,29},22);
        add(d->m_sessionRecoveryCount,Session,{275,117,116,29},22);
        add(d->m_resolutionLabel,Session,{400,117,145,29},19);
        add(d->m_runtimeContextLabel,Controls,{253,7,768,36},15,left);
        add(d->m_runtimeStateBadge,Controls,{1077,9,93,31},14);
        add(d->m_btnRuntimeStart,Controls,{10,53,437,81});
        add(d->m_btnRuntimeStop,Controls,{448,53,362,81});
        add(d->m_btnRuntimeAttack,Controls,{811,53,373,81});
        add(d->m_btnUpgradeFarm,Modes,{228,52,317,43});
        add(d->m_btnFarmOnly,Modes,{554,52,313,43});
        add(d->m_btnRank,Modes,{875,52,307,43});
        add(d->m_btnSpellBaseCenter,Modes,{228,101,464,43});
        add(d->m_btnSpellCustomPoints,Modes,{701,101,481,43});
        add(d->m_btnAfterFarm,Modes,{228,148,464,43});
        add(d->m_btnAfterUpgrade,Modes,{701,148,481,43});
        int index=0;
        for (auto *w : {d->m_wallEnabled,d->m_buildingEnabled,d->m_heroEnabled,d->m_troopsEnabled})
            add(w,Upgrades,{549,78+index++*59,60,34});
        add(d->m_advancedButton,Advanced,{85,4,439,34});
        index=0;
        for (auto *w : {d->m_eventToggle,d->m_battlePopupToggle,d->m_rememberWindowToggle})
            add(w,Advanced,{456,87+index++*78,60,34});
        connect(d->m_advancedButton,&QPushButton::toggled,this,[this](bool opened){
            if (!mounted) return;
            for (auto *w : {d->m_eventToggle,d->m_battlePopupToggle,d->m_rememberWindowToggle})
                w->setVisible(opened);
            arrange();
        });
        for (auto *b : {d->m_btnUpgradeFarm,d->m_btnRank,d->m_btnFarmOnly,d->m_btnAfterUpgrade})
            connect(b,&QPushButton::toggled,this,[this]{update();});
    }

    void activate(bool on)
    {
        if (on==mounted) return;
        mounted=on;
        for (const Control &c : controls) {
            auto *w = c.widget;
            if (on) {
                delete c.home->replaceWidget(w,c.placeholder);
                w->setParent(c.panel==Upgrades ? d->m_commandUpgrade : this);
            } else {
                w->setParent(c.placeholder->parentWidget());
                delete c.home->replaceWidget(c.placeholder,w);
                w->setStyleSheet(c.originalStyle);
            }
            if (auto *label=qobject_cast<QLabel *>(w)) {
                label->setAlignment(on ? c.alignment : c.originalAlignment);
                label->setWordWrap(!on && c.wrapped);
            }
            w->setVisible(!on || c.panel!=Advanced || w==d->m_advancedButton || d->m_advancedButton->isChecked());
        }
        d->m_standardView->setVisible(!on);
        setVisible(on);
        if (on) arrange();
    }

    void fit(int percent) { scale=percent; arrange(); }

protected:
    void resizeEvent(QResizeEvent *) override { arrange(); }
    void paintEvent(QPaintEvent *) override;
};

void DashboardPage::CommandView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setRenderHint(QPainter::Antialiasing);
    const bool en=UiLanguage::isEnglish();
    const auto label=[&](Panel panel,QRect area,const QString &caption,int pixels,
                         QColor color=Qt::white,bool bold=true,bool center=false){
        Command::text(p,map(panel,area),caption,px(pixels),color,bold,
                      center ? Qt::AlignCenter : Qt::AlignLeft|Qt::AlignVCenter);
    };
    const auto icon=[&](Panel panel,int tile,int x,int y,int size=48){
        Command::glyph(p,tile,map(panel,{x,y,1,1}).topLeft(),px(size));
    };
    const auto rule=[&](Panel panel,int y){
        const QRect &box=boxes[panel];
        p.setPen(QColor("#284458"));
        p.drawLine(box.left()+px(20),box.top()+px(y),box.right()-px(20),box.top()+px(y));
    };
    for (int i=0;i<PanelCount;++i) frame(p,boxes[i],px(i>=Upgrades ? 64 : 47));

    for (Panel panel : {Modes,Upgrades,Advanced}) {
        if (panel==Advanced && !d->m_advancedButton->isChecked()) continue;
        const int inset=panel==Advanced ? 2 : 12;
        const QRect content=boxes[panel].adjusted(px(inset),px(panel==Modes ? 45 : 64),
                                                   -px(inset),-px(panel==Modes ? 7 : 14));
        QLinearGradient inner(content.topLeft(),content.bottomRight());
        inner.setColorAt(0,QColor(0,9,16,95));
        inner.setColorAt(1,QColor(3,22,33,100));
        p.setBrush(inner);
        p.setPen(QColor("#103045"));
        p.drawRoundedRect(content,px(15),px(15));
    }

    icon(License,0,38,24);
    label(License,{66,0,330,47},en ? "License" : "Lisensi",21);
    const QRect crest=map(License,{20,62,103,94});
    const int side=px(102);
    p.drawPixmap(QRect(crest.center().x()-side/2,crest.y(),side,px(94)),QPixmap(":/themes/command/crest.png"));
    p.setPen(QColor("#395167"));
    p.drawLine(map(License,{376,69,1,1}).topLeft(),map(License,{376,144,1,1}).topLeft());
#ifdef MELATI_DEVELOPER_OFFLINE
    chip(p,map(License,{506,10,94,30}),gold);
    label(License,{506,10,94,30},en ? "LOCAL" : "LOKAL",15,gold,true,true);
    label(License,{143,62,222,23},en ? "EDITION" : "EDISI",14,gold);
    label(License,{143,82,222,33},"Developer Offline",22);
    label(License,{143,118,225,23},en ? "No license server" : "Tanpa server lisensi",15,ice,false);
    label(License,{401,72,197,23},en ? "ADB TARGET" : "TARGET ADB",14,gold);
#else
    chip(p,map(License,{435,10,165,30}),d->m_licenseStatusLabel->property("active").toBool() ? mint : gold);
    label(License,{142,56,210,21},en ? "TIME LEFT" : "SISA WAKTU",14,gold);
    label(License,{142,107,217,20},en ? "Last verified" : "Verifikasi terakhir",15,gold);
    label(License,{404,56,201,21},en ? "EXPIRES" : "BERAKHIR",14,gold);
    label(License,{404,107,201,20},en ? "Device ID" : "ID Perangkat",15,gold);
#endif

    icon(Session,1,40,25);
    label(Session,{70,1,250,47},en ? "Session" : "Sesi",21);
    chip(p,map(Session,{416,10,127,30}),gold);
    icon(Session,27,436,25,45);
    const QString stats[]={en ? "ATTACKS" : "SERANGAN","WALL","RECOVERY",en ? "RESOLUTION" : "RESOLUSI"};
    const int offsets[]={20,148,275,400};
    for (int i=0;i<4;++i) {
        const int x=offsets[i],w=i==3 ? 145 : 116;
        const QRect tile=map(Session,{x,64,w,90});
        QLinearGradient fill(tile.topLeft(),tile.bottomRight());
        fill.setColorAt(0,QColor("#112B40"));
        fill.setColorAt(1,QColor("#03101D"));
        p.setBrush(fill);
        p.setPen(QColor("#345872"));
        p.drawRoundedRect(tile,px(8),px(8));
        icon(Session,i+2,x+w/2,84);
        label(Session,{x+2,98,w-4,22},stats[i],13,ice,false,true);
    }

    const int offset=width()<675 ? 37 : 0;
    icon(Controls,6,39,24,offset ? 35 : 48);
    label(Controls,{70,0,159+offset,47},en ? "Bot Control" : "Kontrol Bot",21);
    p.setPen(QColor("#3A607D"));
    p.drawLine(map(Controls,{204+offset,46,1,1}).topLeft(),map(Controls,{234+offset,1,1,1}).topLeft());
    const bool running=d->m_runtimeStateBadge->property("running").toBool();
    chip(p,map(Controls,{1050,10,126,31}),running ? mint : QColor("#77C7E9"));
    if (width()>=675) icon(Controls,running ? 25 : 1,1069,25,running ? 43 : 28);

    icon(Modes,7,46,23);
    label(Modes,{79,0,390,46},en ? "Operating Mode" : "Mode Operasi",21);
    const bool narrow=width()<690;
    const QString mode[]={
        narrow ? (en ? "Attack" : "Serangan") : (en ? "Attack Mode" : "Mode Serangan"),
        "Spell Drop",
        en ? "After Rank" : narrow ? "Usai Rank" : "Setelah Rank"
    };
    for (int i=0;i<3;++i) {
        const int y=73+i*48;
        icon(Modes,8+i,47,y);
        label(Modes,{75,y-18,146,36},mode[i],17,gold);
        if (i!=2) rule(Modes,y+24);
    }

    icon(Upgrades,11,42,32);
    label(Upgrades,{76,5,325,30},en ? "Automation Upgrades" : "Upgrade Otomatis",21);
    label(Upgrades,{76,33,326,24},en ? "Upgrade selected targets automatically." : "Upgrade target terpilih secara otomatis.",14,ice,false);
    chip(p,map(Upgrades,{410,13,213,37}),gold);
    icon(Upgrades,26,438,32,47);
    const QString current=d->m_btnRank->isChecked() ? "Rank" :
        d->m_btnFarmOnly->isChecked() ? "Farm Only" : "Farm + Auto Upgrade";
    label(Upgrades,{459,12,155,39},current,14,gold,true,true);
    const QString targets[]={"Wall · Upgrade More","Building","Hero","Troops"};
    const QString hints[]={
        en ? "Upgrade walls using Gold or Elixir." : "Upgrade Wall dengan Gold atau Elixir.",
        en ? "Automatically upgrade buildings." : "Upgrade bangunan secara otomatis.",
        en ? "Automatically upgrade heroes." : "Upgrade Hero secara otomatis.",
        en ? "Automatically upgrade troops." : "Upgrade pasukan secara otomatis."
    };
    p.save();
    if (!d->m_commandUpgrade->isEnabled()) p.setOpacity(.62);
    for (int i=0;i<4;++i) {
        const int y=95+i*59;
        icon(Upgrades,13+i,47,y);
        label(Upgrades,{80,y-23,445,24},targets[i],17);
        label(Upgrades,{80,y,445,22},hints[i],14,ice,false);
        if (i!=3) rule(Upgrades,y+29);
    }
    p.restore();

    icon(Advanced,12,48,32);
    label(Advanced,{85,34,433,23},en ? "Additional automation and behavior options." :
          "Opsi otomasi dan perilaku tambahan.",14,ice,false);
    if (!d->m_advancedButton->isChecked()) return;
    const QString settings[]={
        en ? "Event After Home" : "Event setelah Home",
        en ? "Battle Popup" : "Popup Pertempuran",
        en ? "Remember Window Position" : "Ingat Posisi Window"
    };
    const QString descriptions[]={
        en ? "Run the event after returning Home." : "Jalankan event setelah kembali ke Home.",
        en ? "Detect popups during battle." : "Deteksi popup selama pertempuran.",
        en ? "Save window size and position." : "Simpan ukuran dan posisi jendela."
    };
    for (int i=0;i<3;++i) {
        const int y=104+i*78;
        icon(Advanced,17+i,41,y);
        label(Advanced,{77,y-24,359,25},settings[i],17);
        label(Advanced,{77,y+1,359,22},descriptions[i],14,ice,false);
        if (i!=2) rule(Advanced,y+39);
    }
}

void DashboardPage::setupCommandView(QVBoxLayout *surface)
{
    m_commandView = new CommandView(this);
    surface->addWidget(m_commandView);
}

void DashboardPage::showCommandView(bool active)
{
    m_commandView->activate(active);
    updateRankState();
}

void DashboardPage::fitCommand(int scale)
{
    m_commandView->fit(scale);
}

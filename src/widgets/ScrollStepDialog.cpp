#include "ScrollStepDialog.h"
#include "../themes/TealGold.h"
#include "Studio.h"
#include "../core/ScrollStep.h"
#include "../UiLanguage.h"
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QScrollArea>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QString trText(const char *text) { return UiLanguage::translate(QString::fromUtf8(text)); }
class PathPreview : public QWidget {
public:
    QImage image;
    ScrollStep scroll;
    std::function<void(double,double)> picked;
    explicit PathPreview(QWidget *parent=nullptr) : QWidget(parent) {
        setMinimumHeight(110); setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setToolTip(trText("Klik gambar untuk posisi awal. Arah mengikuti gerakan jari."));
    }
    QRectF imageRect() const {
        const QSize source = image.isNull() ? QSize(1280,720) : image.size();
        QSize size=source; size.scale(contentsRect().size(),Qt::KeepAspectRatio);
        return QRectF((width()-size.width())/2.0,(height()-size.height())/2.0,size.width(),size.height());
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        auto r=imageRect(); p.fillRect(r,QColor("#172839"));
        if (!image.isNull()) p.drawImage(r,image);
        else { p.setPen(QColor("#DDE7EF")); p.drawText(r.adjusted(6,4,-6,-4),Qt::AlignTop|Qt::AlignHCenter,trText("Preview jalur • klik untuk posisi awal")); }
        auto map=[&](QPointF v){return QPointF(r.x()+r.width()*v.x()/100,r.y()+r.height()*v.y()/100);};
        QPointF start=map({scroll.x,scroll.y}), end=map(scroll.endPercent());
        p.setPen(QPen(QColor("#FFFFFF"),5)); p.drawLine(start,end);
        p.setPen(QPen(QColor("#00886C"),2)); p.drawLine(start,end);
        p.setBrush(QColor("#F0AE38")); p.drawEllipse(start,5,5);
        p.setBrush(QColor("#00886C")); p.drawEllipse(end,4,4);
        p.setPen(Qt::white); p.drawText(start+QPointF(8,-6),"1"); p.drawText(end+QPointF(8,-6),"2");
    }
    void mousePressEvent(QMouseEvent *event) override {
        const auto r=imageRect();
        if(event->button()==Qt::LeftButton && r.contains(event->position()) && picked)
            picked((event->position().x()-r.x())/r.width()*100,(event->position().y()-r.y())/r.height()*100);
    }
};
}

ScrollStepDialog::ScrollStepDialog(const QJsonObject &original, const QStringList &roles,
    Capture capture, QWidget *parent) : QDialog(parent)
{
    setObjectName("ScrollStepDialog"); setWindowTitle(trText("Atur scroll")); resize(480,500);
    auto *layout=new QVBoxLayout(this); layout->setContentsMargins(10,10,10,10); layout->setSpacing(6);
    TealGold::dialogHeader(this,layout,"position");
    auto *body=new QWidget; auto *bodyLayout=new QVBoxLayout(body); bodyLayout->setContentsMargins(0,0,4,0); bodyLayout->setSpacing(6);
    auto *area=new QScrollArea; area->setWidgetResizable(true); area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded); area->setWidget(body); layout->addWidget(area,1);
    auto *hint=new QLabel(trText("Posisi dan jarak memakai % layar emulator. Arah = gerakan jari.")); hint->setWordWrap(true); hint->setObjectName("HintText"); bodyLayout->addWidget(hint);
    auto *preview=new PathPreview; preview->setObjectName("ScrollPathPreview"); preview->setFixedHeight(125); bodyLayout->addWidget(preview);
    auto *captureButton=Studio::action(trText("Ambil layar"),Studio::Capture); captureButton->setObjectName("ScrollCapture"); bodyLayout->addWidget(captureButton,0,Qt::AlignLeft);
    auto *grid=new QGridLayout; grid->setHorizontalSpacing(8); grid->setVerticalSpacing(4); bodyLayout->addLayout(grid);
    auto spin=[&](const char *name,double low,double high,double value,int row,int col,const char *title) {
        auto *s=new QDoubleSpinBox; s->setObjectName(name); s->setRange(low,high); s->setDecimals(1); s->setSingleStep(1); s->setSuffix(" %"); s->setValue(value);
        grid->addWidget(new QLabel(trText(title)),row,col); grid->addWidget(s,row+1,col); return s;
    };
    ScrollStep initial; ScrollStep::parse(original,&initial);
    auto *x=spin("ScrollX",0,100,initial.x,0,0,"Awal X");
    auto *y=spin("ScrollY",0,100,initial.y,0,1,"Awal Y");
    auto *direction=new Studio::ComboBox; direction->setObjectName("ScrollDirection"); direction->setProperty("uiTranslateItems",true);
    for (const auto &entry: QList<QPair<QString,QString>>{{"Atas","UP"},{"Bawah","DOWN"},{"Kiri","LEFT"},{"Kanan","RIGHT"}}) direction->addItem(trText(entry.first.toUtf8().constData()),entry.second);
    direction->setCurrentIndex(direction->findData(initial.direction));
    grid->addWidget(new QLabel(trText("Arah jari")),2,0); grid->addWidget(direction,3,0);
    auto *distance=spin("ScrollDistance",.1,100,initial.distance,2,1,"Panjang scroll");
    auto intSpin=[&](const char *name,int low,int high,int value,int row,int col,const char *title,const char *suffix) {
        auto *s=new QSpinBox; s->setObjectName(name); s->setRange(low,high); s->setValue(value); s->setSuffix(suffix);
        grid->addWidget(new QLabel(trText(title)),row,col); grid->addWidget(s,row+1,col); return s;
    };
    auto *duration=intSpin("ScrollDuration",100,5000,initial.durationMs,4,0,"Durasi gesture"," ms");
    auto *count=intSpin("ScrollCount",1,50,initial.count,4,1,"Jumlah / batas scroll","");
    auto *settle=intSpin("ScrollSettle",0,10000,initial.settleMs,6,0,"Jeda setelah scroll"," ms");
    auto *until=new Studio::ComboBox; until->setObjectName("ScrollUntilRole"); until->addItem(trText("Tanpa target"),QString());
    for(const auto &role:roles) until->addItem(role,role);
    if(!initial.untilRole.isEmpty() && until->findData(initial.untilRole)<0) until->addItem(initial.untilRole,initial.untilRole);
    until->setCurrentIndex(std::max(0,until->findData(initial.untilRole)));
    grid->addWidget(new QLabel(trText("Berhenti saat role terlihat")),6,1); grid->addWidget(until,7,1);
    for(int c=0;c<2;++c) grid->setColumnStretch(c,1);
    auto *coordinates=new QLabel; coordinates->setObjectName("ScrollCoordinates"); coordinates->setWordWrap(true); bodyLayout->addWidget(coordinates);
    auto *error=new QLabel; error->setObjectName("ScrollError"); error->setWordWrap(true); layout->addWidget(error);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel); layout->addWidget(buttons);
    buttons->button(QDialogButtonBox::Save)->setText(trText("Simpan")); buttons->button(QDialogButtonBox::Cancel)->setText(trText("Batal"));
    auto values=[=]() { ScrollStep s; s.x=x->value();s.y=y->value();s.direction=direction->currentData().toString();s.distance=distance->value();s.durationMs=duration->value();s.count=count->value();s.settleMs=settle->value();s.untilRole=until->currentData().toString();return s; };
    auto refresh=[=]() {
        auto s=values(); preview->scroll=s; preview->update(); QString message;
        const bool valid=ScrollStep::parse(s.toJson(),nullptr,&message);
        error->setText(UiLanguage::translate(message)); buttons->button(QDialogButtonBox::Save)->setEnabled(valid);
        const auto end=s.endPercent();
        QString text=trText("Akhir: %1%, %2%").arg(end.x(),0,'f',1).arg(end.y(),0,'f',1);
        if(!preview->image.isNull() && valid) { QPoint a,b;s.coordinates(preview->image.size(),&a,&b);
            text+=QString(" · (%1,%2) → (%3,%4) px · %5×%6").arg(a.x()).arg(a.y()).arg(b.x()).arg(b.y()).arg(preview->image.width()).arg(preview->image.height()); }
        coordinates->setText(text);
    };
    for(auto *s:{x,y,distance}) connect(s,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[refresh](double){refresh();});
    for(auto *s:{duration,count,settle}) connect(s,qOverload<int>(&QSpinBox::valueChanged),this,[refresh](int){refresh();});
    for(auto *c:{direction,until}) connect(c,qOverload<int>(&QComboBox::currentIndexChanged),this,[refresh](int){refresh();});
    preview->picked=[=](double px,double py){x->setValue(px);y->setValue(py);};
    connect(captureButton,&QPushButton::clicked,this,[=]() { QString message; auto image=capture?capture(&message):QImage(); if(image.isNull()){error->setText(message.isEmpty()?trText("Capture emulator gagal."):message);return;} preview->image=image;refresh(); });
    connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,this,[=,this]() { auto step=values().toJson(); QString message; if(!ScrollStep::parse(step,nullptr,&message)){error->setText(UiLanguage::translate(message));return;} m_result=original; for(auto it=step.constBegin();it!=step.constEnd();++it)m_result[it.key()]=it.value();m_result.remove("value");accept(); });
    refresh(); UiLanguage::apply(this);
}

#include "ZoomCaptureDialog.h"
#include "../themes/TealGold.h"
#include "../core/AutomationConfig.h"
#include "../core/VisionEngine.h"
#include "../core/ZoomStep.h"
#include "../UiLanguage.h"
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <cmath>

namespace {
QString trZoom(const char *s) { return UiLanguage::translate(QString::fromUtf8(s)); }

class ZoomScreenshotView final : public QWidget {
public:
    explicit ZoomScreenshotView(QWidget *parent=nullptr):QWidget(parent) {
        setMinimumSize(400,195);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setCursor(Qt::CrossCursor);
        setMouseTracking(true);
        setObjectName("ZoomScreenshotView");
    }
    void setCapture(const QImage &image) { m_capture=image;update(); }
    void setGeometryValues(double x,double y) {
        m_x=x;m_y=y;update();
    }
    std::function<void(double,double)> onPointSelected;
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(),QColor("#101b25"));
        if(m_capture.isNull())return;
        const QRectF area=imageArea();
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(area,m_capture);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#8b9dab"),1));
        p.drawRect(area.adjusted(0.5,0.5,-0.5,-0.5));
        const QPointF center(area.left()+area.width()*m_x/100.0,
                             area.top()+area.height()*m_y/100.0);
        p.setPen(QPen(QColor("#39f4aa"),2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(center,10,10);
        p.drawLine(QPointF(center.x()-18,center.y()),QPointF(center.x()+18,center.y()));
        p.drawLine(QPointF(center.x(),center.y()-18),QPointF(center.x(),center.y()+18));
        const QString coords=QString("X %1%  |  Y %2%").arg(qRound(m_x)).arg(qRound(m_y));
        const QRectF pill(area.left()+10,area.top()+10,148,27);
        p.setPen(Qt::NoPen);p.setBrush(QColor(8,18,28,205));p.drawRoundedRect(pill,7,7);
        p.setPen(QColor("#e8f3fc"));p.drawText(pill,Qt::AlignCenter,coords);
    }
    void mousePressEvent(QMouseEvent *ev) override {
        if(ev->button()!=Qt::LeftButton||m_capture.isNull())return;
        const QRectF area=imageArea();
        const QPointF click=ev->position();
        if(!area.contains(click))return;
        const double x=std::clamp((click.x()-area.left())/area.width()*100.0,5.0,95.0);
        const double y=std::clamp((click.y()-area.top())/area.height()*100.0,5.0,95.0);
        if(onPointSelected)onPointSelected(std::round(x),std::round(y));
    }
private:
    QRectF imageArea() const {
        if(m_capture.isNull())return {};
        const double scale=std::min(width()/double(m_capture.width()),height()/double(m_capture.height()));
        const QSizeF fit(m_capture.width()*scale,m_capture.height()*scale);
        return QRectF((width()-fit.width())/2.0,(height()-fit.height())/2.0,fit.width(),fit.height());
    }
    QImage m_capture;
    double m_x=50,m_y=50;
};
}

ZoomCaptureDialog::ZoomCaptureDialog(const QImage &initialCapture,const QJsonObject &current,
                                     VisionEngine *vision,QWidget *parent):QDialog(parent)
{
    setObjectName("ZoomCaptureDialog");
    setWindowTitle(trZoom("Pilih posisi Zoom dari layar CoC"));
    setModal(true);
    resize(1010,710);
    auto *layout=new QVBoxLayout(this);
    TealGold::dialogHeader(this,layout,"target");
    auto *help=new QLabel(trZoom("Klik screenshot CoC untuk memilih pusat zoom. Tanda hijau menunjukkan titik input Ctrl + mouse wheel."));
    help->setObjectName("HintText");help->setWordWrap(true);layout->addWidget(help);
    auto *view=new ZoomScreenshotView(this);
    view->setCapture(initialCapture);
    layout->addWidget(view,1);
    auto *buttons=new QHBoxLayout;
    auto *refresh=new QPushButton(trZoom("Ambil ulang layar CoC"));
    refresh->setObjectName("ZoomRecapture");
    auto *center=new QPushButton(trZoom("Titik tengah (50%, 50%)"));
    center->setObjectName("ZoomCenterDefault");
    buttons->addWidget(refresh);buttons->addWidget(center);buttons->addStretch();layout->addLayout(buttons);
    auto *form=new QHBoxLayout;
    auto *x=new QDoubleSpinBox(this),*y=new QDoubleSpinBox(this);
    auto make=[&](QDoubleSpinBox *spin,const QString &name,double min,double max,double value){
        spin->setObjectName(name);spin->setDecimals(0);spin->setRange(min,max);spin->setSingleStep(1);
        spin->setSuffix(" %");spin->setValue(value);
    };
    make(x,"ZoomCaptureX",5,95,AutomationConfig::number(current,"zoom_center_x"));
    make(y,"ZoomCaptureY",5,95,AutomationConfig::number(current,"zoom_center_y"));
    form->addWidget(TealGold::label(trZoom("Titik X"),"FieldLabel"));
    form->addWidget(x,1);
    form->addSpacing(12);
    form->addWidget(TealGold::label(trZoom("Titik Y"),"FieldLabel"));
    form->addWidget(y,1);
    layout->addLayout(form);
    auto *notice=new QLabel(trZoom("Posisi custom memakai Ctrl + mouse wheel di jendela MEmu (Windows). Saat dijalankan, fokus dan kursor akan berpindah sementara. Uji dahulu satu langkah."));
    notice->setObjectName("HintText");notice->setWordWrap(true);layout->addWidget(notice);
    auto *status=new QLabel;status->setObjectName("ZoomCaptureStatus");status->setWordWrap(true);layout->addWidget(status);
    auto *actions=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,this);
    actions->button(QDialogButtonBox::Save)->setText(trZoom("Gunakan titik zoom"));
    actions->button(QDialogButtonBox::Save)->setObjectName("ZoomApplyPoint");
    actions->button(QDialogButtonBox::Cancel)->setText(trZoom("Batal"));
    layout->addWidget(actions);
    auto values=[=]{return QJsonObject{{"zoom_center_x",x->value()},{"zoom_center_y",y->value()},
        {"zoom_method","MEMU_WHEEL"}};};
    auto validate=[=]{
        view->setGeometryValues(x->value(),y->value());
        QString error;
        // Validate against the newest screenshot size, including after refresh.
        const QSize screenSize=view->property("imageSize").toSize();
        const bool ok=ZoomStep::validateCenter(values(),screenSize,&error);
        status->setText(ok?trZoom("Titik valid untuk Ctrl + Wheel. Uji zoom setelah menyimpan."):error);
        actions->button(QDialogButtonBox::Save)->setEnabled(ok);
    };
    view->setProperty("imageSize",initialCapture.size());
    view->onPointSelected=[=](double px,double py){x->setValue(px);y->setValue(py);};
    for(auto *s:{x,y})connect(s,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[=](double){validate();});
    connect(center,&QPushButton::clicked,this,[=]{x->setValue(50);y->setValue(50);validate();});
    connect(refresh,&QPushButton::clicked,this,[=]{
        if(!vision)return;
        QString error;const QImage newCapture=vision->captureScreenshot(&error);
        if(newCapture.isNull()){
            QMessageBox::warning(this,trZoom("Screenshot gagal"),error.isEmpty()?trZoom("Screenshot gagal."):error);
            return;
        }
        view->setCapture(newCapture);
        view->setProperty("imageSize",newCapture.size());
        validate();
    });
    connect(actions,&QDialogButtonBox::accepted,this,[=]{validate();if(actions->button(QDialogButtonBox::Save)->isEnabled())accept();});
    connect(actions,&QDialogButtonBox::rejected,this,&QDialog::reject);
    // The caller reads these exact named controls when the dialog closes.
    validate();
}

QJsonObject ZoomCaptureDialog::selectedConfig() const {
    const auto *x=findChild<QDoubleSpinBox *>("ZoomCaptureX");
    const auto *y=findChild<QDoubleSpinBox *>("ZoomCaptureY");
    return QJsonObject{{"zoom_center_x",x->value()},{"zoom_center_y",y->value()}};
}

#pragma once
// Presentation primitives for the future Teal Gold UI. Not activated by this commit.
#include <QAbstractButton>
#include <QColor>
#include <QFile>
#include <QFrame>
#include <QHash>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QPushButton>
#include <QSizePolicy>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

namespace TealGold {
inline QString stylesheet() {
    QFile f(QStringLiteral(":/themes/teal_gold/TealGold.qss"));
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}
inline const QHash<QString,int> &iconIndex() {
    static const QHash<QString,int> value{{QStringLiteral("dashboard"),0}, {QStringLiteral("settings"),1}, {QStringLiteral("lineup"),2}, {QStringLiteral("tools"),3}, {QStringLiteral("log"),4}, {QStringLiteral("instances"),5}, {QStringLiteral("play"),6}, {QStringLiteral("stop"),7}, {QStringLiteral("attack"),8}, {QStringLiteral("status"),9}, {QStringLiteral("license"),10}, {QStringLiteral("device"),11}, {QStringLiteral("timer"),12}, {QStringLiteral("stats"),13}, {QStringLiteral("wall"),14}, {QStringLiteral("building"),15}, {QStringLiteral("hero"),16}, {QStringLiteral("troops"),17}, {QStringLiteral("spell"),18}, {QStringLiteral("target"),19}, {QStringLiteral("event"),20}, {QStringLiteral("popup"),21}, {QStringLiteral("multiwall"),22}, {QStringLiteral("position"),23}, {QStringLiteral("profile"),24}, {QStringLiteral("load"),25}, {QStringLiteral("save"),26}, {QStringLiteral("add"),27}, {QStringLiteral("delete"),28}, {QStringLiteral("language"),29}, {QStringLiteral("recovery"),30}, {QStringLiteral("info"),31}};
    return value;
}
// Only call on GUI thread. Atlas is decoded once; each tint is cached.
// PNG does not require QtSvg or a separate image codec dependency.
inline QIcon icon(const QString &name, const QColor &color = QColor("#70E9DE")) {
    static const QPixmap atlas(QStringLiteral(":/themes/teal_gold/icons/atlas.png"));
    static QHash<QString,QIcon> cache;
    const int index = iconIndex().value(name,-1);
    if (index < 0 || atlas.isNull()) return {};
    const QString key = name + QLatin1Char(':') + color.name(QColor::HexArgb);
    const auto existing = cache.constFind(key);
    if (existing != cache.cend()) return existing.value();
    QPixmap mask = atlas.copy((index % 8)*48,(index / 8)*48,48,48);
    QPainter painter(&mask);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(mask.rect(),color);
    painter.end();
    const QIcon result(mask);
    if (cache.size() >= 256) cache.clear();
    cache.insert(key,result);
    return result;
}
inline QFrame *card(QWidget *parent = nullptr) {
    auto *w = new QFrame(parent);
    w->setObjectName(QStringLiteral("TgCard"));
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(11,11,11,11);
    l->setSpacing(6);
    return w;
}
inline QLabel *label(const QString &text, const char *role, QWidget *parent = nullptr) {
    auto *w = new QLabel(text,parent);
    w->setObjectName(QString::fromLatin1(role));
    w->setTextFormat(Qt::PlainText);
    return w;
}
inline QPushButton *button(const QString &text, const QString &variant,
                           const QString &iconName = {}, QWidget *parent = nullptr) {
    auto *b = new QPushButton(text,parent);
    b->setObjectName(QStringLiteral("TgButton"));
    b->setProperty("variant",variant);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(variant == QStringLiteral("mode") ? 30 : 38);
    b->setCheckable(variant == QStringLiteral("mode"));
    if (!iconName.isEmpty()) {
        b->setIcon(icon(iconName,variant == QStringLiteral("gold") ? QColor("#352708") :
                         variant == QStringLiteral("danger") ? QColor("#FFB1AF") : QColor("#70E9DE")));
        b->setIconSize(QSize(18,18));
    }
    return b;
}
inline QToolButton *navigation(const QString &text, const QString &iconName, QWidget *parent = nullptr) {
    auto *b = new QToolButton(parent);
    b->setObjectName(QStringLiteral("TgNav"));
    b->setText(text);
    b->setIcon(icon(iconName,QColor("#EDF5F7")));
    b->setIconSize(QSize(17,17));
    b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    b->setCheckable(true);
    b->setMinimumHeight(34);
    b->setCursor(Qt::PointingHandCursor);
    b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    return b;
}
inline void statusActive(QLabel *label, bool active) {
    if (!label) return;
    label->setProperty("active",active);
    label->style()->unpolish(label);
    label->style()->polish(label);
    label->update();
}
class Switch final : public QAbstractButton {
public:
    explicit Switch(QWidget *parent = nullptr) : QAbstractButton(parent) {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    }
    QSize sizeHint() const override { return {32,18}; }
    QSize minimumSizeHint() const override { return sizeHint(); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        const QRectF track(1,2,width()-2,height()-4);
        p.setPen(QPen(hasFocus()?QColor("#F8DB83"):isChecked()?QColor("#00CDBB"):QColor("#52676D"),1));
        p.setBrush(!isEnabled()?QColor("#263C43"):isChecked()?QColor("#009F91"):QColor("#344D55"));
        p.drawRoundedRect(track,track.height()/2,track.height()/2);
        const qreal d=track.height()-4;
        p.setPen(Qt::NoPen);p.setBrush(isEnabled()?QColor("#F0FFFC"):QColor("#71858C"));
        p.drawEllipse(QRectF(isChecked()?track.right()-d-2:track.left()+2,track.top()+2,d,d));
    }
};
} // namespace TealGold

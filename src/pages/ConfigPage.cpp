#include "ConfigPage.h"
#include "../widgets/Studio.h"
#include <QButtonGroup>
#include <QStackedWidget>
#include "../core/ProfileManager.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace
{
class NoWheelSpinBox : public QSpinBox
{
public:
    using QSpinBox::QSpinBox;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        event->ignore();
    }
};

class NoWheelComboBox : public QComboBox
{
public:
    using QComboBox::QComboBox;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        if (hasFocus())
            QComboBox::wheelEvent(event);
        else
            event->ignore();
    }
};

QFrame *makeCard()
{
    auto *card = new QFrame;
    card->setObjectName("Card");
    return card;
}

QLabel *makeFieldLabel(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName("FieldLabel");
    return label;
}

QVBoxLayout *makeCardLayout(QFrame *card)
{
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);
    return layout;
}

NoWheelSpinBox *makeSpin(int minValue, int maxValue)
{
    auto *spin = new NoWheelSpinBox;
    spin->setRange(minValue, maxValue);
    spin->setGroupSeparatorShown(false);
    spin->setFocusPolicy(Qt::StrongFocus);
    return spin;
}
}

ConfigPage::ConfigPage(ProfileManager *profileManager, QWidget *parent)
    : QWidget(parent), m_profileManager(profileManager)
{
    buildUi();
    reloadFromProfile();
}

void ConfigPage::buildUi()
{
    auto *rootLayout=new QVBoxLayout(this);rootLayout->setContentsMargins(10,8,10,8);
    auto *scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *host=new QWidget;auto *pageLayout=new QVBoxLayout(host);pageLayout->setContentsMargins(0,0,0,0);pageLayout->setSpacing(8);
    scroll->setWidget(host);rootLayout->addWidget(scroll);
    auto *connection=makeCard();auto *connectionLayout=makeCardLayout(connection);
    connectionLayout->addWidget(Studio::label(QStringLiteral("Koneksi Emulator"),"CardTitle"));
    auto *adbRow=new QHBoxLayout;adbRow->setSpacing(6);
    adbRow->addWidget(makeFieldLabel(QStringLiteral("ADB Path")));
    m_adbPathEdit=new QLineEdit;m_adbPathEdit->setMinimumWidth(0);
    auto *adbBrowse=new QPushButton(QStringLiteral("PILIH FILE"));adbBrowse->setObjectName("GhostButton");
    adbRow->addWidget(m_adbPathEdit,1);adbRow->addWidget(adbBrowse);connectionLayout->addLayout(adbRow);
    auto *device=new QHBoxLayout;device->setSpacing(6);
    m_portSpin=makeSpin(1,65535);m_portSpin->setMaximumWidth(100);
    m_resolutionCombo=new Studio::ComboBox;m_resolutionCombo->addItems({"1920x1080","1600x900","1366x768","1280x720"});
    device->addWidget(makeFieldLabel(QStringLiteral("Port Emulator")));device->addWidget(m_portSpin);
    device->addSpacing(14);device->addWidget(makeFieldLabel(QStringLiteral("Resolusi")));device->addWidget(m_resolutionCombo,1);
    connectionLayout->addLayout(device);pageLayout->addWidget(connection);

    auto *resources=new QHBoxLayout;resources->setSpacing(8);
    const auto threshold=[&](const QString &title,const QString &hint,QSpinBox *&gold,QSpinBox *&elixir){
        auto *card=makeCard();auto *layout=makeCardLayout(card);
        auto *heading=Studio::label(title,"CardTitle");heading->setToolTip(hint);layout->addWidget(heading);
        auto *grid=new QGridLayout;grid->setHorizontalSpacing(6);grid->setVerticalSpacing(5);grid->setColumnStretch(1,1);
        gold=makeSpin(0,2000000000);elixir=makeSpin(0,2000000000);
        grid->addWidget(makeFieldLabel(QStringLiteral("Minimum Gold")),0,0);grid->addWidget(gold,0,1);
        grid->addWidget(makeFieldLabel(QStringLiteral("Minimum Elixir")),1,0);grid->addWidget(elixir,1,1);
        layout->addLayout(grid);resources->addWidget(card,1);
    };
    threshold(QStringLiteral("Batas Loot Farming"),QStringLiteral("Minimum loot untuk menyerang."),m_minLootGoldSpin,m_minLootElixirSpin);
    threshold(QStringLiteral("Batas Upgrade Wall"),QStringLiteral("Minimum resource untuk upgrade wall."),m_minUpgradeGoldSpin,m_minUpgradeElixirSpin);
    pageLayout->addLayout(resources);
    auto *battle=makeCard();auto *battleLayout=makeCardLayout(battle);
    battleLayout->addWidget(Studio::label(QStringLiteral("Pengaturan Battle"),"CardTitle"));
    auto *grid=new QGridLayout;grid->setHorizontalSpacing(6);grid->setVerticalSpacing(5);
    grid->setColumnStretch(1,1);grid->setColumnStretch(3,1);
    m_extraClickSpin=makeSpin(0,999);m_surrenderTimeSpin=makeSpin(1,9999);
    grid->addWidget(makeFieldLabel(QStringLiteral("Tambahan Klik")),0,0);grid->addWidget(m_extraClickSpin,0,1);
    grid->addWidget(makeFieldLabel(QStringLiteral("Waktu Menyerah (detik)")),0,2);grid->addWidget(m_surrenderTimeSpin,0,3);
    battleLayout->addLayout(grid);pageLayout->addWidget(battle);
    pageLayout->addWidget(Studio::label(QStringLiteral("Preset mengikuti profil aktif."),"HintText"));pageLayout->addStretch();

    connect(adbBrowse, &QPushButton::clicked, this, [this]()
    {
        const QString path = QFileDialog::getOpenFileName(
            this, "Pilih adb.exe", m_adbPathEdit->text(), "Executable (*.exe);;All Files (*.*)");
        if (!path.isEmpty())
        {
            m_adbPathEdit->setText(path);
            saveToProfile();
        }
    });

    connect(m_adbPathEdit, &QLineEdit::editingFinished, this, &ConfigPage::saveToProfile);
    connect(m_portSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
    connect(
        m_resolutionCombo,
        &QComboBox::currentTextChanged,
        this,
        [this](
            const QString &resolution
        )
        {
            if (m_loading)
                return;

            saveToProfile();

            emit resolutionChanged(
                resolution
            );
        }
    );
    connect(m_minLootGoldSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
    connect(m_minLootElixirSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
    connect(m_minUpgradeGoldSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
    connect(m_minUpgradeElixirSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
    connect(m_extraClickSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
    connect(m_surrenderTimeSpin, qOverload<int>(&QSpinBox::valueChanged), this, &ConfigPage::saveToProfile);
}

void ConfigPage::reloadFromProfile()
{
    if (!m_profileManager)
        return;

    setData(m_profileManager->loadConfig());
}

ConfigData ConfigPage::currentData() const
{
    ConfigData config = m_profileManager ? m_profileManager->loadConfig() : ConfigData{};
    config.adbPath = m_adbPathEdit->text().trimmed();
    config.port = m_portSpin->value();
    config.resolution = m_resolutionCombo->currentText();
    config.minLootGold = m_minLootGoldSpin->value();
    config.minLootElixir = m_minLootElixirSpin->value();
    config.minUpgradeGold = m_minUpgradeGoldSpin->value();
    config.minUpgradeElixir = m_minUpgradeElixirSpin->value();
    config.extraClick = m_extraClickSpin->value();
    config.surrenderTime = m_surrenderTimeSpin->value();
    return config;
}

void ConfigPage::setData(const ConfigData &config)
{
    m_loading = true;

    m_adbPathEdit->setText(config.adbPath);
    m_portSpin->setValue(config.port);

    int resolutionIndex = m_resolutionCombo->findText(config.resolution);
    if (resolutionIndex < 0)
    {
        m_resolutionCombo->addItem(config.resolution);
        resolutionIndex = m_resolutionCombo->findText(config.resolution);
    }
    m_resolutionCombo->setCurrentIndex(resolutionIndex);

    m_minLootGoldSpin->setValue(config.minLootGold);
    m_minLootElixirSpin->setValue(config.minLootElixir);
    m_minUpgradeGoldSpin->setValue(config.minUpgradeGold);
    m_minUpgradeElixirSpin->setValue(config.minUpgradeElixir);
    m_extraClickSpin->setValue(config.extraClick);
    m_surrenderTimeSpin->setValue(config.surrenderTime);

    m_loading = false;
}

void ConfigPage::saveToProfile()
{
    if (m_loading || !m_profileManager)
        return;

    m_profileManager->saveConfig(currentData());
}

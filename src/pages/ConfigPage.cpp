#include "ConfigPage.h"
#include "../widgets/Studio.h"
#include "../themes/TealGold.h"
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

void addField(QGridLayout *grid, int row, int column, const QString &text, QWidget *editor)
{
    auto *caption = TealGold::label(text,"FieldLabel");
    caption->setBuddy(editor);
    grid->addWidget(caption,row,column);
    grid->addWidget(editor,row+1,column);
    grid->setColumnStretch(column,1);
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
    setObjectName("ConfigPage");
    auto *root = new QVBoxLayout(this);
    auto *header = TealGold::pageHeader(root,"Pengaturan","Atur emulator dan batas bot.");
    QLabel *profile = nullptr;
    header->addWidget(TealGold::badge("profile",{},&profile),0,Qt::AlignTop);
    if (m_profileManager) {
        const auto showProfile = [profile](const QString &name) {
            TealGold::setShortText(profile,name,155);
        };
        showProfile(m_profileManager->activeProfile());
        connect(m_profileManager,&ProfileManager::activeProfileChanged,profile,showProfile);
    }

    auto *host = new QWidget;
    auto *page = new QVBoxLayout(host);
    page->setContentsMargins(0,0,0,0);
    page->setSpacing(10);
    root->addWidget(TealGold::scroll(host),1);

    auto *connection = TealGold::card();
    auto *device = static_cast<QVBoxLayout *>(connection->layout());
    TealGold::section(device,"device","Koneksi Emulator");
    auto *path = new QHBoxLayout;
    m_adbPathEdit = new QLineEdit;
    m_adbPathEdit->setObjectName("AdbPath");
    auto *pathLabel = TealGold::label("ADB Path","FieldLabel");
    pathLabel->setBuddy(m_adbPathEdit);
    device->addWidget(pathLabel);
    auto *adbBrowse = Studio::action("PILIH FILE",Studio::Folder);
    path->addWidget(m_adbPathEdit,1);
    path->addWidget(adbBrowse);
    device->addLayout(path);
    auto *connectionFields = new QGridLayout;
    connectionFields->setHorizontalSpacing(14);
    m_portSpin = makeSpin(1,65535);
    m_resolutionCombo = new Studio::ComboBox;
    m_resolutionCombo->addItems({"1920x1080","1600x900","1366x768","1280x720"});
    addField(connectionFields,0,0,"Port Emulator",m_portSpin);
    addField(connectionFields,0,1,"Resolusi",m_resolutionCombo);
    device->addLayout(connectionFields);
    page->addWidget(connection);

    auto *resources = new QHBoxLayout;
    resources->setSpacing(9);
    const auto threshold = [resources](const QString &symbol, const QString &title,
                                       const QString &hint,QSpinBox *&gold,QSpinBox *&elixir) {
        auto *card = TealGold::card();
        auto *layout = static_cast<QVBoxLayout *>(card->layout());
        TealGold::section(layout,symbol,title);
        layout->addWidget(Studio::label(hint,"HintText",true));
        auto *grid = new QGridLayout;
        grid->setHorizontalSpacing(9);
        grid->setVerticalSpacing(6);
        grid->setColumnStretch(1,1);
        gold = makeSpin(0,2000000000);
        elixir = makeSpin(0,2000000000);
        const auto entry = [grid](int row,const QString &text,QSpinBox *input,const char *role) {
            auto *caption = TealGold::label(text,role);
            caption->setBuddy(input);
            input->setAlignment(Qt::AlignRight);
            grid->addWidget(caption,row,0);
            grid->addWidget(input,row,1);
        };
        entry(0,"Minimum Gold",gold,"TgGoldLabel");
        entry(1,"Minimum Elixir",elixir,"TgElixirLabel");
        layout->addLayout(grid);
        resources->addWidget(card,1);
    };
    threshold("target","Batas Loot Farming","Minimum loot untuk menyerang.",m_minLootGoldSpin,m_minLootElixirSpin);
    threshold("wall","Batas Upgrade Wall","Minimum resource untuk upgrade wall.",m_minUpgradeGoldSpin,m_minUpgradeElixirSpin);
    page->addLayout(resources);

    auto *battle = TealGold::card();
    auto *battleLayout = static_cast<QVBoxLayout *>(battle->layout());
    TealGold::section(battleLayout,"attack","Pengaturan Battle");
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    m_extraClickSpin = makeSpin(0,999);
    m_surrenderTimeSpin = makeSpin(1,9999);
    addField(grid,0,0,"Tambahan Klik",m_extraClickSpin);
    addField(grid,0,1,"Waktu Menyerah (detik)",m_surrenderTimeSpin);
    battleLayout->addLayout(grid);
    page->addWidget(battle);
    page->addStretch();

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

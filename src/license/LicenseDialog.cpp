#include "LicenseDialog.h"
#include "../themes/TealGold.h"

#include "LicenseManager.h"
#include "../UiLanguage.h"
#include "../widgets/Studio.h"
#include "../Theme.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QTimeZone>
#include <QVBoxLayout>

namespace
{
QString localExpiryText(const QString &utcValue)
{
    const QString text = utcValue.trimmed();
    if (text.isEmpty())
        return QStringLiteral("-");

    QDateTime parsed = QDateTime::fromString(text, Qt::ISODate);
    if (!parsed.isValid())
    {
        parsed = QDateTime::fromString(text, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        if (parsed.isValid())
            parsed.setTimeSpec(Qt::UTC);
    }

    if (!parsed.isValid())
        return text;

    const QTimeZone jakarta(7 * 60 * 60);
    return parsed.toUTC()
        .toTimeZone(jakarta)
        .toString(QStringLiteral("dd MMM yyyy HH:mm:ss 'WIB'"));
}
}

LicenseDialog::LicenseDialog(
    LicenseManager *manager,
    QWidget *parent,
    const QString &initialMessage,
    bool validateCachedOnOpen
)
    : QDialog(parent),
      m_manager(manager),
      m_initialMessage(initialMessage),
      m_validateCachedOnOpen(validateCachedOnOpen)
{
    setWindowTitle(QStringLiteral("Melati v1.0.0 - Aktivasi Lisensi"));
    setModal(true);
    setMinimumWidth(420);
    setMaximumWidth(500);
    setStyleSheet(Orbit::style(Theme::styleFor(true)+TealGold::stylesheet()));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(9);

    auto *brand = new QLabel(QStringLiteral("MELATI v1.0.0"));
    brand->setObjectName("LicenseBrand");

    auto *language = new Studio::ComboBox;
    language->setMinimumWidth(128);
    language->addItem(QStringLiteral("Indonesia"), QStringLiteral("id"));
    language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    language->setCurrentIndex(UiLanguage::isEnglish() ? 1 : 0);

    auto *brandRow = new QHBoxLayout;
    brandRow->addWidget(TealGold::glyph("license",20));
    brandRow->addWidget(brand);
    brandRow->addStretch();
    brandRow->addWidget(language);

    auto *title = new QLabel(QStringLiteral("Aktivasi lisensi"));
    title->setObjectName("PageTitle");

    auto *subtitle = new QLabel(
        QStringLiteral("Aktifkan Melati di perangkat ini.")
    );
    subtitle->setObjectName("PageSubtitle");
    subtitle->setWordWrap(true);

    auto *card = new QFrame;
    card->setObjectName("LicenseHero");
    auto *form = Studio::cardLayout(card,10);

    m_deviceId = new QLabel(m_manager ? m_manager->displayDeviceId() : QStringLiteral("-"));
    m_deviceId->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_deviceId->setWordWrap(true);
    m_deviceId->setObjectName("MetricValue");
    m_deviceId->setProperty("uiLiteral",true);
    auto *copyDevice = new QPushButton(QStringLiteral("SALIN"));
    copyDevice->setObjectName("SmallButton");
    auto *deviceRow = new QHBoxLayout;
    deviceRow->addWidget(m_deviceId, 1);
    deviceRow->addWidget(copyDevice);

    m_server = new QLabel(QStringLiteral("monitor.errdev.my.id"));
    m_server->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_licenseKey = new QLineEdit;
    m_licenseKey->setPlaceholderText(QStringLiteral("MLT-XXXX-XXXX-XXXX-XXXX-XXXX-XXXX"));
    m_licenseKey->setClearButtonEnabled(true);
    auto *pasteKey = new QPushButton(QStringLiteral("TEMPEL"));
    pasteKey->setObjectName("SmallButton");
    auto *keyRow = new QHBoxLayout;
    keyRow->addWidget(m_licenseKey, 1);
    keyRow->addWidget(pasteKey);

    form->addWidget(Studio::label(QStringLiteral("License Key"),"FieldLabel"));
    form->addLayout(keyRow);
    form->addSpacing(8);
    form->addWidget(Studio::label(QStringLiteral("ID Perangkat"),"TinyCaption"));
    form->addLayout(deviceRow);
    m_server->setObjectName("HintText");
    form->addWidget(m_server);

    m_status = new QLabel(
        m_initialMessage.isEmpty()
            ? QStringLiteral("Memeriksa lisensi...")
            : m_initialMessage
    );
    m_status->setWordWrap(true);
    m_status->setObjectName("LicenseStatus");

    auto *buttons = new QHBoxLayout;
    m_retry = new QPushButton(QStringLiteral("COBA LAGI"));
    m_retry->setObjectName("GhostButton");
    m_retry->setEnabled(m_manager && m_manager->hasCachedInstallation());
    buttons->addWidget(m_retry,1);

    auto *closeButton = new QPushButton(QStringLiteral("TUTUP"));
    closeButton->setObjectName("GhostButton");
    m_activate = new QPushButton(QStringLiteral("AKTIFKAN"));
    m_activate->setObjectName("PrimaryButton");
    buttons->addWidget(closeButton,1);
    buttons->addWidget(m_activate,1);

    layout->addLayout(brandRow);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(card);
    layout->addWidget(m_status);
    layout->addLayout(buttons);

    connect(m_activate, &QPushButton::clicked, this, &LicenseDialog::activateEnteredKey);
    connect(m_retry, &QPushButton::clicked, this, &LicenseDialog::validateExisting);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_licenseKey, &QLineEdit::returnPressed, this, &LicenseDialog::activateEnteredKey);
    connect(language, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index)
    {
        UiLanguage::setCurrent(
            index == 1
                ? UiLanguage::Language::English
                : UiLanguage::Language::Indonesian
        );
        UiLanguage::apply(this);
    });
    connect(copyDevice, &QPushButton::clicked, this, [this]()
    {
        if (m_deviceId)
            QApplication::clipboard()->setText(m_deviceId->text());
    });
    connect(pasteKey, &QPushButton::clicked, this, [this]()
    {
        if (!m_licenseKey)
            return;
        m_licenseKey->setText(QApplication::clipboard()->text().trimmed().toUpper());
        m_licenseKey->setFocus();
    });

    if (m_validateCachedOnOpen)
    {
        QTimer::singleShot(0, this, &LicenseDialog::validateExisting);
    }
    else
    {
        m_status->setText(
            m_initialMessage.isEmpty()
                ? QStringLiteral("Lisensi tidak valid. Masukkan License Key baru.")
                : m_initialMessage
        );
        QTimer::singleShot(0, m_licenseKey, [this]()
        {
            m_licenseKey->setFocus();
        });
    }
}

void LicenseDialog::setBusy(bool busy, const QString &message)
{
    m_activate->setEnabled(!busy);
    m_licenseKey->setEnabled(!busy);
    if (m_retry)
        m_retry->setEnabled(!busy && m_manager && m_manager->hasCachedInstallation());
    if (!message.isEmpty())
        m_status->setText(UiLanguage::translate(message));
    QApplication::processEvents();
}

void LicenseDialog::showCurrentStateAndAccept()
{
    if (!m_manager)
        return;

    const LicenseState state = m_manager->currentState();
    const QString expiry = state.lifetime || state.expiresAt.isEmpty()
        ? UiLanguage::translate(QStringLiteral("LIFETIME"))
        : localExpiryText(state.expiresAt);
    setBusy(false, UiLanguage::translate(QStringLiteral("Lisensi aktif. Berlaku hingga: %1")).arg(expiry));
    QTimer::singleShot(250, this, &QDialog::accept);
}

void LicenseDialog::validateExisting()
{
    if (!m_manager)
        return;

    if (!m_manager->hasCachedInstallation())
    {
        setBusy(
            false,
            m_initialMessage.isEmpty()
                ? QStringLiteral("Belum ada lisensi aktif. Masukkan License Key.")
                : m_initialMessage
        );
        m_licenseKey->setFocus();
        return;
    }

    setBusy(true, QStringLiteral("Validasi lisensi ke server..."));
    QString error;
    if (m_manager->validateCached(&error))
    {
        showCurrentStateAndAccept();
        return;
    }

    setBusy(false, error.isEmpty() ? QStringLiteral("Lisensi tidak valid.") : error);
    m_licenseKey->setFocus();
}

void LicenseDialog::activateEnteredKey()
{
    if (!m_manager)
        return;

    setBusy(true, QStringLiteral("Mengaktifkan lisensi..."));

    QString error;
    if (m_manager->activate(m_licenseKey->text(), &error))
    {
        m_licenseKey->clear();
        showCurrentStateAndAccept();
        return;
    }

    setBusy(false, error.isEmpty() ? QStringLiteral("Aktivasi gagal.") : error);
    m_licenseKey->selectAll();
    m_licenseKey->setFocus();
}

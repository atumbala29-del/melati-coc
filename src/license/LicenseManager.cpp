#include "LicenseManager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDateTime>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLockFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QSaveFile>
#include <QSettings>
#include <QSysInfo>
#include <QStringList>
#include <QTimer>
#include <QUrl>

#include <sodium.h>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

namespace
{
constexpr auto kApiBase = "https://monitor.errdev.my.id/coc/api/license";
constexpr auto kPublicKeyB64 = "I0nPJ7TgcAkqQ5+Lf//unwX5NY/hc0bLuPf1VsQHM7Y=";
constexpr auto kClientVersion = "1.0.0";
constexpr qint64 kHeartbeatMs = 6LL * 60LL * 60LL * 1000LL;
constexpr qint64 kHeartbeatRetryMs = 15LL * 60LL * 1000LL;
constexpr qint64 kNetworkGraceMs = 12LL * 60LL * 60LL * 1000LL;
constexpr int kStatusWatchMs = 5000;

QJsonObject parseJsonObject(const QByteArray &bytes)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return {};
    return doc.object();
}

QByteArray decodeBase64Url(QByteArray value)
{
    while ((value.size() % 4) != 0)
        value.append('=');
    return QByteArray::fromBase64(value, QByteArray::Base64UrlEncoding);
}

QString responseReason(const QJsonObject &json)
{
    return json.value(QStringLiteral("error")).toString().trimmed().toLower();
}

bool reasonDestroysInstallation(const QString &reason)
{
    return reason == QStringLiteral("installation_invalid")
        || reason == QStringLiteral("hwid_mismatch")
        || reason == QStringLiteral("license_revoked")
        || reason == QStringLiteral("license_expired");
}

QDateTime parseUtcDateTime(const QString &value)
{
    const QString text = value.trimmed();
    if (text.isEmpty())
        return {};

    QDateTime parsed = QDateTime::fromString(text, Qt::ISODate);
    if (parsed.isValid())
        return parsed.toUTC();

    parsed = QDateTime::fromString(text, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    if (parsed.isValid())
    {
        parsed.setTimeSpec(Qt::UTC);
        return parsed;
    }

    return {};
}
}

LicenseManager::LicenseManager(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<LicenseState>("LicenseState");

    if (sodium_init() < 0)
    {
        m_state.status = QStringLiteral("CRYPTO_ERROR");
        m_state.message = QStringLiteral("Komponen keamanan license gagal diinisialisasi.");
        return;
    }

    m_dataDir = QDir(dataRoot()).filePath(QStringLiteral("license"));
    m_cachePath = QDir(m_dataDir).filePath(QStringLiteral("license_cache.bin"));
    QDir().mkpath(m_dataDir);

    buildDeviceIdentity();
    m_network = new QNetworkAccessManager(this);
    m_sinceLastServerSuccess.start();
}

QString LicenseManager::dataRoot()
{
    QDir dir(QCoreApplication::applicationDirPath());

    for (int i = 0; i < 6; ++i)
    {
        if (QFileInfo::exists(dir.filePath(QStringLiteral("CMakeLists.txt"))))
            return dir.filePath(QStringLiteral("data"));
        if (!dir.cdUp())
            break;
    }

    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("data"));
}

QString LicenseManager::readWindowsMachineGuid()
{
#ifdef Q_OS_WIN
    QSettings registry(
        QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Cryptography"),
        QSettings::NativeFormat
    );
    return registry.value(QStringLiteral("MachineGuid")).toString().trimmed();
#else
    return QString();
#endif
}

QString LicenseManager::readWindowsSystemUuid()
{
#ifdef Q_OS_WIN
    QProcess process;
    process.start(
        QStringLiteral("powershell.exe"),
        {
            QStringLiteral("-NoProfile"),
            QStringLiteral("-NonInteractive"),
            QStringLiteral("-Command"),
            QStringLiteral("$u=(Get-CimInstance Win32_ComputerSystemProduct -ErrorAction SilentlyContinue).UUID; if($u){$u}")
        }
    );

    if (!process.waitForFinished(3500))
    {
        process.kill();
        process.waitForFinished(500);
        return QString();
    }

    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
#else
    return QString();
#endif
}

void LicenseManager::buildDeviceIdentity()
{
    QByteArray material;
    material += QSysInfo::machineUniqueId().trimmed().toLower();
    material += '|';
    material += readWindowsMachineGuid().trimmed().toLower().toUtf8();
    material += '|';
    material += readWindowsSystemUuid().trimmed().toLower().toUtf8();

    if (material.trimmed().isEmpty())
        material = QSysInfo::machineHostName().trimmed().toLower().toUtf8();

    m_hwidHash = QString::fromLatin1(
        QCryptographicHash::hash(material, QCryptographicHash::Sha256).toHex()
    ).toLower();
    m_displayDeviceId = shortDeviceId(m_hwidHash);
}

QString LicenseManager::shortDeviceId(const QString &fullHash)
{
    const QString value = fullHash.left(16).toUpper();
    QStringList parts;
    for (int i = 0; i < value.size(); i += 4)
        parts << value.mid(i, 4);
    return parts.join('-');
}

QString LicenseManager::displayDeviceId() const
{
    return m_displayDeviceId;
}

QString LicenseManager::hwidHash() const
{
    return m_hwidHash;
}

QString LicenseManager::apiBaseUrl() const
{
    return QString::fromLatin1(kApiBase);
}

LicenseState LicenseManager::currentState() const
{
    return m_state;
}

QString LicenseManager::friendlyError(const QString &reason)
{
    const QString r = reason.trimmed().toLower();
    if (r == QStringLiteral("invalid_license"))
        return QStringLiteral("License Key tidak valid.");
    if (r == QStringLiteral("license_blocked"))
        return QStringLiteral("License sedang diblokir.");
    if (r == QStringLiteral("license_revoked"))
        return QStringLiteral("License sudah dicabut.");
    if (r == QStringLiteral("license_expired"))
        return QStringLiteral("Masa berlaku license sudah habis.");
    if (r == QStringLiteral("license_inactive"))
        return QStringLiteral("License tidak aktif.");
    if (r == QStringLiteral("hwid_mismatch"))
        return QStringLiteral("License sudah terikat ke perangkat lain.");
    if (r == QStringLiteral("hwid_not_bound"))
        return QStringLiteral("License belum terikat ke perangkat.");
    if (r == QStringLiteral("installation_invalid"))
        return QStringLiteral("Aktivasi perangkat tidak berlaku lagi. Masukkan License Key kembali.");
    if (r == QStringLiteral("rate_limited"))
        return QStringLiteral("Terlalu banyak permintaan. Tunggu sebentar lalu coba lagi.");
    if (r == QStringLiteral("https_required"))
        return QStringLiteral("Server license menolak koneksi yang tidak aman.");
    if (r == QStringLiteral("invalid_request"))
        return QStringLiteral("Permintaan aktivasi tidak valid.");
    if (r == QStringLiteral("update_required"))
        return QStringLiteral("Versi Melati ini sudah tidak didukung. Instal versi terbaru untuk melanjutkan.");
    return QStringLiteral("License tidak dapat divalidasi.");
}

QJsonObject LicenseManager::postJsonSync(
    const QString &endpoint,
    const QJsonObject &payload,
    QString *errorMessage
) const
{
    if (errorMessage)
        errorMessage->clear();

    const QUrl url(apiBaseUrl() + endpoint);
    if (!url.isValid()
        || url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0
        || url.host().compare(QStringLiteral("monitor.errdev.my.id"), Qt::CaseInsensitive) != 0)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Konfigurasi server license tidak valid.");
        return {};
    }

    QNetworkAccessManager manager;
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "Melati/1.0.0 LicenseClient");
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::SameOriginRedirectPolicy
    );

    QNetworkReply *reply = manager.post(
        request,
        QJsonDocument(payload).toJson(QJsonDocument::Compact)
    );

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QObject::connect(&timeout, &QTimer::timeout, &loop, [&]()
    {
        if (reply->isRunning())
            reply->abort();
        loop.quit();
    });
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    timeout.start(m_timeoutMs);
    loop.exec();

    const QByteArray body = reply->readAll();
    const auto networkError = reply->error();
    const QString networkText = reply->errorString();
    reply->deleteLater();

    const QJsonObject json = parseJsonObject(body);
    if (!json.isEmpty())
        return json;

    if (errorMessage)
    {
        if (networkError == QNetworkReply::OperationCanceledError)
            *errorMessage = QStringLiteral("Server license timeout.");
        else if (networkError != QNetworkReply::NoError)
            *errorMessage = QStringLiteral("Server license tidak dapat dihubungi: %1").arg(networkText);
        else
            *errorMessage = QStringLiteral("Respons server license tidak valid.");
    }
    return {};
}

QByteArray LicenseManager::protectBytes(const QByteArray &plain)
{
#ifdef Q_OS_WIN
    if (plain.isEmpty())
        return {};

    DATA_BLOB input{};
    input.pbData = reinterpret_cast<BYTE *>(const_cast<char *>(plain.constData()));
    input.cbData = static_cast<DWORD>(plain.size());

    DATA_BLOB output{};
    if (!CryptProtectData(
            &input,
            L"Melati License Cache v1.0.0",
            nullptr,
            nullptr,
            nullptr,
            CRYPTPROTECT_UI_FORBIDDEN,
            &output
        ))
    {
        return {};
    }

    const QByteArray encrypted(
        reinterpret_cast<const char *>(output.pbData),
        static_cast<int>(output.cbData)
    );
    LocalFree(output.pbData);
    return encrypted;
#else
    return plain;
#endif
}

QByteArray LicenseManager::unprotectBytes(const QByteArray &cipher)
{
#ifdef Q_OS_WIN
    if (cipher.isEmpty())
        return {};

    DATA_BLOB input{};
    input.pbData = reinterpret_cast<BYTE *>(const_cast<char *>(cipher.constData()));
    input.cbData = static_cast<DWORD>(cipher.size());

    DATA_BLOB output{};
    if (!CryptUnprotectData(
            &input,
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            CRYPTPROTECT_UI_FORBIDDEN,
            &output
        ))
    {
        return {};
    }

    const QByteArray plain(
        reinterpret_cast<const char *>(output.pbData),
        static_cast<int>(output.cbData)
    );
    LocalFree(output.pbData);
    return plain;
#else
    return cipher;
#endif
}

QJsonObject LicenseManager::loadCacheObject() const
{
    QFile file(m_cachePath);
    if (!file.open(QIODevice::ReadOnly))
        return {};

    const QByteArray plain = unprotectBytes(file.readAll());
    if (plain.isEmpty())
        return {};

    return parseJsonObject(plain);
}

bool LicenseManager::saveCacheObject(const QJsonObject &object) const
{
    QDir().mkpath(QFileInfo(m_cachePath).absolutePath());

    QLockFile lock(m_cachePath + QStringLiteral(".lock"));
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(3000))
        return false;

    const QByteArray plain = QJsonDocument(object).toJson(QJsonDocument::Compact);
    const QByteArray encrypted = protectBytes(plain);
    if (encrypted.isEmpty())
        return false;

    QSaveFile file(m_cachePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    if (file.write(encrypted) != encrypted.size())
        return false;
    return file.commit();
}

void LicenseManager::removeCacheFiles()
{
    QFile::remove(m_cachePath);
    QFile::remove(m_cachePath + QStringLiteral(".lock"));
}

void LicenseManager::stopLicenseTimers()
{
    if (m_heartbeatTimer)
        m_heartbeatTimer->stop();
    if (m_countdownTimer)
        m_countdownTimer->stop();
    if (m_statusWatchTimer)
        m_statusWatchTimer->stop();
}

void LicenseManager::clearCache()
{
    stopLicenseTimers();
    removeCacheFiles();
    m_remainingAtSync = -1;
    m_expiryInvalidationSent = false;
    m_state = LicenseState{};
    emit stateChanged(m_state);
}

void LicenseManager::syncExpiryClock()
{
    m_expiryInvalidationSent = false;
    m_invalidationEmitted = false;

    if (!m_state.active || m_state.lifetime)
    {
        m_remainingAtSync = -1;
        if (m_countdownTimer)
            m_countdownTimer->stop();
        return;
    }

    m_remainingAtSync = qMax<qint64>(0, m_state.remainingSeconds);
    m_expiryElapsed.restart();

    if (!m_countdownTimer)
    {
        m_countdownTimer = new QTimer(this);
        m_countdownTimer->setInterval(1000);
        m_countdownTimer->setSingleShot(false);
        connect(m_countdownTimer, &QTimer::timeout, this, &LicenseManager::refreshExpiryCountdown);
    }

    m_countdownTimer->start();
}

void LicenseManager::refreshExpiryCountdown()
{
    if (!m_state.active || m_state.lifetime || m_remainingAtSync < 0)
        return;

    const qint64 elapsedSeconds = m_expiryElapsed.isValid()
        ? m_expiryElapsed.elapsed() / 1000
        : 0;
    const qint64 remaining = qMax<qint64>(0, m_remainingAtSync - elapsedSeconds);

    if (m_state.remainingSeconds != remaining)
    {
        m_state.remainingSeconds = remaining;
        emit stateChanged(m_state);
    }

    if (remaining > 0 || m_expiryInvalidationSent)
        return;

    m_expiryInvalidationSent = true;
    m_state.active = false;
    m_state.status = QStringLiteral("EXPIRED");
    m_state.message = QStringLiteral("Masa berlaku license sudah habis. Masukkan License Key baru.");
    emit stateChanged(m_state);

    // Recovery gate tidak memvalidasi cache otomatis. Ini mencegah dialog
    // buka/tutup berulang ketika client dan server tepat di batas detik expiry.
    emitInvalidationOnce(m_state.message);
}

bool LicenseManager::hasCachedInstallation() const
{
    const QJsonObject cache = loadCacheObject();
    return !cache.value(QStringLiteral("installation_id")).toString().isEmpty()
        && !cache.value(QStringLiteral("installation_secret")).toString().isEmpty();
}

bool LicenseManager::verifySignedResponse(
    const QJsonObject &response,
    const QString &expectedInstallationId,
    LicenseState *state,
    QString *errorMessage
) const
{
    if (errorMessage)
        errorMessage->clear();

    const QJsonObject signedObject = response.value(QStringLiteral("signed")).toObject();
    const QString algorithm = signedObject.value(QStringLiteral("algorithm")).toString();
    const QByteArray token = signedObject.value(QStringLiteral("token")).toString().toLatin1();
    const QByteArray signature = QByteArray::fromBase64(
        signedObject.value(QStringLiteral("signature")).toString().toLatin1()
    );
    const QByteArray publicKey = QByteArray::fromBase64(QByteArray(kPublicKeyB64));

    if (algorithm != QStringLiteral("Ed25519")
        || token.isEmpty()
        || signature.size() != crypto_sign_BYTES
        || publicKey.size() != crypto_sign_PUBLICKEYBYTES)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Respons license tidak memiliki signature yang valid.");
        return false;
    }

    if (crypto_sign_verify_detached(
            reinterpret_cast<const unsigned char *>(signature.constData()),
            reinterpret_cast<const unsigned char *>(token.constData()),
            static_cast<unsigned long long>(token.size()),
            reinterpret_cast<const unsigned char *>(publicKey.constData())
        ) != 0)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Signature server license tidak cocok.");
        return false;
    }

    const QByteArray payloadBytes = decodeBase64Url(token);
    const QJsonObject payload = parseJsonObject(payloadBytes);
    if (payload.isEmpty())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Payload license bertanda tangan tidak valid.");
        return false;
    }

    const QString signedInstallationId =
        payload.value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    const QString signedHwid =
        payload.value(QStringLiteral("hwid_hash")).toString().trimmed().toLower();
    const QString signedStatus =
        payload.value(QStringLiteral("status")).toString().trimmed().toLower();
    const qint64 licenseId =
        static_cast<qint64>(payload.value(QStringLiteral("license_id")).toDouble(0));

    if (signedInstallationId != expectedInstallationId.trimmed().toLower()
        || signedHwid != m_hwidHash
        || signedStatus != QStringLiteral("active")
        || licenseId <= 0)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Payload license tidak cocok dengan perangkat ini.");
        return false;
    }

    LicenseState verified;
    verified.active = true;
    verified.status = QStringLiteral("ACTIVE");
    verified.licenseId = licenseId;
    verified.serverTime = payload.value(QStringLiteral("server_time")).toString().trimmed();
    verified.lastVerifiedAt = verified.serverTime;
    verified.deviceId = m_displayDeviceId;
    verified.lifetime = payload.value(QStringLiteral("expires_at")).isNull();

    if (!verified.lifetime)
    {
        verified.expiresAt = payload.value(QStringLiteral("expires_at")).toString().trimmed();

        const QDateTime serverUtc = parseUtcDateTime(verified.serverTime);
        const QDateTime expiryUtc = parseUtcDateTime(verified.expiresAt);
        if (!serverUtc.isValid() || !expiryUtc.isValid())
        {
            if (errorMessage)
                *errorMessage = QStringLiteral("Waktu server/expiry pada license tidak valid.");
            return false;
        }

        verified.remainingSeconds = qMax<qint64>(0, serverUtc.secsTo(expiryUtc));
    }

    verified.message = verified.lifetime
        ? QStringLiteral("License aktif. Masa berlaku: LIFETIME")
        : QStringLiteral("License aktif sampai %1 UTC").arg(verified.expiresAt);

    if (state)
        *state = verified;
    return true;
}

QJsonObject LicenseManager::validationPayload(const QJsonObject &cache) const
{
    QJsonObject request;
    request[QStringLiteral("installation_id")] =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    request[QStringLiteral("installation_secret")] =
        cache.value(QStringLiteral("installation_secret")).toString().trimmed().toLower();
    request[QStringLiteral("hwid_hash")] = m_hwidHash;
    request[QStringLiteral("client_version")] = QString::fromLatin1(kClientVersion);
    return request;
}

bool LicenseManager::applyValidationResponse(
    const QJsonObject &response,
    const QJsonObject &cache,
    QString *errorMessage,
    bool updateCache
)
{
    if (!response.value(QStringLiteral("ok")).toBool(false))
    {
        const QString reason = responseReason(response);
        if (reasonDestroysInstallation(reason))
            clearCache();
        if (errorMessage)
            *errorMessage = friendlyError(reason);
        return false;
    }

    LicenseState verified;
    QString verifyError;
    const QString installationId =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    if (!verifySignedResponse(response, installationId, &verified, &verifyError))
    {
        if (errorMessage)
            *errorMessage = verifyError;
        return false;
    }

    m_state = verified;
    m_invalidationEmitted = false;
    syncExpiryClock();
    emit stateChanged(m_state);
    m_sinceLastServerSuccess.restart();

    if (updateCache)
    {
        QJsonObject refreshed = cache;
        refreshed[QStringLiteral("license_id")] = static_cast<double>(verified.licenseId);
        refreshed[QStringLiteral("expires_at")] = verified.expiresAt;
        refreshed[QStringLiteral("lifetime")] = verified.lifetime;
        refreshed[QStringLiteral("signed_token")] =
            response.value(QStringLiteral("signed")).toObject().value(QStringLiteral("token")).toString();
        refreshed[QStringLiteral("signed_signature")] =
            response.value(QStringLiteral("signed")).toObject().value(QStringLiteral("signature")).toString();
        if (!saveCacheObject(refreshed))
        {
            if (errorMessage)
                *errorMessage = QStringLiteral("License valid, tetapi cache perangkat gagal diperbarui.");
            return false;
        }
    }

    return true;
}

bool LicenseManager::validateCached(QString *errorMessage)
{
    const QJsonObject cache = loadCacheObject();
    const QString installationId =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    const QString secret =
        cache.value(QStringLiteral("installation_secret")).toString().trimmed().toLower();
    const QString cachedHwid =
        cache.value(QStringLiteral("hwid_hash")).toString().trimmed().toLower();

    if (installationId.isEmpty() || secret.isEmpty())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Belum ada aktivasi license pada perangkat ini.");
        return false;
    }

    if (!cachedHwid.isEmpty() && cachedHwid != m_hwidHash)
    {
        clearCache();
        if (errorMessage)
            *errorMessage = QStringLiteral("Cache license bukan milik perangkat ini.");
        return false;
    }

    QString requestError;
    const QJsonObject response = postJsonSync(
        QStringLiteral("/validate"),
        validationPayload(cache),
        &requestError
    );
    if (response.isEmpty())
    {
        if (errorMessage)
            *errorMessage = requestError;
        return false;
    }

    return applyValidationResponse(response, cache, errorMessage, true);
}

bool LicenseManager::activate(const QString &licenseKey, QString *errorMessage)
{
    const QString key = licenseKey.trimmed().toUpper();
    if (key.isEmpty())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("License Key masih kosong.");
        return false;
    }

    QJsonObject request;
    request[QStringLiteral("license_key")] = key;
    request[QStringLiteral("hwid_hash")] = m_hwidHash;
    request[QStringLiteral("device_id")] = m_displayDeviceId;
    request[QStringLiteral("client_version")] = QString::fromLatin1(kClientVersion);

    QString requestError;
    const QJsonObject response = postJsonSync(QStringLiteral("/activate"), request, &requestError);
    if (response.isEmpty())
    {
        if (errorMessage)
            *errorMessage = requestError;
        return false;
    }

    if (!response.value(QStringLiteral("ok")).toBool(false))
    {
        if (errorMessage)
            *errorMessage = friendlyError(responseReason(response));
        return false;
    }

    const QString installationId =
        response.value(QStringLiteral("signed")).toObject().isEmpty()
            ? QString()
            : parseJsonObject(decodeBase64Url(
                response.value(QStringLiteral("signed")).toObject().value(QStringLiteral("token")).toString().toLatin1()
              )).value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    const QString installationSecret =
        response.value(QStringLiteral("installation_secret")).toString().trimmed().toLower();

    if (installationId.size() != 32 || installationSecret.size() != 64)
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Server tidak mengembalikan data aktivasi yang lengkap.");
        return false;
    }

    LicenseState verified;
    QString verifyError;
    if (!verifySignedResponse(response, installationId, &verified, &verifyError))
    {
        if (errorMessage)
            *errorMessage = verifyError;
        return false;
    }

    QJsonObject cache;
    cache[QStringLiteral("installation_id")] = installationId;
    cache[QStringLiteral("installation_secret")] = installationSecret;
    cache[QStringLiteral("hwid_hash")] = m_hwidHash;
    cache[QStringLiteral("device_id")] = m_displayDeviceId;
    cache[QStringLiteral("license_id")] = static_cast<double>(verified.licenseId);
    cache[QStringLiteral("expires_at")] = verified.expiresAt;
    cache[QStringLiteral("lifetime")] = verified.lifetime;
    cache[QStringLiteral("signed_token")] =
        response.value(QStringLiteral("signed")).toObject().value(QStringLiteral("token")).toString();
    cache[QStringLiteral("signed_signature")] =
        response.value(QStringLiteral("signed")).toObject().value(QStringLiteral("signature")).toString();

    if (!saveCacheObject(cache))
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Aktivasi berhasil, tetapi cache DPAPI gagal disimpan.");
        return false;
    }

    // Konfirmasi installation_secret melalui /validate sebelum Dashboard boleh dibuka.
    // Jadi respons activate saja belum cukup untuk melewati gate.
    QString finalRequestError;
    const QJsonObject finalResponse = postJsonSync(
        QStringLiteral("/validate"),
        validationPayload(cache),
        &finalRequestError
    );
    if (finalResponse.isEmpty())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Aktivasi tercatat, tetapi validasi akhir gagal: %1")
                .arg(finalRequestError);
        return false;
    }

    return applyValidationResponse(finalResponse, cache, errorMessage, true);
}

void LicenseManager::startHeartbeat()
{
    if (!m_state.active)
        return;

    if (!m_heartbeatTimer)
    {
        m_heartbeatTimer = new QTimer(this);
        m_heartbeatTimer->setSingleShot(false);
        m_heartbeatTimer->setInterval(static_cast<int>(kHeartbeatMs));
        connect(m_heartbeatTimer, &QTimer::timeout, this, &LicenseManager::heartbeatAsync);
    }

    if (!m_statusWatchTimer)
    {
        m_statusWatchTimer = new QTimer(this);
        m_statusWatchTimer->setSingleShot(false);
        m_statusWatchTimer->setInterval(kStatusWatchMs);
        connect(m_statusWatchTimer, &QTimer::timeout, this, &LicenseManager::statusWatchAsync);
    }

    m_sinceLastServerSuccess.restart();
    m_heartbeatTimer->start();
    m_statusWatchTimer->start();
}

void LicenseManager::emitInvalidationOnce(const QString &reason)
{
    if (m_invalidationEmitted)
        return;

    m_invalidationEmitted = true;
    stopLicenseTimers();

    m_state.active = false;
    if (m_state.status.trimmed().isEmpty()
        || m_state.status.compare(QStringLiteral("ACTIVE"), Qt::CaseInsensitive) == 0)
    {
        m_state.status = QStringLiteral("INVALID");
    }

    m_state.message = reason.isEmpty()
        ? QStringLiteral("License tidak lagi valid. Masukkan License Key baru.")
        : reason;

    emit stateChanged(m_state);
    emit licenseInvalidated(m_state.message);
}

void LicenseManager::statusWatchAsync()
{
    if (m_statusWatchInFlight || !m_network || !m_state.active)
        return;

    const QJsonObject cache = loadCacheObject();
    const QString installationId =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    if (installationId.isEmpty())
    {
        emitInvalidationOnce(QStringLiteral("Aktivasi license tidak ditemukan."));
        return;
    }

    const QUrl url(apiBaseUrl() + QStringLiteral("/validate"));
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "Melati/1.0.0 LicenseClient");
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::SameOriginRedirectPolicy
    );

    QNetworkReply *reply = m_network->post(
        request,
        QJsonDocument(validationPayload(cache)).toJson(QJsonDocument::Compact)
    );
    m_statusWatchInFlight = true;

    auto *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    timeout->setInterval(m_timeoutMs);
    connect(timeout, &QTimer::timeout, reply, [reply]()
    {
        if (reply->isRunning())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, installationId]()
    {
        handleStatusWatchReply(reply, installationId);
    });
    timeout->start();
}

void LicenseManager::handleStatusWatchReply(
    QNetworkReply *reply,
    const QString &expectedInstallationId
)
{
    m_statusWatchInFlight = false;

    const QByteArray body = reply->readAll();
    const auto networkError = reply->error();
    reply->deleteLater();

    const QJsonObject response = parseJsonObject(body);
    const QJsonObject cache = loadCacheObject();
    const QString currentInstallationId =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();

    // Abaikan reply lama setelah invalidasi atau setelah aktivasi installation baru.
    if (m_invalidationEmitted
        || currentInstallationId.isEmpty()
        || currentInstallationId != expectedInstallationId)
    {
        return;
    }

    if (!response.isEmpty())
    {
        QString error;
        if (applyValidationResponse(response, cache, &error, true))
            return;

        const QString reason = responseReason(response);
        if (!response.value(QStringLiteral("ok")).toBool(false)
            && !reason.isEmpty()
            && reason != QStringLiteral("rate_limited"))
        {
            emitInvalidationOnce(error.isEmpty() ? friendlyError(reason) : error);
            return;
        }

        if (response.value(QStringLiteral("ok")).toBool(false))
        {
            emitInvalidationOnce(
                error.isEmpty()
                    ? QStringLiteral("Validasi keamanan license gagal.")
                    : error
            );
            return;
        }
    }

    // Gangguan network pada watch cepat tidak mematikan bot. Kebijakan grace
    // tetap ditentukan oleh heartbeat utama.
    if (networkError != QNetworkReply::NoError
        || responseReason(response) == QStringLiteral("rate_limited"))
    {
        return;
    }

    if (!response.isEmpty())
        emitInvalidationOnce(QStringLiteral("Respons validasi license tidak valid."));
}

void LicenseManager::heartbeatAsync()
{
    if (m_heartbeatInFlight || !m_network)
        return;

    const QJsonObject cache = loadCacheObject();
    const QString installationId =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();
    if (installationId.isEmpty())
    {
        emitInvalidationOnce(QStringLiteral("Aktivasi license tidak ditemukan."));
        return;
    }

    const QUrl url(apiBaseUrl() + QStringLiteral("/heartbeat"));
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "Melati/1.0.0 LicenseClient");
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::SameOriginRedirectPolicy
    );

    QNetworkReply *reply = m_network->post(
        request,
        QJsonDocument(validationPayload(cache)).toJson(QJsonDocument::Compact)
    );
    m_heartbeatInFlight = true;

    auto *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    timeout->setInterval(m_timeoutMs);
    connect(timeout, &QTimer::timeout, reply, [reply]()
    {
        if (reply->isRunning())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, installationId]()
    {
        handleHeartbeatReply(reply, installationId);
    });
    timeout->start();
}

void LicenseManager::handleHeartbeatReply(
    QNetworkReply *reply,
    const QString &expectedInstallationId
)
{
    m_heartbeatInFlight = false;
    const QByteArray body = reply->readAll();
    const auto networkError = reply->error();
    reply->deleteLater();

    const QJsonObject response = parseJsonObject(body);
    const QJsonObject cache = loadCacheObject();
    const QString currentInstallationId =
        cache.value(QStringLiteral("installation_id")).toString().trimmed().toLower();

    if (m_invalidationEmitted
        || currentInstallationId.isEmpty()
        || currentInstallationId != expectedInstallationId)
    {
        return;
    }

    if (!response.isEmpty())
    {
        QString error;
        if (applyValidationResponse(response, cache, &error, true))
            return;

        const QString reason = responseReason(response);
        if (!response.value(QStringLiteral("ok")).toBool(false)
            && !reason.isEmpty()
            && reason != QStringLiteral("rate_limited"))
        {
            emitInvalidationOnce(error.isEmpty() ? friendlyError(reason) : error);
            return;
        }

        // Signature failure or malformed signed response is treated as a hard failure.
        if (response.value(QStringLiteral("ok")).toBool(false))
        {
            emitInvalidationOnce(error.isEmpty()
                ? QStringLiteral("Validasi keamanan license gagal.")
                : error);
            return;
        }
    }

    if (networkError != QNetworkReply::NoError
        || responseReason(response) == QStringLiteral("rate_limited"))
    {
        if (m_sinceLastServerSuccess.isValid()
            && m_sinceLastServerSuccess.elapsed() >= kNetworkGraceMs)
        {
            emitInvalidationOnce(
                QStringLiteral("License tidak berhasil divalidasi ke server selama lebih dari 12 jam.")
            );
            return;
        }

        QTimer::singleShot(
            static_cast<int>(kHeartbeatRetryMs),
            this,
            &LicenseManager::heartbeatAsync
        );
        return;
    }

    emitInvalidationOnce(QStringLiteral("Respons heartbeat license tidak valid."));
}

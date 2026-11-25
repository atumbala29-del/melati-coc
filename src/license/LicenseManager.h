#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QMetaType>
#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

struct LicenseState
{
    bool active = false;
    bool lifetime = false;
    QString status = QStringLiteral("UNLICENSED");
    QString message;
    QString expiresAt;
    QString serverTime;
    QString lastVerifiedAt;
    QString deviceId;
    qint64 remainingSeconds = -1;
    qint64 licenseId = 0;
};

class LicenseManager : public QObject
{
    Q_OBJECT

public:
    explicit LicenseManager(QObject *parent = nullptr);

    QString displayDeviceId() const;
    QString hwidHash() const;
    QString apiBaseUrl() const;
    LicenseState currentState() const;

    bool hasCachedInstallation() const;
    bool validateCached(QString *errorMessage = nullptr);
    bool activate(const QString &licenseKey, QString *errorMessage = nullptr);
    void clearCache();
    void startHeartbeat();

signals:
    void stateChanged(const LicenseState &state);
    void licenseInvalidated(const QString &reason);

private:
    QString m_dataDir;
    QString m_cachePath;
    QString m_hwidHash;
    QString m_displayDeviceId;
    LicenseState m_state;
    int m_timeoutMs = 10000;

    QNetworkAccessManager *m_network = nullptr;
    QTimer *m_heartbeatTimer = nullptr;
    QTimer *m_countdownTimer = nullptr;
    QTimer *m_statusWatchTimer = nullptr;
    bool m_heartbeatInFlight = false;
    bool m_statusWatchInFlight = false;
    bool m_invalidationEmitted = false;
    bool m_expiryInvalidationSent = false;
    QElapsedTimer m_sinceLastServerSuccess;
    QElapsedTimer m_expiryElapsed;
    qint64 m_remainingAtSync = -1;

    static QString dataRoot();
    static QString readWindowsMachineGuid();
    static QString readWindowsSystemUuid();
    static QString shortDeviceId(const QString &fullHash);
    static QString friendlyError(const QString &reason);

    void buildDeviceIdentity();

    QJsonObject postJsonSync(
        const QString &endpoint,
        const QJsonObject &payload,
        QString *errorMessage
    ) const;

    QJsonObject loadCacheObject() const;
    bool saveCacheObject(const QJsonObject &object) const;
    static QByteArray protectBytes(const QByteArray &plain);
    static QByteArray unprotectBytes(const QByteArray &cipher);

    bool verifySignedResponse(
        const QJsonObject &response,
        const QString &expectedInstallationId,
        LicenseState *state,
        QString *errorMessage
    ) const;

    QJsonObject validationPayload(const QJsonObject &cache) const;
    bool applyValidationResponse(
        const QJsonObject &response,
        const QJsonObject &cache,
        QString *errorMessage,
        bool updateCache
    );

    void syncExpiryClock();
    void refreshExpiryCountdown();
    void stopLicenseTimers();
    void removeCacheFiles();

    void heartbeatAsync();
    void handleHeartbeatReply(QNetworkReply *reply, const QString &expectedInstallationId);
    void statusWatchAsync();
    void handleStatusWatchReply(QNetworkReply *reply, const QString &expectedInstallationId);
    void emitInvalidationOnce(const QString &reason);
};

Q_DECLARE_METATYPE(LicenseState)

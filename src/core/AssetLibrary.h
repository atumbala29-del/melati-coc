#pragma once

#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>

struct VisualAsset
{
    QString id;
    QString name;
    QString category;
    QString role;

    QString imageValue;
    QString imagePath;

    double confidence = 0.80;
    QString captureResolution;
    QString searchScope = "full";
    bool enabled = true;

    QRect searchRegion;
    bool hasSearchRegion = false;

    QStringList templateValues;
    QStringList templatePaths;
    QJsonObject variantPriorities;

    bool usesVariantPriority() const { return role.startsWith("battle_popup_", Qt::CaseInsensitive); }
    int priorityForImage(const QString &value) const {
        return qBound(1, variantPriorities.value(value).toInt(1), 99);
    }
    int priorityForPath(const QString &path) const {
        if (path == imagePath) return priorityForImage(imageValue);
        const int index = templatePaths.indexOf(path);
        return index >= 0 ? priorityForImage(templateValues.value(index)) : 1;
    }

    bool primaryExists = false;
    int existingTemplateCount = 0;
};

class AssetLibrary : public QObject
{
    Q_OBJECT

public:
    explicit AssetLibrary(QObject *parent = nullptr);

    bool reload();

    QString projectRoot() const;
    QString legacyRoot() const;
    QString globalRoot() const;

    QString globalPath(
        const QString &fileName
    ) const;

    QString libraryPath() const;
    QString lastError() const;

    const QList<VisualAsset> &assets() const;
    QList<VisualAsset> lineupAssets() const;

    const VisualAsset *findById(
        const QString &assetId
    ) const;

    QList<VisualAsset> assetsForRole(
        const QString &role
    ) const;

    bool createAsset(
        const QString &name,
        const QString &category,
        const QString &role,
        double confidence,
        const QImage &crop,
        const QString &captureResolution,
        QString *createdAssetId = nullptr,
        QString *error = nullptr
    );

    bool addVariant(
        const QString &assetId,
        const QImage &crop,
        const QString &captureResolution,
        QString *error = nullptr
    );

    // Removes one referenced image, retaining the asset ID and at least one
    // image. Deleting the primary promotes a remaining variant.
    bool deleteImage(
        const QString &assetId,
        const QString &imageValue,
        QString *error = nullptr,
        QString *warning = nullptr
    );

    bool updateAsset(const QString &assetId, const QString &name,
        const QString &category, const QString &role, double confidence,
        QString *error = nullptr);
    bool setPrimaryImage(const QString &assetId, const QString &imageValue,
        QString *error = nullptr);

    bool setVariantPriority(const QString &assetId, const QString &imageValue,
                            int priority, QString *error = nullptr);

    bool recaptureAsset(
        const QString &assetId,
        const QImage &crop,
        const QString &captureResolution,
        QString *error = nullptr
    );

    bool captureEventRole(
        const QString &role,
        const QString &label,
        double confidence,
        const QImage &crop,
        const QString &captureResolution,
        bool replace,
        QString *error = nullptr
    );

    bool updateRoleConfidence(
        const QString &role,
        double confidence
    );

    bool deleteAsset(
        const QString &assetId,
        bool deleteFiles = true
    );

    bool deleteRoleAssets(
        const QString &role,
        bool deleteFiles = true
    );

    int totalCount() const;
    int validPrimaryCount() const;
    int missingPrimaryCount() const;
    int totalExistingTemplateCount() const;

signals:
    void reloaded();

private:
    QString m_projectRoot;
    QString m_legacyRoot;
    QString m_globalRoot;
    QString m_libraryPath;
    QString m_lastError;

    QList<VisualAsset> m_assets;

    void ensureGlobalImport();

    QString resolveDataPath(
        const QString &value
    ) const;

    bool writeLibraryRoot(
        const QJsonObject &root
    ) const;

    bool removeAssetFiles(
        const QJsonObject &asset
    ) const;

    QString makeUniqueAssetId(
        const QString &baseId,
        const QJsonArray &assets
    ) const;

    static QString normalizedCategory(
        const QString &value
    );

    static QString slugify(
        const QString &value
    );
};

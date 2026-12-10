#include "AssetLibrary.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <cmath>

namespace
{
QString findProjectRoot()
{
    QDir dir(
        QCoreApplication::applicationDirPath()
    );

    for (int i = 0; i < 6; ++i)
    {
        if (
            QFile::exists(
                dir.filePath("CMakeLists.txt")
            )
        )
        {
            return dir.absolutePath();
        }

        if (!dir.cdUp())
            break;
    }

    return QCoreApplication::applicationDirPath();
}

QString jsonString(
    const QJsonObject &object,
    const char *key,
    const QString &fallback = QString()
)
{
    return object
        .value(QString::fromLatin1(key))
        .toString(fallback)
        .trimmed();
}

void copyFileIfMissing(
    const QString &source,
    const QString &destination
)
{
    if (
        source.isEmpty()
        ||
        destination.isEmpty()
        ||
        !QFileInfo::exists(source)
        ||
        QFileInfo::exists(destination)
    )
    {
        return;
    }

    QDir().mkpath(
        QFileInfo(destination)
            .absolutePath()
    );

    QFile::copy(
        source,
        destination
    );
}

void copyDirectoryMissing(
    const QString &sourceRoot,
    const QString &destinationRoot
)
{
    if (!QFileInfo(sourceRoot).isDir())
        return;

    QDir().mkpath(destinationRoot);

    QDirIterator iterator(
        sourceRoot,
        QDir::Files
            |
        QDir::Dirs
            |
        QDir::NoDotAndDotDot,
        QDirIterator::Subdirectories
    );

    const QString normalizedSource =
        QDir::cleanPath(sourceRoot);

    while (iterator.hasNext())
    {
        iterator.next();

        const QFileInfo info =
            iterator.fileInfo();

        QString relative =
            QDir(normalizedSource)
                .relativeFilePath(
                    info.absoluteFilePath()
                );

        const QString destination =
            QDir(destinationRoot)
                .filePath(relative);

        if (info.isDir())
        {
            QDir().mkpath(
                destination
            );
        }
        else
        {
            copyFileIfMissing(
                info.absoluteFilePath(),
                destination
            );
        }
    }
}

QJsonObject readObjectFile(
    const QString &path
)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return QJsonObject();

    QJsonParseError error;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            file.readAll(),
            &error
        );

    if (
        error.error
            !=
        QJsonParseError::NoError
        ||
        !document.isObject()
    )
    {
        return QJsonObject();
    }

    return document.object();
}
}

AssetLibrary::AssetLibrary(QObject *parent)
    : QObject(parent)
{
    m_projectRoot =
        findProjectRoot();

    m_legacyRoot =
        QDir(m_projectRoot)
            .filePath(
                "legacy_python"
            );

    m_globalRoot =
        QDir(m_projectRoot)
            .filePath(
                "data/global"
            );

    ensureGlobalImport();

    m_libraryPath =
        QDir(m_globalRoot)
            .filePath(
                "asset_library.json"
            );

    reload();
}

void AssetLibrary::ensureGlobalImport()
{
    QDir().mkpath(
        m_globalRoot
    );

    // Import sekali dari data Python lama. File C++ yang sudah ada tidak pernah
    // dioverwrite oleh import agar perubahan baru tetap aman.
    const QStringList globalFiles = {
        "asset_library.json",
        "attack_flow.json",
        "find_enemy_flow.json",
        "rank_enemy_flow.json",
        "resolution_geometry.json",
        "event_settings.json",
        "recovery_buttons.json",
        "deploy_centers.json",
        "wall_upgrade_settings.json",
        "config_home.json",
        "config_slots.json"
    };

    for (
        const QString &fileName :
            globalFiles
    )
    {
        copyFileIfMissing(
            QDir(m_legacyRoot)
                .filePath(fileName),
            QDir(m_globalRoot)
                .filePath(fileName)
        );
    }

    copyDirectoryMissing(
        QDir(m_legacyRoot)
            .filePath("assets"),
        QDir(m_globalRoot)
            .filePath("assets")
    );

    const QString assetLibrary =
        QDir(m_globalRoot)
            .filePath(
                "asset_library.json"
            );

    if (!QFileInfo::exists(assetLibrary))
    {
        QJsonObject root;
        root["assets"] = QJsonArray();

        QSaveFile file(assetLibrary);

        if (file.open(QIODevice::WriteOnly))
        {
            file.write(
                QJsonDocument(root)
                    .toJson(
                        QJsonDocument::Indented
                    )
            );

            file.commit();
        }
    }
}

bool AssetLibrary::reload()
{
    m_assets.clear();
    m_lastError.clear();

    QFile file(m_libraryPath);

    if (!file.exists())
    {
        m_lastError =
            QString(
                "asset_library.json tidak ditemukan: %1"
            )
            .arg(
                m_libraryPath
            );

        emit reloaded();
        return false;
    }

    if (!file.open(QIODevice::ReadOnly))
    {
        m_lastError =
            QString(
                "Gagal membuka asset_library.json: %1"
            )
            .arg(
                m_libraryPath
            );

        emit reloaded();
        return false;
    }

    const QByteArray raw =
        file.readAll();

    file.close();

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            raw,
            &parseError
        );

    if (
        parseError.error
            !=
        QJsonParseError::NoError
        ||
        !document.isObject()
    )
    {
        m_lastError =
            QString(
                "JSON asset library invalid: %1"
            )
            .arg(
                parseError.errorString()
            );

        emit reloaded();
        return false;
    }

    const QJsonValue assetsValue =
        document.object()
            .value("assets");

    if (!assetsValue.isArray())
    {
        m_lastError =
            "Field 'assets' bukan array.";

        emit reloaded();
        return false;
    }

    for (
        const QJsonValue &value :
            assetsValue.toArray()
    )
    {
        if (!value.isObject())
            continue;

        const QJsonObject object =
            value.toObject();

        VisualAsset asset;

        asset.id =
            jsonString(
                object,
                "id"
            );

        if (asset.id.isEmpty())
            continue;

        asset.name =
            jsonString(
                object,
                "name",
                asset.id
            );

        asset.category =
            normalizedCategory(
                jsonString(
                    object,
                    "category",
                    "ui"
                )
            );

        asset.role =
            jsonString(
                object,
                "role"
            )
            .toLower();

        asset.imageValue =
            jsonString(
                object,
                "image"
            );

        asset.imagePath =
            resolveDataPath(
                asset.imageValue
            );

        asset.primaryExists =
            !asset.imagePath.isEmpty()
            &&
            QFileInfo::exists(
                asset.imagePath
            );

        const QJsonValue confidenceValue =
            object.value(
                "confidence"
            );

        if (confidenceValue.isDouble())
        {
            asset.confidence =
                confidenceValue
                    .toDouble(
                        0.80
                    );
        }
        else
        {
            bool ok = false;

            const double parsed =
                confidenceValue
                    .toString()
                    .toDouble(&ok);

            if (ok)
                asset.confidence = parsed;
        }

        asset.confidence =
            qBound(
                0.10,
                asset.confidence,
                0.99
            );

        const QJsonValue captureValue =
            object.value(
                "capture_resolution"
            );

        if (captureValue.isString())
        {
            asset.captureResolution =
                captureValue
                    .toString()
                    .trimmed();
        }
        else if (captureValue.isArray())
        {
            const QJsonArray captureArray =
                captureValue.toArray();

            if (captureArray.size() >= 2)
            {
                asset.captureResolution =
                    QString("%1x%2")
                        .arg(
                            captureArray
                                .at(0)
                                .toInt()
                        )
                        .arg(
                            captureArray
                                .at(1)
                                .toInt()
                        );
            }
        }

        asset.searchScope =
            jsonString(
                object,
                "search_scope",
                (
                    asset.category
                        ==
                    "troops"
                    ||
                    asset.category
                        ==
                    "heroes"
                    ||
                    asset.category
                        ==
                    "spells"
                )
                    ? "battle_bar"
                    : "full"
            );

        const QJsonArray searchRegion =
            object
                .value("search_region")
                .toArray();

        if (searchRegion.size() == 4)
        {
            const int rx =
                searchRegion.at(0)
                    .toInt();

            const int ry =
                searchRegion.at(1)
                    .toInt();

            const int rw =
                searchRegion.at(2)
                    .toInt();

            const int rh =
                searchRegion.at(3)
                    .toInt();

            if (rw > 0 && rh > 0)
            {
                asset.searchRegion =
                    QRect(
                        rx,
                        ry,
                        rw,
                        rh
                    );

                asset.hasSearchRegion =
                    true;
            }
        }

        if (
            object.contains(
                "enabled"
            )
        )
        {
            asset.enabled =
                object
                    .value(
                        "enabled"
                    )
                    .toBool(true);
        }

        const QJsonValue templatesValue =
            object.value(
                "templates"
            );

        if (templatesValue.isArray())
        {
            for (
                const QJsonValue &templateValue :
                    templatesValue.toArray()
            )
            {
                if (!templateValue.isString())
                    continue;

                const QString relative =
                    templateValue
                        .toString()
                        .trimmed();

                if (relative.isEmpty())
                    continue;

                const QString absolute =
                    resolveDataPath(
                        relative
                    );

                asset.templateValues
                    .append(relative);

                asset.templatePaths
                    .append(absolute);

                if (
                    !absolute.isEmpty()
                    &&
                    QFileInfo::exists(
                        absolute
                    )
                )
                {
                    ++asset.existingTemplateCount;
                }
            }
        }

        if (asset.usesVariantPriority())
            asset.variantPriorities = object.value("variant_priorities").toObject();
        m_assets.append(asset);
    }

    emit reloaded();
    return true;
}

QString AssetLibrary::projectRoot() const
{
    return m_projectRoot;
}

QString AssetLibrary::legacyRoot() const
{
    return m_legacyRoot;
}

QString AssetLibrary::globalRoot() const
{
    return m_globalRoot;
}

QString AssetLibrary::globalPath(
    const QString &fileName
) const
{
    return QDir(m_globalRoot)
        .filePath(fileName);
}

QString AssetLibrary::libraryPath() const
{
    return m_libraryPath;
}

QString AssetLibrary::lastError() const
{
    return m_lastError;
}

const QList<VisualAsset> &
AssetLibrary::assets() const
{
    return m_assets;
}

QList<VisualAsset>
AssetLibrary::lineupAssets() const
{
    QList<VisualAsset> result;

    for (
        const VisualAsset &asset :
            m_assets
    )
    {
        if (!asset.enabled)
            continue;

        if (
            asset.category
                ==
            "troops"
            ||
            asset.category
                ==
            "heroes"
            ||
            asset.category
                ==
            "spells"
        )
        {
            result.append(
                asset
            );
        }
    }

    return result;
}

const VisualAsset *
AssetLibrary::findById(
    const QString &assetId
) const
{
    const QString clean =
        assetId.trimmed();

    for (
        const VisualAsset &asset :
            m_assets
    )
    {
        if (asset.id == clean)
            return &asset;
    }

    return nullptr;
}

QList<VisualAsset>
AssetLibrary::assetsForRole(
    const QString &role
) const
{
    QList<VisualAsset> result;

    const QString clean =
        role
            .trimmed()
            .toLower();

    for (
        const VisualAsset &asset :
            m_assets
    )
    {
        if (
            asset.role
                ==
            clean
        )
        {
            result.append(
                asset
            );
        }
    }

    return result;
}

bool AssetLibrary::writeLibraryRoot(
    const QJsonObject &root
) const
{
    QSaveFile file(
        m_libraryPath
    );

    if (!file.open(QIODevice::WriteOnly))
        return false;

    file.write(
        QJsonDocument(root)
            .toJson(
                QJsonDocument::Indented
            )
    );

    return file.commit();
}


QString AssetLibrary::slugify(
    const QString &value
)
{
    QString slug =
        value
            .toLower()
            .trimmed();

    slug.replace(
        QRegularExpression(
            "[^a-z0-9]+"
        ),
        "_"
    );

    while (
        slug.startsWith('_')
    )
    {
        slug.remove(
            0,
            1
        );
    }

    while (
        slug.endsWith('_')
    )
    {
        slug.chop(1);
    }

    if (slug.isEmpty())
        slug = "asset";

    return slug;
}

QString AssetLibrary::makeUniqueAssetId(
    const QString &baseId,
    const QJsonArray &assets
) const
{
    QSet<QString> ids;

    for (
        const QJsonValue &value :
            assets
    )
    {
        if (!value.isObject())
            continue;

        const QString id =
            value
                .toObject()
                .value("id")
                .toString()
                .trimmed();

        if (!id.isEmpty())
            ids.insert(id);
    }

    if (!ids.contains(baseId))
        return baseId;

    QString candidate =
        QString(
            "%1_%2"
        )
        .arg(
            baseId
        )
        .arg(
            QDateTime
                ::currentSecsSinceEpoch()
        );

    int suffix = 2;

    while (
        ids.contains(candidate)
    )
    {
        candidate =
            QString(
                "%1_%2_%3"
            )
            .arg(
                baseId
            )
            .arg(
                QDateTime
                    ::currentSecsSinceEpoch()
            )
            .arg(suffix++);    
    }

    return candidate;
}

bool AssetLibrary::createAsset(
    const QString &name,
    const QString &category,
    const QString &role,
    double confidence,
    const QImage &crop,
    const QString &captureResolution,
    QString *createdAssetId,
    QString *error
)
{
    const QString cleanName =
        name.trimmed();

    const QString cleanCategory =
        normalizedCategory(
            category
        );

    const QString cleanRole =
        role
            .trimmed()
            .toLower();

    if (cleanName.isEmpty())
    {
        if (error)
            *error = "Nama asset wajib diisi.";

        return false;
    }

    if (crop.isNull())
    {
        if (error)
            *error = "Crop asset kosong.";

        return false;
    }

    confidence =
        qBound(
            0.10,
            confidence,
            0.99
        );

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    QJsonArray assets =
        root.value("assets")
            .toArray();

    const QString baseId =
        QString(
            "%1_%2"
        )
        .arg(
            cleanCategory,
            slugify(cleanName)
        );

    const QString assetId =
        makeUniqueAssetId(
            baseId,
            assets
        );

    const QString relativePath =
        QString(
            "assets/%1/%2.png"
        )
        .arg(
            cleanCategory,
            assetId
        );

    const QString absolutePath =
        resolveDataPath(
            relativePath
        );

    QDir().mkpath(
        QFileInfo(absolutePath)
            .absolutePath()
    );

    if (
        !crop.save(
            absolutePath,
            "PNG"
        )
    )
    {
        if (error)
        {
            *error =
                QString(
                    "Gagal menyimpan PNG:\n%1"
                )
                .arg(
                    absolutePath
                );
        }

        return false;
    }

    QJsonObject object;

    object["id"] =
        assetId;

    object["name"] =
        cleanName;

    object["category"] =
        cleanCategory;

    object["role"] =
        cleanRole;

    object["image"] =
        relativePath;

    object["confidence"] =
        confidence;

    object["capture_resolution"] =
        captureResolution;

    object["search_scope"] =
        (
            cleanCategory == "troops"
            ||
            cleanCategory == "heroes"
            ||
            cleanCategory == "spells"
        )
            ? "battle_bar"
            : "full";

    object["enabled"] =
        true;

    assets.append(object);

    root["assets"] =
        assets;

    if (!writeLibraryRoot(root))
    {
        QFile::remove(
            absolutePath
        );

        if (error)
            *error = "Gagal menyimpan asset_library.json.";

        return false;
    }

    if (createdAssetId)
        *createdAssetId = assetId;

    reload();
    return true;
}

bool AssetLibrary::addVariant(
    const QString &assetId,
    const QImage &crop,
    const QString &captureResolution,
    QString *error
)
{
    if (crop.isNull())
    {
        if (error)
            *error = "Crop variant kosong.";

        return false;
    }

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    QJsonArray assets =
        root.value("assets")
            .toArray();

    for (
        int i = 0;
        i < assets.size();
        ++i
    )
    {
        if (!assets.at(i).isObject())
            continue;

        QJsonObject object =
            assets.at(i).toObject();

        if (
            object
                .value("id")
                .toString()
                .trimmed()
            !=
            assetId.trimmed()
        )
        {
            continue;
        }

        const QString category =
            normalizedCategory(
                object
                    .value("category")
                    .toString("ui")
            );

        QJsonArray templates =
            object
                .value("templates")
                .toArray();

        QString safeId =
            assetId.trimmed();

        safeId.replace(
            QRegularExpression(
                "[^a-zA-Z0-9_\\-]+"
            ),
            "_"
        );

        // Counts can shrink after image deletion. A new variant must never
        // overwrite a surviving variant (including a promoted primary).
        const QString relativePath =
            QString(
                "assets/%1/%2_variant_%3.png"
            )
            .arg(
                category,
                safeId
            )
            .arg(
                QUuid::createUuid().toString(QUuid::Id128)
            );

        const QString absolutePath =
            resolveDataPath(
                relativePath
            );

        QDir().mkpath(
            QFileInfo(absolutePath)
                .absolutePath()
        );

        if (
            !crop.save(
                absolutePath,
                "PNG"
            )
        )
        {
            if (error)
            {
                *error =
                    QString(
                        "Gagal menyimpan variant:\n%1"
                    )
                    .arg(
                        absolutePath
                    );
            }

            return false;
        }

        templates.append(
            relativePath
        );

        object["templates"] =
            templates;

        object["capture_resolution"] =
            captureResolution;

        assets.replace(
            i,
            object
        );

        root["assets"] =
            assets;

        if (!writeLibraryRoot(root))
        {
            QFile::remove(
                absolutePath
            );

            if (error)
                *error = "Gagal menyimpan metadata variant.";

            return false;
        }

        reload();
        return true;
    }

    if (error)
    {
        *error =
            QString(
                "Asset tidak ditemukan: %1"
            )
            .arg(assetId);
    }

    return false;
}

bool AssetLibrary::deleteImage(
    const QString &assetId,
    const QString &imageValue,
    QString *error,
    QString *warning
)
{
    if (error) error->clear();
    if (warning) warning->clear();
    const auto fail = [error](const QString &message) {
        if (error) *error = message;
        return false;
    };
    const QString cleanId = assetId.trimmed();
    const QString target = imageValue.trimmed();
    if (cleanId.isEmpty() || target.isEmpty())
        return fail(QStringLiteral("Aset atau gambar tidak valid."));

    // Read the current file, not a cached row index: an open inspector may be
    // stale after another edit. An unreadable/malformed library is never saved.
    QFile file(m_libraryPath);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Gagal membuka daftar aset."));
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || !document.object().value("assets").isArray())
        return fail(QStringLiteral("Daftar aset tidak valid. Gambar tidak dihapus."));
    QJsonObject root = document.object();
    QJsonArray assets = root.value("assets").toArray();

    const auto pathKey = [this](const QString &value) {
        const QFileInfo info(resolveDataPath(value));
        QString path = info.canonicalFilePath();
        if (path.isEmpty()) path = info.absoluteFilePath();
        path = QDir::cleanPath(path);
#ifdef Q_OS_WIN
        path = path.toCaseFolded();
#endif
        return path;
    };
    const QString targetKey = pathKey(target);
    int assetIndex = -1;
    for (int i = 0; i < assets.size(); ++i) {
        if (assets.at(i).toObject().value("id").toString().trimmed() == cleanId) {
            assetIndex = i;
            break;
        }
    }
    if (assetIndex < 0)
        return fail(QStringLiteral("Aset sudah tidak tersedia."));

    QJsonObject asset = assets.at(assetIndex).toObject();
    const QString primary = asset.value("image").toString().trimmed();
    const bool removePrimary = !primary.isEmpty() && pathKey(primary) == targetKey;
    bool found = removePrimary;
    QJsonArray kept;
    QStringList remaining;
    if (!primary.isEmpty() && !removePrimary) remaining << primary;
    for (const auto &value : asset.value("templates").toArray()) {
        const QString image = value.toString().trimmed();
        if (value.isString() && !image.isEmpty() && pathKey(image) == targetKey) {
            found = true;
            continue;
        }
        kept.append(value);
        if (!image.isEmpty()) remaining << image;
    }
    if (!found)
        return fail(QStringLiteral("Gambar sudah tidak tersedia. Muat ulang daftar aset."));
    if (remaining.isEmpty())
        return fail(QStringLiteral("Gambar terakhir tidak dapat dihapus di sini. Gunakan Delete aset."));

    if (removePrimary || primary.isEmpty()) {
        QString promoted = remaining.first();
        // Prefer an existing image if legacy metadata contains missing files.
        for (const auto &value : remaining) {
            if (QFileInfo(resolveDataPath(value)).isFile()) {
                promoted = value;
                break;
            }
        }
        asset["image"] = promoted;
        const QString promotedKey = pathKey(promoted);
        QJsonArray variants;
        for (const auto &value : kept) {
            const QString image = value.toString().trimmed();
            if (value.isString() && !image.isEmpty() && pathKey(image) == promotedKey)
                continue;
            variants.append(value);
        }
        kept = variants;
    }
    asset["templates"] = kept;
    auto priorities = asset.value("variant_priorities").toObject();
    for (const auto &key : priorities.keys()) {
        if (pathKey(key) == targetKey) priorities.remove(key);
    }
    if (asset.contains("variant_priorities")) asset["variant_priorities"] = priorities;
    assets.replace(assetIndex, asset);
    root["assets"] = assets;

    // Commit metadata first. A failed save must not remove any image file.
    if (!writeLibraryRoot(root))
        return fail(QStringLiteral("Gagal menyimpan daftar aset. Gambar tidak dihapus."));

    bool referenced = false;
    for (const auto &entry : assets) {
        const QJsonObject other = entry.toObject();
        QStringList images;
        images << other.value("image").toString().trimmed();
        for (const auto &value : other.value("templates").toArray())
            images << value.toString().trimmed();
        for (const auto &image : images) {
            if (!image.isEmpty() && pathKey(image) == targetKey) {
                referenced = true;
                break;
            }
        }
        if (referenced) break;
    }

    const QFileInfo targetInfo(resolveDataPath(target));
    const QString canonicalRoot = QFileInfo(m_globalRoot).canonicalFilePath();
    const QString canonicalTarget = targetInfo.canonicalFilePath();
#ifdef Q_OS_WIN
    const auto sensitivity = Qt::CaseInsensitive;
#else
    const auto sensitivity = Qt::CaseSensitive;
#endif
    const bool managedFile = !canonicalRoot.isEmpty() && !canonicalTarget.isEmpty()
        && canonicalTarget.startsWith(canonicalRoot + QLatin1Char('/'), sensitivity);
    if (targetInfo.exists() && !referenced) {
        if (!managedFile) {
            if (warning) *warning = QStringLiteral("Gambar dilepas dari aset. File di luar folder aset tetap disimpan.");
        } else if (!QFile::remove(targetInfo.absoluteFilePath())) {
            if (warning) *warning = QStringLiteral("Gambar dilepas dari aset, tetapi file masih terkunci dan belum terhapus.");
        }
    }
    reload();
    return true;
}

bool AssetLibrary::updateAsset(const QString &assetId, const QString &name,
    const QString &category, const QString &role, double confidence, QString *error)
{
    if (error) error->clear();
    const auto fail = [error](const QString &message) {
        if (error) *error = message;
        return false;
    };
    if (name.trimmed().isEmpty())
        return fail(QStringLiteral("Nama aset wajib diisi."));
    if (!std::isfinite(confidence) || confidence < 0.10 || confidence > 0.99)
        return fail(QStringLiteral("Confidence harus antara 0.10 dan 0.99."));
    if (category.trimmed().isEmpty())
        return fail(QStringLiteral("Kategori wajib diisi."));
    QFile file(m_libraryPath);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Gagal membuka daftar aset."));
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || !document.object().value("assets").isArray())
        return fail(QStringLiteral("Daftar aset tidak valid. Perubahan tidak disimpan."));
    auto root = document.object();
    auto assets = root.value("assets").toArray();
    for (int i = 0; i < assets.size(); ++i) {
        auto asset = assets[i].toObject();
        if (asset.value("id").toString() != assetId.trimmed()) continue;
        // Preserve identity, paths, capture metadata, search regions and any
        // unknown fields. Changing a library category never rewrites a lineup.
        asset["name"] = name.trimmed();
        asset["category"] = normalizedCategory(category);
        asset["role"] = role.trimmed();
        asset["confidence"] = confidence;
        assets[i] = asset;
        root["assets"] = assets;
        if (!writeLibraryRoot(root))
            return fail(QStringLiteral("Gagal menyimpan perubahan aset."));
        reload();
        return true;
    }
    return fail(QStringLiteral("Aset sudah tidak tersedia."));
}

bool AssetLibrary::setPrimaryImage(const QString &assetId, const QString &imageValue,
    QString *error)
{
    if (error) error->clear();
    const auto fail = [error](const QString &message) {
        if (error) *error = message;
        return false;
    };
    QFile file(m_libraryPath);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Gagal membuka daftar aset."));
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || !document.object().value("assets").isArray())
        return fail(QStringLiteral("Daftar aset tidak valid. Perubahan tidak disimpan."));
    auto root = document.object();
    auto assets = root.value("assets").toArray();
    const QString target = imageValue.trimmed();
    for (int i = 0; i < assets.size(); ++i) {
        auto asset = assets[i].toObject();
        if (asset.value("id").toString() != assetId.trimmed()) continue;
        const QString previous = asset.value("image").toString().trimmed();
        if (target == previous && !target.isEmpty()) return true;
        QJsonArray variants;
        bool found = false;
        for (const auto &value : asset.value("templates").toArray()) {
            if (value.isString() && value.toString().trimmed() == target) {
                found = true;
                continue;
            }
            variants.append(value);
        }
        if (!found || target.isEmpty())
            return fail(QStringLiteral("Gambar sudah tidak tersedia. Muat ulang daftar aset."));
        if (!QFileInfo(resolveDataPath(target)).isFile())
            return fail(QStringLiteral("Gambar utama harus memiliki file yang tersedia."));
        if (!previous.isEmpty() && !variants.contains(previous)) variants.prepend(previous);
        asset["image"] = target;
        asset["templates"] = variants;
        assets[i] = asset;
        root["assets"] = assets;
        if (!writeLibraryRoot(root))
            return fail(QStringLiteral("Gagal menyimpan perubahan aset."));
        reload();
        return true;
    }
    return fail(QStringLiteral("Aset sudah tidak tersedia."));
}

bool AssetLibrary::setVariantPriority(const QString &assetId, const QString &imageValue,
                                      int priority, QString *error)
{
    if (error) error->clear();
    const auto fail = [error](const QString &message) {
        if (error) *error = message;
        return false;
    };
    if (priority < 1 || priority > 99 || imageValue.trimmed().isEmpty())
        return fail("Priority harus 1-99 dan gambar harus valid.");
    QFile file(m_libraryPath);
    if (!file.open(QIODevice::ReadOnly)) return fail("Gagal membuka daftar aset.");
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || !document.object().value("assets").isArray())
        return fail("Daftar aset tidak valid. Priority tidak disimpan.");
    auto root = document.object();
    auto assets = root.value("assets").toArray();
    const auto target = imageValue.trimmed();
    for (int i = 0; i < assets.size(); ++i) {
        auto asset = assets.at(i).toObject();
        if (asset.value("id").toString().trimmed() != assetId.trimmed()) continue;
        if (!asset.value("role").toString().trimmed().startsWith("battle_popup_", Qt::CaseInsensitive))
            return fail("Priority khusus aset Battle Popup.");
        bool found = asset.value("image").toString().trimmed() == target;
        for (const auto &value : asset.value("templates").toArray())
            if (value.isString() && value.toString().trimmed() == target) found = true;
        if (!found) return fail("Gambar sudah tidak tersedia.");
        auto priorities = asset.value("variant_priorities").toObject();
        priorities[target] = priority;
        asset["variant_priorities"] = priorities;
        assets.replace(i, asset);
        root["assets"] = assets;
        if (!writeLibraryRoot(root)) return fail("Gagal menyimpan priority.");
        reload();
        return true;
    }
    return fail("Aset sudah tidak tersedia.");
}

bool AssetLibrary::recaptureAsset(
    const QString &assetId,
    const QImage &crop,
    const QString &captureResolution,
    QString *error
)
{
    if (crop.isNull())
    {
        if (error)
            *error = "Crop recapture kosong.";

        return false;
    }

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    QJsonArray assets =
        root.value("assets")
            .toArray();

    for (
        int i = 0;
        i < assets.size();
        ++i
    )
    {
        if (!assets.at(i).isObject())
            continue;

        QJsonObject object =
            assets.at(i).toObject();

        if (
            object
                .value("id")
                .toString()
                .trimmed()
            !=
            assetId.trimmed()
        )
        {
            continue;
        }

        const QString category =
            normalizedCategory(
                object
                    .value("category")
                    .toString("ui")
            );

        QString imageValue =
            object
                .value("image")
                .toString()
                .trimmed();

        if (imageValue.isEmpty())
        {
            imageValue =
                QString(
                    "assets/%1/%2.png"
                )
                .arg(
                    category,
                    assetId
                );

            object["image"] =
                imageValue;
        }

        const QString absolutePath =
            resolveDataPath(
                imageValue
            );

        QDir().mkpath(
            QFileInfo(absolutePath)
                .absolutePath()
        );

        if (
            !crop.save(
                absolutePath,
                "PNG"
            )
        )
        {
            if (error)
            {
                *error =
                    QString(
                        "Gagal menyimpan recapture:\n%1"
                    )
                    .arg(
                        absolutePath
                    );
            }

            return false;
        }

        object["capture_resolution"] =
            captureResolution;

        assets.replace(
            i,
            object
        );

        root["assets"] =
            assets;

        if (!writeLibraryRoot(root))
        {
            if (error)
                *error = "Gagal menyimpan metadata recapture.";

            return false;
        }

        reload();
        return true;
    }

    if (error)
    {
        *error =
            QString(
                "Asset tidak ditemukan: %1"
            )
            .arg(assetId);
    }

    return false;
}

bool AssetLibrary::captureEventRole(
    const QString &role,
    const QString &label,
    double confidence,
    const QImage &crop,
    const QString &captureResolution,
    bool replace,
    QString *error
)
{
    const QString cleanRole =
        role
            .trimmed()
            .toLower();

    if (
        cleanRole.isEmpty()
        ||
        crop.isNull()
    )
    {
        if (error)
            *error = "Role/crop event tidak valid.";

        return false;
    }

    confidence =
        qBound(
            0.10,
            confidence,
            0.99
        );

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    QJsonArray assets =
        root.value("assets")
            .toArray();

    int primaryIndex = -1;

    for (
        int i = 0;
        i < assets.size();
        ++i
    )
    {
        if (!assets.at(i).isObject())
            continue;

        const QJsonObject object =
            assets.at(i).toObject();

        if (
            object
                .value("role")
                .toString()
                .trimmed()
                .toLower()
            ==
            cleanRole
        )
        {
            primaryIndex = i;
            break;
        }
    }

    if (
        replace
        &&
        primaryIndex >= 0
    )
    {
        QJsonObject primary =
            assets.at(
                primaryIndex
            )
            .toObject();

        QString imageValue =
            primary
                .value("image")
                .toString()
                .trimmed();

        if (imageValue.isEmpty())
        {
            imageValue =
                QString(
                    "assets/buttons/%1.png"
                )
                .arg(cleanRole);

            primary["image"] =
                imageValue;
        }

        const QString absolutePath =
            resolveDataPath(
                imageValue
            );

        QDir().mkpath(
            QFileInfo(absolutePath)
                .absolutePath()
        );

        if (
            !crop.save(
                absolutePath,
                "PNG"
            )
        )
        {
            if (error)
                *error = "Gagal menyimpan gambar event replacement.";

            return false;
        }

        primary["name"] =
            label;

        primary["category"] =
            "buttons";

        primary["role"] =
            cleanRole;

        primary["confidence"] =
            confidence;

        primary["capture_resolution"] =
            captureResolution;

        primary["search_scope"] =
            "full";

        primary["enabled"] =
            true;

        // Sama seperti Python final: REPLACE mengosongkan variant lama
        // dari deteksi, lalu menyisakan satu primary asset role ini.
        primary["templates"] =
            QJsonArray();

        const QString keepId =
            primary
                .value("id")
                .toString();

        QJsonArray kept;

        for (
            int i = 0;
            i < assets.size();
            ++i
        )
        {
            if (!assets.at(i).isObject())
            {
                kept.append(
                    assets.at(i)
                );
                continue;
            }

            const QJsonObject object =
                assets.at(i).toObject();

            const QString objectRole =
                object
                    .value("role")
                    .toString()
                    .trimmed()
                    .toLower();

            const QString objectId =
                object
                    .value("id")
                    .toString();

            if (
                objectRole == cleanRole
                &&
                objectId != keepId
            )
            {
                continue;
            }

            kept.append(
                objectId == keepId
                    ? primary
                    : object
            );
        }

        root["assets"] =
            kept;

        if (!writeLibraryRoot(root))
        {
            if (error)
                *error = "Gagal menyimpan metadata event replacement.";

            return false;
        }

        reload();
        return true;
    }

    const QString preferredId =
        makeUniqueAssetId(
            cleanRole,
            assets
        );

    const QString relativePath =
        QString(
            "assets/buttons/%1.png"
        )
        .arg(
            preferredId
        );

    const QString absolutePath =
        resolveDataPath(
            relativePath
        );

    QDir().mkpath(
        QFileInfo(absolutePath)
            .absolutePath()
    );

    if (
        !crop.save(
            absolutePath,
            "PNG"
        )
    )
    {
        if (error)
            *error = "Gagal menyimpan gambar event.";

        return false;
    }

    QJsonObject object;

    object["id"] =
        preferredId;

    object["name"] =
        label;

    object["category"] =
        "buttons";

    object["role"] =
        cleanRole;

    object["image"] =
        relativePath;

    object["confidence"] =
        confidence;

    object["capture_resolution"] =
        captureResolution;

    object["search_scope"] =
        "full";

    object["enabled"] =
        true;

    assets.append(object);

    root["assets"] =
        assets;

    if (!writeLibraryRoot(root))
    {
        QFile::remove(
            absolutePath
        );

        if (error)
            *error = "Gagal menyimpan metadata event.";

        return false;
    }

    reload();
    return true;
}

bool AssetLibrary::updateRoleConfidence(
    const QString &role,
    double confidence
)
{
    const QString cleanRole =
        role
            .trimmed()
            .toLower();

    if (cleanRole.isEmpty())
        return false;

    confidence =
        qBound(
            0.10,
            confidence,
            0.99
        );

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    QJsonArray assets =
        root.value("assets")
            .toArray();

    bool changed = false;

    for (
        int i = 0;
        i < assets.size();
        ++i
    )
    {
        if (!assets.at(i).isObject())
            continue;

        QJsonObject object =
            assets.at(i).toObject();

        if (
            object
                .value("role")
                .toString()
                .trimmed()
                .toLower()
            !=
            cleanRole
        )
        {
            continue;
        }

        object["confidence"] =
            confidence;

        assets.replace(
            i,
            object
        );

        changed = true;
    }

    if (!changed)
        return false;

    root["assets"] =
        assets;

    if (!writeLibraryRoot(root))
        return false;

    reload();
    return true;
}

bool AssetLibrary::removeAssetFiles(
    const QJsonObject &asset
) const
{
    QStringList values;

    const QString primary =
        asset.value("image")
            .toString()
            .trimmed();

    if (!primary.isEmpty())
        values << primary;

    const QJsonArray templates =
        asset.value("templates")
            .toArray();

    for (
        const QJsonValue &value :
            templates
    )
    {
        if (
            value.isString()
            &&
            !value
                .toString()
                .trimmed()
                .isEmpty()
        )
        {
            values
                << value
                    .toString()
                    .trimmed();
        }
    }

    const QString safeRoot =
        QDir::cleanPath(
            QFileInfo(m_globalRoot)
                .absoluteFilePath()
        );

    bool allOk = true;

    for (
        const QString &value :
            values
    )
    {
        const QString path =
            resolveDataPath(value);

        if (path.isEmpty())
            continue;

        const QString absolute =
            QDir::cleanPath(
                QFileInfo(path)
                    .absoluteFilePath()
            );

        // Jangan pernah delete file di luar data/global.
        if (
            absolute
                .compare(
                    safeRoot,
                    Qt::CaseInsensitive
                )
            ==
            0
            ||
            !absolute
                .startsWith(
                    safeRoot
                        +
                    QDir::separator(),
                    Qt::CaseInsensitive
                )
        )
        {
            continue;
        }

        if (
            QFileInfo::exists(
                absolute
            )
            &&
            !QFile::remove(
                absolute
            )
        )
        {
            allOk = false;
        }
    }

    return allOk;
}

bool AssetLibrary::deleteAsset(
    const QString &assetId,
    bool deleteFiles
)
{
    const QString cleanId =
        assetId.trimmed();

    if (cleanId.isEmpty())
        return false;

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    const QJsonArray assets =
        root.value("assets")
            .toArray();

    QJsonArray kept;

    bool found = false;
    bool filesOk = true;

    for (
        const QJsonValue &value :
            assets
    )
    {
        if (!value.isObject())
        {
            kept.append(value);
            continue;
        }

        const QJsonObject object =
            value.toObject();

        if (
            object
                .value("id")
                .toString()
                .trimmed()
            ==
            cleanId
        )
        {
            found = true;

            if (deleteFiles)
            {
                filesOk =
                    removeAssetFiles(
                        object
                    )
                    &&
                    filesOk;
            }

            continue;
        }

        kept.append(
            object
        );
    }

    if (!found)
        return false;

    root["assets"] =
        kept;

    if (!writeLibraryRoot(root))
        return false;

    reload();

    return filesOk;
}

bool AssetLibrary::deleteRoleAssets(
    const QString &role,
    bool deleteFiles
)
{
    const QString cleanRole =
        role
            .trimmed()
            .toLower();

    if (cleanRole.isEmpty())
        return false;

    QJsonObject root =
        readObjectFile(
            m_libraryPath
        );

    const QJsonArray assets =
        root.value("assets")
            .toArray();

    QJsonArray kept;

    bool found = false;
    bool filesOk = true;

    for (
        const QJsonValue &value :
            assets
    )
    {
        if (!value.isObject())
        {
            kept.append(value);
            continue;
        }

        const QJsonObject object =
            value.toObject();

        if (
            object
                .value("role")
                .toString()
                .trimmed()
                .toLower()
            ==
            cleanRole
        )
        {
            found = true;

            if (deleteFiles)
            {
                filesOk =
                    removeAssetFiles(
                        object
                    )
                    &&
                    filesOk;
            }

            continue;
        }

        kept.append(
            object
        );
    }

    if (!found)
        return false;

    root["assets"] =
        kept;

    if (!writeLibraryRoot(root))
        return false;

    reload();

    return filesOk;
}

int AssetLibrary::totalCount() const
{
    return m_assets.size();
}

int AssetLibrary::validPrimaryCount() const
{
    int count = 0;

    for (
        const VisualAsset &asset :
            m_assets
    )
    {
        if (asset.primaryExists)
            ++count;
    }

    return count;
}

int AssetLibrary::missingPrimaryCount() const
{
    return totalCount()
        -
        validPrimaryCount();
}

int AssetLibrary::totalExistingTemplateCount() const
{
    int count = 0;

    for (
        const VisualAsset &asset :
            m_assets
    )
    {
        count +=
            asset.existingTemplateCount;
    }

    return count;
}

QString AssetLibrary::resolveDataPath(
    const QString &value
) const
{
    const QString clean =
        QDir::fromNativeSeparators(
            value.trimmed()
        );

    if (clean.isEmpty())
        return QString();

    QFileInfo info(clean);

    if (info.isAbsolute())
    {
        return QDir::cleanPath(
            info.absoluteFilePath()
        );
    }

    return QDir::cleanPath(
        QDir(m_globalRoot)
            .filePath(clean)
    );
}

QString AssetLibrary::normalizedCategory(
    const QString &value
)
{
    QString category =
        value
            .trimmed()
            .toLower();

    if (category.isEmpty())
        category = "ui";

    return category;
}

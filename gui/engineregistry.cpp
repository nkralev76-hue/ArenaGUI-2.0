#include "engineregistry.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <algorithm>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUuid>

namespace arena {

EngineRegistry::EngineRegistry(QObject* parent) : QObject(parent) {}

QString EngineRegistry::bundledEnginePath() const {
    return QDir(QCoreApplication::applicationDirPath()).filePath("arenaengine.exe");
}

QString EngineRegistry::storagePath() const {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dir.isEmpty()) dir = QCoreApplication::applicationDirPath();
    QDir().mkpath(dir);
    return QDir(dir).filePath("engines.json");
}

EngineProfile* EngineRegistry::find(const QString& id) {
    for (auto& e : engines_) if (e.id == id) return &e;
    return nullptr;
}

QString EngineRegistry::add(const EngineProfile& profile) {
    EngineProfile p = profile;
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (p.name.isEmpty()) p.name = QFileInfo(p.path).completeBaseName();
    engines_.push_back(p);
    save();
    emit changed();
    return p.id;
}

void EngineRegistry::update(const EngineProfile& profile) {
    for (auto& e : engines_) {
        if (e.id == profile.id) { e = profile; break; }
    }
    save();
    emit changed();
}

void EngineRegistry::remove(const QString& id) {
    for (int i = 0; i < engines_.size(); ++i) {
        if (engines_[i].id == id) {
            if (engines_[i].path == bundledEnginePath()) {
                // keep the bundled engine registered
                engines_.removeAt(i);
                engines_.push_front(EngineProfile{});
                engines_.front().id = id;
                engines_.front().name = "ArenaEngine 2.0";
                engines_.front().path = bundledEnginePath();
                engines_.front().ownBook = true;
                engines_.front().ponder = false;
                break;
            }
            engines_.removeAt(i);
            break;
        }
    }
    save();
    emit changed();
}

void EngineRegistry::ensureDefaults() {
    const QString bundled = bundledEnginePath();
    const QString bundledCanon = QFileInfo(bundled).canonicalFilePath();
    auto isBundled = [&](const EngineProfile& e) {
        const QString p = e.path;
        const QString pc = QFileInfo(p).canonicalFilePath();
        if (!bundled.isEmpty() && (p == bundled || (!bundledCanon.isEmpty() && !pc.isEmpty() && pc == bundledCanon)))
            return true;
        // Heuristic for older entries that point to the bundled arenaengine by name
        const QString base = QFileInfo(p).fileName().toLower();
        if ((base == "arenaengine.exe" || base == "arenaengine") && e.name.contains("ArenaEngine", Qt::CaseInsensitive))
            return true;
        return false;
    };

    // Remove duplicate bundled entries, keep one (prefer canonical id)
    int keep = -1;
    for (int i = 0; i < engines_.size(); ++i) {
        if (!isBundled(engines_[i])) continue;
        if (keep < 0 || engines_[i].id == QStringLiteral("bundled-engine")) keep = i;
    }
    if (keep >= 0) {
        for (int i = engines_.size() - 1; i >= 0; --i) {
            if (i != keep && isBundled(engines_[i])) engines_.removeAt(i);
        }
        // recompute kept index
        keep = -1;
        for (int i = 0; i < engines_.size(); ++i) if (isBundled(engines_[i])) { keep = i; break; }
        if (keep >= 0) {
            if (engines_[keep].id.isEmpty()) engines_[keep].id = QStringLiteral("bundled-engine");
            if (engines_[keep].name.isEmpty()) engines_[keep].name = QStringLiteral("ArenaEngine 2.0");
            if (QFileInfo::exists(bundled)) engines_[keep].path = bundled;
            engines_[keep].ownBook = true;
            // keep ponder as configured
        }
    }

    bool haveOurs = false;
    for (const auto& e : engines_) if (isBundled(e)) { haveOurs = true; break; }

    if (!haveOurs && QFileInfo::exists(bundled)) {
        EngineProfile p;
        p.name = QStringLiteral("ArenaEngine 2.0");
        p.path = bundled;
        p.ownBook = true;
        p.ponder = false;
        p.elo = 2000;
        p.id = QStringLiteral("bundled-engine");
        bool idTaken = false;
        for (const auto& e : engines_) if (e.id == p.id) idTaken = true;
        if (idTaken) p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        engines_.push_back(p);
    }

    if (!engines_.isEmpty()) {
        // make sure the built-in one sorts first
        std::stable_sort(engines_.begin(), engines_.end(), [&](const EngineProfile& a, const EngineProfile& b) {
            return isBundled(a) > isBundled(b);
        });
    }
    save();
}

void EngineRegistry::load() {
    engines_.clear();
    QFile f(storagePath());
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (doc.isArray()) {
            for (const QJsonValue& v : doc.array()) {
                const QJsonObject o = v.toObject();
                EngineProfile p;
                p.id = o["id"].toString();
                p.name = o["name"].toString();
                p.path = o["path"].toString();
                p.args = o["args"].toString();
                p.workingDir = o["workingDir"].toString();
                p.ownBook = o["ownBook"].toBool(true);
                p.ponder = o["ponder"].toBool(false);
                p.hashMb = o["hash"].toInt(128);
                p.threads = o["threads"].toInt(1);
                p.skill = o["skill"].toInt(20);
                p.elo = o["elo"].toInt(0);
                const QJsonObject opts = o["options"].toObject();
                for (auto it = opts.begin(); it != opts.end(); ++it) p.options.insert(it.key(), it.value().toVariant());
                // Older builds used QFileInfo::baseName(), which cuts the name at
                // the first dot: crime-1.6.exe became "crime-1". Restore the full
                // base name when the stored name is exactly that truncated form,
                // so two versions of the same engine stay distinguishable.
                if (!p.path.isEmpty()) {
                    const QFileInfo fi(p.path);
                    const QString truncated = fi.baseName();
                    const QString complete = fi.completeBaseName();
                    if (!complete.isEmpty() && p.name == truncated && complete != truncated)
                        p.name = complete;
                }
                if (p.id.isEmpty()) p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                engines_.push_back(p);
            }
        }
    }
    ensureDefaults();
}

void EngineRegistry::save() const {
    QJsonArray arr;
    for (const auto& e : engines_) {
        QJsonObject o;
        o["id"] = e.id;
        o["name"] = e.name;
        o["path"] = e.path;
        o["args"] = e.args;
        o["workingDir"] = e.workingDir;
        o["ownBook"] = e.ownBook;
        o["ponder"] = e.ponder;
        o["hash"] = e.hashMb;
        o["threads"] = e.threads;
        o["skill"] = e.skill;
        o["elo"] = e.elo;
        QJsonObject opts;
        for (auto it = e.options.constBegin(); it != e.options.constEnd(); ++it)
            opts.insert(it.key(), QJsonValue::fromVariant(it.value()));
        o["options"] = opts;
        arr.append(o);
    }
    QFile f(storagePath());
    if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

} // namespace arena

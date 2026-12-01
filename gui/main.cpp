#include "mainwindow.h"
#include "../core/chess.h"
#include "../engine/eval.h"
#include "engineregistry.h"
#include "piecepainter.h"
#include "tournament.h"
#include "updatechecker.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMutex>
#include <QMutexLocker>
#include <QPixmap>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTextStream>
#include <QTimer>
#include <QTranslator>

#include <memory>

static void tourLog(const QString& line) {
    QFile f("tourtest.log");
    if (f.open(QIODevice::Append | QIODevice::Text)) f.write((line + QChar(10)).toUtf8());
}

#ifndef ARENA_VERSION
#define ARENA_VERSION "0.0.0"
#endif

static QMutex g_logMutex;
static QString g_appLogPath;
static constexpr qint64 kMaxAppLogBytes = 2 * 1024 * 1024; // 2 MB

// Load the Bulgarian UI unless the user chose English. The language is read
// from the same settings store as the rest of the GUI; --lang bg|en overrides
// it for testing.
static void installUiTranslations(QApplication& app) {
    QString lang;
    const int langIndex = app.arguments().indexOf("--lang");
    if (langIndex >= 0 && langIndex + 1 < app.arguments().size())
        lang = app.arguments().at(langIndex + 1).trimmed().toLower();
    if (lang.isEmpty()) {
        QSettings st(QSettings::defaultFormat(), QSettings::UserScope,
                     "ArenaGUI", "ArenaGUI");
        lang = st.value("ui/language", "bg").toString().trimmed().toLower();
    }
    if (lang == "auto")
        lang = QLocale::system().language() == QLocale::Bulgarian ? "bg" : "en";
    if (lang != "bg") return;

    // Standard Qt strings (dialog buttons, file dialogs) first, then ours so
    // ArenaGUI's own translations win on the rare shared source string.
    auto* qtTranslator = new QTranslator(&app);
    if (qtTranslator->load(QStringLiteral(":/i18n/qtbase_bg.qm")))
        QCoreApplication::installTranslator(qtTranslator);
    auto* appTranslator = new QTranslator(&app);
    if (appTranslator->load(QStringLiteral(":/i18n/arenagui_bg.qm")))
        QCoreApplication::installTranslator(appTranslator);
    qInfo() << "Bulgarian UI enabled";
}

static void appMessageHandler(QtMsgType type, const QMessageLogContext&, const QString& msg) {
    QMutexLocker lock(&g_logMutex);
    if (g_appLogPath.isEmpty()) return;
    QFileInfo fi(g_appLogPath);
    if (fi.exists() && fi.size() > kMaxAppLogBytes) {
        QFile::remove(g_appLogPath);
    }
    QFile f(g_appLogPath);
    if (!f.open(QIODevice::Append | QIODevice::Text)) return;
    QTextStream ts(&f);
    const char* level = "DBG";
    switch (type) {
        case QtDebugMsg: level = "DBG"; break;
        case QtInfoMsg: level = "INF"; break;
        case QtWarningMsg: level = "WRN"; break;
        case QtCriticalMsg: level = "CRT"; break;
        case QtFatalMsg: level = "FTL"; break;
    }
    ts << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz ")
       << level << " " << msg << "\n";
    ts.flush();
}


int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("ArenaGUI");
    QApplication::setApplicationDisplayName("ArenaGUI");
    QApplication::setOrganizationName("ArenaGUI");
    QApplication::setApplicationVersion(QStringLiteral(ARENA_VERSION));
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setWindowIcon(arena::pieceIcon(arena::KING, arena::WHITE));

    {
        const QString logDir = QCoreApplication::applicationDirPath() + "/logs";
        QDir().mkpath(logDir);
        g_appLogPath = logDir + "/arenagui.log";
        qInstallMessageHandler(appMessageHandler);
        qInfo() << "ArenaGUI started, log file:" << g_appLogPath;
    }

    const bool selftestRun = app.arguments().contains("--selftest");
    if (selftestRun) {
        // The selftest must not depend on (or overwrite) the user's saved layout,
        // board theme and engine list: run it against a throwaway INI file.
        const QString settingsDir = QDir(QDir::tempPath()).filePath("arenagui-selftest");
        QDir().mkpath(settingsDir);
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir);
        QSettings probe(QSettings::IniFormat, QSettings::UserScope,
                        QCoreApplication::organizationName(), QCoreApplication::applicationName());
        QFile::remove(probe.fileName());
        // Keep the engine list out of the user's profile as well.
        QStandardPaths::setTestModeEnabled(true);
        qInfo() << "selftest settings file" << probe.fileName()
                << "engines" << QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    }

    installUiTranslations(app);

    qRegisterMetaType<arena::Move>("arena::Move");
    qRegisterMetaType<arena::GameResult>("arena::GameResult");

    arena::zob::init();
    arena::eval::init();

    // Diagnostic mode: verify the version comparison and query GitHub once.
    // Exit codes: 0 = check completed, 1 = comparison self-check failed,
    // 2 = network/API failure, 3 = timeout.
    if (app.arguments().contains("--updatecheck")) {
        // Optional argument: pretend to be an older version, e.g.
        // `ArenaGUI.exe --updatecheck 2.0.13` exercises the update-available path.
        const int checkIndex = app.arguments().indexOf("--updatecheck");
        if (checkIndex >= 0 && checkIndex + 1 < app.arguments().size()) {
            const QString simulated = app.arguments().at(checkIndex + 1);
            if (!simulated.startsWith(QLatin1Char('-'))) {
                QApplication::setApplicationVersion(simulated);
                qInfo() << "updatecheck simulated current version" << simulated;
            }
        }

        const bool compareOk =
            arena::UpdateChecker::isNewer("v2.0.15", "2.0.14")
            && arena::UpdateChecker::isNewer("2.1", "2.0.99")
            && arena::UpdateChecker::isNewer("v3.0.0", "2.99.99")
            && !arena::UpdateChecker::isNewer("2.0.14", "2.0.14")
            && !arena::UpdateChecker::isNewer("v2.0.9", "2.0.10")
            && arena::UpdateChecker::isNewer("v3.0.1", "3.0")
            && !arena::UpdateChecker::isNewer("3.0", "3.0")
            && arena::UpdateChecker::isNewer("v3.0.2", "3.0.1")
            && !arena::UpdateChecker::isNewer("3.0.1", "3.0.1")
            && arena::UpdateChecker::isNewer("v3.0.3", "3.0.2")
            && !arena::UpdateChecker::isNewer("3.0.2", "3.0.2")
            && !arena::UpdateChecker::isNewer("garbage", "0.0.1");
        qInfo() << "updatecheck version compare ok=" << compareOk;
        if (!compareOk) return 1;

        auto* checker = new arena::UpdateChecker(&app);
        QObject::connect(checker, &arena::UpdateChecker::updateAvailable, &app,
                         [](const QString& version, const QString& releaseUrl,
                            const QString& downloadUrl, const QString& notes, bool) {
                             qInfo() << "updatecheck available" << version << releaseUrl
                                     << downloadUrl << "notes chars" << notes.size();
                             QCoreApplication::exit(0);
                         });
        QObject::connect(checker, &arena::UpdateChecker::upToDate, &app,
                         [](const QString& version, bool) {
                             qInfo() << "updatecheck up-to-date" << version;
                             QCoreApplication::exit(0);
                         });
        QObject::connect(checker, &arena::UpdateChecker::checkFailed, &app,
                         [](const QString& error, bool) {
                             qWarning() << "updatecheck failed" << error;
                             QCoreApplication::exit(2);
                         });
        checker->check(true);
        QTimer::singleShot(20000, &app, []() {
            qWarning() << "updatecheck timeout";
            QCoreApplication::exit(3);
        });
        return app.exec();
    }

    arena::MainWindow window;
    window.show();

    if (app.arguments().contains("--autoplay")) {
        window.resize(1100, 800);
        QTimer::singleShot(100, &window, [&window]() { window.autoPlay(200); });
        return app.exec();
    }

    if (app.arguments().contains("--tourtest")) {
        auto* reg = new arena::EngineRegistry(&app);
        reg->load();
        reg->ensureDefaults();
        const QString first = reg->engines().isEmpty() ? QString() : reg->engines().front().id;
        if (first.isEmpty()) {
            tourLog("no engine");
            return 0;
        }
        arena::EngineProfile copy = *reg->find(first);
        copy.id.clear();
        copy.name = "ArenaEngine B";
        const QString second = reg->add(copy);

        auto argValue = [&app](const QString& name, int fallback) {
            const int i = app.arguments().indexOf(name);
            if (i >= 0 && i + 1 < app.arguments().size()) return app.arguments()[i + 1].toInt();
            return fallback;
        };

        arena::TournamentConfig cfg;
        cfg.name = "ArenaGUI tourtest";
        cfg.engineIds << first << second;
        cfg.format = arena::TournamentFormat::Gauntlet;
        cfg.cycles = std::max(1, argValue("--cycles", 1));
        cfg.swapColors = true;
        cfg.tc.enabled = true;
        cfg.tc.baseMs = 8000;
        cfg.tc.incMs = 50;
        cfg.resignCp = 300;
        cfg.resignMoves = 4;
        cfg.drawCp = 60;
        cfg.drawMoves = 8;
        cfg.maxMoves = 40;
        cfg.pgnFile = "tourtest.pgn";
        cfg.livePgn = true;
        cfg.parallelGames = std::clamp(argValue("--parallel", 1), 1, 32);

        arena::TournamentSave saved;
        const bool haveSaved = app.arguments().contains("--resume") &&
                               arena::TournamentRunner::loadSavedTournament(cfg.name, &saved);
        if (haveSaved) {
            // The temporary opponent gets a new id on every run; remap the
            // saved tournament so it still refers to the engine in this process.
            QString oldSecond;
            for (const QString& id : saved.config.engineIds)
                if (id != first) oldSecond = id;
            auto remap = [&oldSecond, &second](QString& id) {
                if (!oldSecond.isEmpty() && id == oldSecond) id = second;
            };
            for (QString& id : saved.config.engineIds) remap(id);
            for (arena::Pairing& p : saved.pairings) { remap(p.whiteId); remap(p.blackId); }
            for (arena::Standing& s : saved.standings) remap(s.engineId);
            for (arena::GameRecord& r : saved.results) { remap(r.whiteId); remap(r.blackId); }
            cfg = saved.config;
            tourLog(QString("resuming saved tournament: %1/%2 games, parallel=%3")
                        .arg(saved.gameIndex).arg(saved.pairings.size()).arg(cfg.parallelGames));
        }
        tourLog(QString("start total builds parallel=%1 cycles=%2 resume=%3")
                    .arg(cfg.parallelGames).arg(cfg.cycles).arg(haveSaved ? "yes" : "no"));

        auto* runner = new arena::TournamentRunner(cfg, reg, &app);
        if (haveSaved) runner->resumeFromSave(saved);
        // Follow the broadcast file while the games run: every move must land
        // there without waiting for the game to finish.
        const QString livePath = arena::TournamentRunner::livePgnPathFor(cfg.pgnFile);
        tourLog(QString("LIVE path %1").arg(livePath));
        auto* liveWatch = new QTimer(&app);
        auto liveChanges = std::make_shared<int>(0);
        auto lastLive = std::make_shared<QString>();
        QObject::connect(liveWatch, &QTimer::timeout, &app, [livePath, liveChanges, lastLive]() {
            QFile f(livePath);
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
            const QString text = QString::fromUtf8(f.readAll());
            if (text == *lastLive) return;
            *lastLive = text;
            ++*liveChanges;
            if (*liveChanges <= 4) {
                const QString lastLine = text.trimmed().section('\n', -1);
                tourLog(QString("LIVE change %1 bytes=%2 last=%3")
                            .arg(*liveChanges).arg(text.size()).arg(lastLine.right(60)));
            }
        });
        liveWatch->start(100);
        QObject::connect(runner, &arena::TournamentRunner::gameFinished, &app,
                         [&app, cfg](int n, const QString& pgn, const QString& summary) {
                             tourLog(QString("GAME %1 %2").arg(n).arg(summary));
                             tourLog(pgn.section('\n', 0, 6));
                             QTimer::singleShot(150, &app, [cfg, n]() {
                                 QFile f(arena::TournamentRunner::stateFilePath(cfg.name));
                                 if (!f.open(QIODevice::ReadOnly)) {
                                     tourLog(QString("SAVE after game %1: missing").arg(n));
                                     return;
                                 }
                                 const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
                                 QStringList indices;
                                 for (const QJsonValue& v : root.value("results").toArray())
                                     indices << QString::number(v.toObject().value("index").toInt());
                                 tourLog(QString("SAVE after game %1: results=%2 indices=[%3] gameIndex=%4")
                                             .arg(n)
                                             .arg(root.value("results").toArray().size())
                                             .arg(indices.join(','))
                                             .arg(root.value("gameIndex").toInt()));
                             });
                         });
        QObject::connect(runner, &arena::TournamentRunner::finished, &app,
                         [runner, &app, liveChanges, livePath]() {
            tourLog(QString("LIVE total changes %1").arg(*liveChanges));
            QFile lf(livePath);
            if (!lf.open(QIODevice::ReadOnly | QIODevice::Text)) {
                tourLog("LIVE final file missing");
            } else {
                const QString text = QString::fromUtf8(lf.readAll());
                const QString result = text.section(QStringLiteral("[Result \""), 1).section('"', 0, 0);
                tourLog(QString("LIVE final bytes=%1 result=%2 matchesRunner=%3")
                            .arg(text.size()).arg(result)
                            .arg(text.trimmed() == runner->livePgnText().trimmed() ? "yes" : "no"));
            }
            const auto& rows = runner->standings();
            for (int i = 0; i < rows.size(); ++i) {
                const auto& s = rows[i];
                tourLog(QString("STANDING %1 games=%2 w=%3 d=%4 l=%5 pct=%6 perf=%7 margin=%8 los=%9")
                            .arg(s.name).arg(s.games).arg(s.wins).arg(s.draws).arg(s.losses)
                            .arg(s.percent(), 0, 'f', 1)
                            .arg(s.performance(), 0, 'f', 1)
                            .arg(arena::performanceMargin95(s), 0, 'f', 1)
                            .arg(i == 0 ? 50.0 : runner->losVsLeader(s) * 100.0, 0, 'f', 1));
            }
            for (const auto& h : runner->headToHead()) {
                tourLog(QString("H2H %1 vs %2 games=%3 w=%4 d=%5 l=%6 los=%7")
                            .arg(h.aId, h.bId).arg(h.games).arg(h.aWins).arg(h.draws).arg(h.bWins)
                            .arg(h.los() * 100.0, 0, 'f', 1));
            }
            for (const auto& o : runner->openingStats()) {
                tourLog(QString("OPENING %1 games=%2 w=%3 d=%4 l=%5 whiteScore=%6")
                            .arg(o.name).arg(o.games).arg(o.whiteWins).arg(o.draws).arg(o.blackWins)
                            .arg(o.whiteScore() * 100.0, 0, 'f', 1));
            }
            tourLog(QString("RESULTS %1").arg(runner->results().size()));
            tourLog("FINISHED");
            QTimer::singleShot(200, &app, []() { QApplication::quit(); });
        });
        QTimer::singleShot(240000, &app, []() { tourLog("TIMEOUT"); QApplication::quit(); });
        const int stopAfter = argValue("--stopafter", 0);
        if (stopAfter > 0) {
            QTimer::singleShot(stopAfter, &app, [runner, &app, stopAfter]() {
                tourLog(QString("STOPPING after %1 ms").arg(stopAfter));
                runner->stop();
                tourLog(QString("STOPPED results=%1 gameNumber=%2")
                            .arg(runner->results().size()).arg(runner->gameNumber()));
                QTimer::singleShot(300, &app, []() { QApplication::quit(); });
            });
        }
        QTimer::singleShot(50, runner, [runner]() { runner->start(); });
        return app.exec();
    }

    if (selftestRun) {
        window.resize(1280, 860);
        QTimer::singleShot(100, &window, [&window]() { window.selfTest(); });
        return app.exec();
    }

    if (app.arguments().contains("--screenshot")) {
        QString out = "screenshot.png";
        const int idx = app.arguments().indexOf("--screenshot");
        if (idx >= 0 && idx + 1 < app.arguments().size()) out = app.arguments()[idx + 1];
        window.resize(1440, 940);
        window.demoPosition();
        QTimer::singleShot(1500, &window, [&window, out]() {
            const QPixmap pm = window.grab();
            pm.save(out);
            QApplication::quit();
        });
    }
    return app.exec();
}

#include "engineworker.h"
#include "../core/chess.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>

namespace arena {

EngineWorker::EngineWorker(const EngineProfile& profile, QObject* parent)
    : QObject(parent), profile_(profile) {
    handshakeTimer_.setSingleShot(true);
    handshakeTimer_.setInterval(12000);
    connect(&handshakeTimer_, &QTimer::timeout, this, [this]() {
        if (state_ == State::Starting || state_ == State::Handshake) {
            emit engineDied(tr("Engine \"%1\" did not answer the UCI handshake.").arg(profile_.name));
            killProcess();
        }
    });

    connect(&process_, &QProcess::readyReadStandardOutput, this, &EngineWorker::onStdout);
    connect(&process_, &QProcess::readyReadStandardError, this, &EngineWorker::onStderr);
    connect(&process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        onFinished(code, status);
    });
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            emit engineDied(tr("Could not start \"%1\". Check the engine path.").arg(profile_.path));
            state_ = State::Idle;
            handshakeTimer_.stop();
        }
    });
}

EngineWorker::~EngineWorker() {
    quitting_ = true;
    if (process_.state() != QProcess::NotRunning) {
        process_.write("quit\n");
        process_.waitForFinished(400);
        if (process_.state() != QProcess::NotRunning) {
            process_.kill();
            process_.waitForFinished(400);
        }
    }
}

bool EngineWorker::start(QString* error) {
    if (state_ != State::Idle) return true;
    if (profile_.path.isEmpty()) {
        if (error) *error = tr("No engine executable configured.");
        return false;
    }
    QString path = profile_.path;
    if (!QFileInfo::exists(path)) {
        if (error) *error = tr("Engine executable not found:\n%1").arg(path);
        return false;
    }
    QStringList args;
    if (!profile_.args.trimmed().isEmpty()) {
        args = QProcess::splitCommand(profile_.args);
    }
    if (!profile_.workingDir.isEmpty()) process_.setWorkingDirectory(profile_.workingDir);
    process_.setProgram(path);
    process_.setArguments(args);
    process_.setProcessChannelMode(QProcess::SeparateChannels);
    state_ = State::Starting;
    handshakeTimer_.start();
    process_.start();
    if (!process_.waitForStarted(6000)) {
        if (error) *error = tr("Engine failed to start:\n%1").arg(process_.errorString());
        state_ = State::Idle;
        return false;
    }
    send("uci");
    state_ = State::Handshake;
    return true;
}

void EngineWorker::quitGracefully() {
    quitting_ = true;
    if (process_.state() != QProcess::NotRunning) {
        send("quit");
        QTimer::singleShot(600, this, [this]() {
            if (process_.state() != QProcess::NotRunning) {
                process_.kill();
            }
        });
    }
}

void EngineWorker::killProcess() {
    quitting_ = true;
    handshakeTimer_.stop();
    pondering_ = false;
    stopRequested_ = false;
    pendingGo_.valid = false;
    if (process_.state() != QProcess::NotRunning) process_.kill();
    state_ = State::Idle;
}

void EngineWorker::send(const QString& line) {
    if (process_.state() == QProcess::NotRunning) return;
    process_.write((line + "\n").toUtf8());
    if (logEnabled_ && line != "isready") {
        emit logLine("--> " + line, false);
        qDebug().noquote() << "[uci]" << profile_.name << "-->" << line;
    }
}

void EngineWorker::setOption(const QString& name, const QVariant& value) {
    QString v = value.typeId() == QMetaType::Bool ? (value.toBool() ? "true" : "false") : value.toString();
    send(QString("setoption name %1 value %2").arg(name, v));
}

void EngineWorker::sendUciNewGame() { send("ucinewgame"); handshakeTimer_.stop(); }

void EngineWorker::setPosition(const QString& startFen, const QString& moves) {
    static const QString startFenText = QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    QString cmd = "position ";
    // A Chess960 position must be sent as FEN (startpos assumes the standard setup).
    const bool isStd = !startFen.isEmpty() && startFen == startFenText;
    if (startFen.isEmpty() || (isStd && !chess960_)) cmd += "startpos";
    else cmd += "fen " + (startFen.isEmpty() ? startFenText : startFen);
    if (!moves.isEmpty()) cmd += " moves " + moves;
    posCmd_ = cmd;
}

void EngineWorker::setChess960(bool on) {
    if (chess960_ == on) return;
    chess960_ = on;
    if ((state_ == State::Ready || state_ == State::Searching) && supportsOption("UCI_Chess960"))
        setOption("UCI_Chess960", on);
}

void EngineWorker::setMultiPv(int n) {
    mpv_ = std::max(1, n);
    setOption("MultiPV", mpv_);
}

void EngineWorker::go(const GoParams& p) {
    if (state_ == State::Searching) {
        // Defer: stop current search and run this go when the engine becomes ready again.
        pendingGo_.params = p;
        pendingGo_.posCmd = posCmd_;
        pendingGo_.valid = true;
        stopRequested_ = true;
        send("stop");
        return;
    }
    if (state_ != State::Ready) return;
    if (!posCmd_.isEmpty()) send(posCmd_);
    QString cmd = "go";
    if (p.infinite) cmd += " infinite";
    if (p.ponder) cmd += " ponder";
    if (p.wtime > 0) cmd += QString(" wtime %1").arg(p.wtime);
    if (p.btime > 0) cmd += QString(" btime %1").arg(p.btime);
    if (p.winc > 0) cmd += QString(" winc %1").arg(p.winc);
    if (p.binc > 0) cmd += QString(" binc %1").arg(p.binc);
    if (p.movestogo > 0) cmd += QString(" movestogo %1").arg(p.movestogo);
    if (p.movetime > 0) cmd += QString(" movetime %1").arg(p.movetime);
    if (p.depth > 0) cmd += QString(" depth %1").arg(p.depth);
    if (p.nodes > 0) cmd += QString(" nodes %1").arg(p.nodes);
    if (!p.searchMoves.isEmpty()) cmd += " searchmoves " + p.searchMoves.join(' ');
    pondering_ = p.ponder;
    stopRequested_ = false;
    state_ = State::Searching;
    send(cmd);
}

void EngineWorker::stop() {
    pendingGo_.valid = false;
    if (state_ == State::Searching) {
        stopRequested_ = true;
        send("stop");
    }
}

void EngineWorker::requestStopKeepResult() {
    if (state_ == State::Searching) send("stop");
}

void EngineWorker::ponderHit() {
    if (state_ == State::Searching && pondering_) {
        pondering_ = false;
        send("ponderhit");
    }
}

void EngineWorker::onStdout() {
    buffer_ += QString::fromUtf8(process_.readAllStandardOutput());
    int idx;
    while ((idx = buffer_.indexOf('\n')) >= 0) {
        QString line = buffer_.left(idx).trimmed();
        buffer_.remove(0, idx + 1);
        if (line.isEmpty()) continue;
        if (logEnabled_ && !line.startsWith("info depth 1 ")) {
            emit logLine("<-- " + line, true);
            if (!line.startsWith("info ")) // keep log smaller; key lines still visible
                qDebug().noquote() << "[uci]" << profile_.name << "<--" << line;
        }
        handleLine(line);
    }
    if (buffer_.size() > 65536) buffer_.clear();
}

void EngineWorker::onStderr() {
    const QString err = QString::fromUtf8(process_.readAllStandardError()).trimmed();
    if (!err.isEmpty() && logEnabled_) emit logLine("<err> " + err, true);
}

void EngineWorker::onFinished(int exitCode, QProcess::ExitStatus status) {
    handshakeTimer_.stop();
    const bool wasSearching = state_ == State::Searching;
    pondering_ = false;
    stopRequested_ = false;
    pendingGo_.valid = false;
    state_ = State::Idle;
    if (quitting_) return;
    QString reason = status == QProcess::CrashExit ? tr("Engine \"%1\" crashed.").arg(profile_.name)
                                                   : tr("Engine \"%1\" exited (code %2).").arg(profile_.name).arg(exitCode);
    if (wasSearching) emit bestMove(QString(), QString());
    emit engineDied(reason);
}

void EngineWorker::handleLine(const QString& line) {
    if (line.startsWith("option name ")) {
        // Remember what the engine advertises so we only send options it knows,
        // and keep type/ranges so the engine manager can show a real editor.
        UciOption opt;
        QString rest = line.mid(12);
        const int typeAt = rest.indexOf(" type ");
        opt.name = (typeAt > 0 ? rest.left(typeAt) : rest).trimmed();
        rest = typeAt > 0 ? rest.mid(typeAt) : QString();   // keep "type ..." for the loop
        const QStringList words = rest.split(' ', Qt::SkipEmptyParts);
        for (int i = 0; i < words.size(); ++i) {
            const QString& w = words[i];
            auto next = [&]() -> QString { return (i + 1 < words.size()) ? words[++i] : QString(); };
            if (w == "type") opt.type = next();
            else if (w == "default") opt.def = next();
            else if (w == "min") opt.min = next().toInt();
            else if (w == "max") opt.max = next().toInt();
            else if (w == "var") opt.vars << next();
        }
        if (!opt.name.isEmpty()) {
            uciOptionNames_.insert(opt.name);
            uciOptions_.push_back(opt);
        }
        return;
    }
    if (line == "uciok") {
        if (state_ == State::Handshake) {
            if (supportsOption("Threads") && profile_.threads > 0)
                setOption("Threads", profile_.threads);
            if (profile_.hashMb > 0) setOption("Hash", profile_.hashMb);
            if (profile_.skill < 20) setOption("Skill Level", profile_.skill);
            if (mpv_ > 1) setOption("MultiPV", mpv_);
            for (auto it = profile_.options.constBegin(); it != profile_.options.constEnd(); ++it) {
                if (!supportsOption(it.key())) continue;   // never send options the engine lacks
                // These have dedicated profile fields below, so sending the raw copy
                // too could contradict the checkbox (for example Ponder).
                const QString& n = it.key();
                if (n == QLatin1String("Threads") || n == QLatin1String("Hash") ||
                    n == QLatin1String("Skill Level") || n == QLatin1String("OwnBook") ||
                    n == QLatin1String("Ponder"))
                    continue;
                setOption(it.key(), it.value());
            }
            // Global Syzygy tablebases path (applies when the engine supports it and
            // the profile has not set its own path).
            if (supportsOption("SyzygyPath") && !profile_.options.contains("SyzygyPath")) {
                const QString tb = QSettings("ArenaGUI", "ArenaGUI").value("syzygyPath").toString().trimmed();
                if (!tb.isEmpty()) setOption("SyzygyPath", tb);
            }
            // The checkbox is authoritative in both directions: an engine whose
            // default is "true" must still get OwnBook=false when it is unchecked.
            if (supportsOption("OwnBook")) setOption("OwnBook", profile_.ownBook);
            if (supportsOption("Ponder")) setOption("Ponder", profile_.ponder);
            sendUciNewGame();
            send("isready");
            state_ = State::Starting;
        }
        return;
    }
    if (line == "readyok") {
        if (state_ == State::Starting || state_ == State::Handshake) {
            handshakeTimer_.stop();
            state_ = State::Ready;
            if (chess960_ && supportsOption("UCI_Chess960"))
                setOption("UCI_Chess960", true);
            emit ready();
        }
        return;
    }
    if (line.startsWith("bestmove")) {
        const QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        const QString mv = parts.size() > 1 ? parts[1] : QString();
        const QString ponder = parts.size() > 3 && parts[2] == "ponder" ? parts[3] : QString();
        const bool wasStopRequested = stopRequested_;
        pondering_ = false;
        stopRequested_ = false;
        state_ = State::Ready;
        if (pendingGo_.valid) {
            const GoParams gp = pendingGo_.params;
            const QString savedPos = pendingGo_.posCmd;
            pendingGo_.valid = false;
            if (!savedPos.isEmpty()) posCmd_ = savedPos;
            // Start the deferred search without emitting the stale bestmove to UI logic.
            go(gp);
            return;
        }
        if (!wasStopRequested) emit bestMove(mv, ponder);
        return;
    }
    if (line.startsWith("info ")) parseInfo(line);
    else if (line.startsWith("id name")) { /* could expose name */ }
}

void EngineWorker::parseInfo(const QString& line) {
    const QStringList tokens = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    EngineInfo ei;
    bool haveScore = false;
    for (int i = 0; i < tokens.size(); ++i) {
        const QString& t = tokens[i];
        auto nextInt = [&](int def) -> int {
            if (i + 1 < tokens.size()) return tokens[++i].toInt();
            return def;
        };
        if (t == "depth") ei.depth = nextInt(0);
        else if (t == "seldepth") ei.seldepth = nextInt(0);
        else if (t == "multipv") ei.multipv = nextInt(1);
        else if (t == "nodes") ei.nodes = tokens.value(++i).toULongLong();
        else if (t == "nps") ei.nps = tokens.value(++i).toULongLong();
        else if (t == "time") ei.timeMs = nextInt(0);
        else if (t == "hashfull") ei.hashfull = nextInt(0);
        else if (t == "score") {
            if (i + 2 < tokens.size()) {
                const QString kind = tokens[++i];
                const int value = tokens[++i].toInt();
                if (kind == "cp") { ei.scoreCp = value; haveScore = true; }
                else if (kind == "mate") { ei.mate = value; ei.hasMate = true; haveScore = true; }
                if (i + 1 < tokens.size() && (tokens[i + 1] == "lowerbound" || tokens[i + 1] == "upperbound")) {
                    ei.lowerBound = tokens[++i] == "lowerbound";
                    ei.upperBound = !ei.lowerBound;
                }
            }
        } else if (t == "pv") {
            for (int j = i + 1; j < tokens.size() && tokens[j] != "multipv"; ++j) {
                const QString& mv = tokens[j];
                if (mv.size() < 4) continue;
                const int fromSq = parseSquare(mv.left(2).toStdString());
                const int toSq = parseSquare(mv.mid(2, 2).toStdString());
                if (fromSq < 0 || toSq < 0) continue;
                int promo = 0;
                if (mv.size() >= 5) {
                    const QChar pc = mv[4].toLower();
                    if (pc == 'q') promo = QUEEN;
                    else if (pc == 'r') promo = ROOK;
                    else if (pc == 'b') promo = BISHOP;
                    else if (pc == 'n') promo = KNIGHT;
                }
                ei.pv.push_back(Move::make(fromSq, toSq, promo));
            }
            break;
        }
    }
    if (haveScore) emit info(ei);
}

} // namespace arena

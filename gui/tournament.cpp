#include "tournament.h"
#include "openings.h"
#include "../engine/book.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>
#include <cmath>

namespace arena {

namespace {

// A tournament name doubles as the PGN/state file name, so remove characters
// Windows does not allow in file names and trailing dots/spaces.
QString fileBaseForName(const QString& name) {
    QString base = name.trimmed();
    base.replace(QRegularExpression(R"([\\/:*?"<>|])"), "_");
    base.replace(QRegularExpression(R"(\s+)"), " ");
    while (base.endsWith(' ') || base.endsWith('.')) base.chop(1);
    if (base.isEmpty()) base = QStringLiteral("tournament");
    return base;
}

// Per-game variance of the score, taking wins/draws/losses into account. Using
// the actual draw rate makes the confidence intervals tighter (and more honest)
// than the binomial p(1-p) estimate.
double scoreVariancePerGame(const Standing& s) {
    if (s.games <= 0) return 0.0;
    const double p = s.score() / s.games;
    const double sum = s.wins * (1.0 - p) * (1.0 - p)
                     + s.draws * (0.5 - p) * (0.5 - p)
                     + s.losses * p * p;
    return sum / s.games;
}

double normalCdf(double z) {
    return 0.5 * (1.0 + std::erf(z / std::sqrt(2.0)));
}

// Walk the finished game from its starting position and keep the deepest
// opening name found. This is more reliable than sampling only during play:
// opening-book moves are applied before the move signal is connected, and a
// book line can leave the ECO table between two named positions.
QString openingNameForGame(const Game* game) {
    if (!game) return QString();
    Position pos;
    if (game->startFen().isEmpty()) pos.setStartPos();
    else if (!pos.setFen(game->startFen().toStdString())) return QString();

    QString name = openings::nameFor(pos);
    const int ply = game->ply();
    for (int i = 0; i < ply; ++i) {
        const Move move = game->moveAt(i);
        if (move.isNull()) break;
        pos.makeMove(move);
        const QString deeper = openings::nameFor(pos);
        if (!deeper.isEmpty()) name = deeper;
    }
    return name;
}

QJsonObject configToJson(const TournamentConfig& c) {
    QJsonObject o;
    o["name"] = c.name;
    QJsonArray ids;
    for (const QString& id : c.engineIds) ids.append(id);
    o["engineIds"] = ids;
    o["format"] = int(c.format);
    o["cycles"] = c.cycles;
    o["swapColors"] = c.swapColors;
    o["tcEnabled"] = c.tc.enabled;
    o["tcBaseMs"] = double(c.tc.baseMs);
    o["tcIncMs"] = double(c.tc.incMs);
    o["resignCp"] = c.resignCp;
    o["resignMoves"] = c.resignMoves;
    o["drawCp"] = c.drawCp;
    o["drawMoves"] = c.drawMoves;
    o["maxMoves"] = c.maxMoves;
    o["useOpeningBook"] = c.useOpeningBook;
    o["bookPlies"] = c.bookPlies;
    o["pgnBookPath"] = c.pgnBookPath;
    o["pgnFile"] = c.pgnFile;
    o["livePgn"] = c.livePgn;
    o["parallelGames"] = c.parallelGames;
    o["multiPv"] = c.multiPv;
    return o;
}

TournamentConfig configFromJson(const QJsonObject& o) {
    TournamentConfig c;
    c.name = o.value("name").toString();
    for (const QJsonValue& v : o.value("engineIds").toArray())
        if (v.isString()) c.engineIds << v.toString();
    c.format = o.value("format").toInt() == int(TournamentFormat::Gauntlet)
                   ? TournamentFormat::Gauntlet
                   : TournamentFormat::RoundRobin;
    c.cycles = std::max(1, o.value("cycles").toInt(1));
    c.swapColors = o.value("swapColors").toBool(true);
    c.tc.enabled = o.value("tcEnabled").toBool(true);
    c.tc.baseMs = qint64(o.value("tcBaseMs").toDouble(180000));
    c.tc.incMs = qint64(o.value("tcIncMs").toDouble(2000));
    c.resignCp = o.value("resignCp").toInt(600);
    c.resignMoves = o.value("resignMoves").toInt(5);
    c.drawCp = o.value("drawCp").toInt(10);
    c.drawMoves = o.value("drawMoves").toInt(8);
    c.maxMoves = o.value("maxMoves").toInt(250);
    c.useOpeningBook = o.value("useOpeningBook").toBool(true);
    c.bookPlies = o.value("bookPlies").toInt(8);
    c.pgnBookPath = o.value("pgnBookPath").toString();
    c.pgnFile = o.value("pgnFile").toString();
    c.livePgn = o.value("livePgn").toBool(true);
    c.parallelGames = std::clamp(o.value("parallelGames").toInt(1), 1, 32);
    c.multiPv = std::max(1, o.value("multiPv").toInt(1));
    return c;
}

} // namespace

double HeadToHead::los() const {
    if (games <= 0) return 0.5;
    const double p = aScore();
    const double var = (aWins * (1.0 - p) * (1.0 - p)
                        + draws * (0.5 - p) * (0.5 - p)
                        + bWins * p * p) / games;
    const double se = std::sqrt(var / games);
    if (se <= 1e-12) return p > 0.5 ? 1.0 : (p < 0.5 ? 0.0 : 0.5);
    return normalCdf((p - 0.5) / se);
}

double performanceMargin95(const Standing& s) {
    if (s.games < 2) return -1.0;
    const double p = s.score() / s.games;
    if (p <= 0.0 || p >= 1.0) return -1.0;
    const double seP = std::sqrt(scoreVariancePerGame(s) / s.games);
    const double margin = 1.96 * (400.0 / std::log(10.0)) * seP / (p * (1.0 - p));
    return margin;
}

double losBetween(const Standing& a, const Standing& b) {
    if (a.games <= 0 || b.games <= 0) return 0.5;
    const double pa = a.score() / a.games;
    const double pb = b.score() / b.games;
    const double se = std::sqrt(scoreVariancePerGame(a) / a.games
                                + scoreVariancePerGame(b) / b.games);
    if (se <= 1e-12) return pa > pb ? 1.0 : (pa < pb ? 0.0 : 0.5);
    return normalCdf((pa - pb) / se);
}

// One tournament game running in its own pair of engine processes. The runner
// keeps several of these alive at once; each game only reports events through
// callbacks, so no global state is shared between parallel games.
class TournamentGame : public QObject {
    // Gives tr() the arena::TournamentGame context without requiring moc for a
    // class that lives in this .cpp file.
    Q_DECLARE_TR_FUNCTIONS(arena::TournamentGame)
public:
    using LogFn = std::function<void(const QString&)>;
    using InfoFn = std::function<void(int, const QString&, const EngineInfo&)>;
    using SearchFn = std::function<void(int, const QString&, const QString&)>;
    using MoveFn = std::function<void(const QString&, Move)>;
    using ClockFn = std::function<void(qint64, qint64)>;
    using FinishFn = std::function<void(GameResult, const QString&, const QString&, const QString&)>;
    using FailFn = std::function<void(const QString&)>;
    using StartedFn = std::function<void()>;

    TournamentGame(const TournamentConfig& config, const Book* book, int pairingIndex, int round,
                   const EngineProfile& white, const EngineProfile& black, QObject* parent)
        : QObject(parent), config_(config), book_(book), pairingIndex_(pairingIndex), round_(round),
          whiteProfile_(white), blackProfile_(black) {
        stallTimer_.setSingleShot(true);
        stallTimer_.setTimerType(Qt::PreciseTimer);
        stallTimer_.setInterval(60000);
        connect(&stallTimer_, &QTimer::timeout, this, [this]() { onStallTimeout(); });
        // A slow engine is asked to stop, then gets a short grace period to
        // deliver its bestmove before the game is forfeited.
        stallGraceTimer_.setSingleShot(true);
        stallGraceTimer_.setTimerType(Qt::PreciseTimer);
        stallGraceTimer_.setInterval(3000);
        connect(&stallGraceTimer_, &QTimer::timeout, this, [this]() { onStallGraceTimeout(); });
    }
    ~TournamentGame() override { stop(); }

    LogFn onLog;
    InfoFn onInfo;
    SearchFn onSearchStarted;
    MoveFn onMoved;
    ClockFn onClocks;
    FinishFn onFinished;
    FailFn onFailed;
    StartedFn onStarted;

    int pairingIndex() const { return pairingIndex_; }
    Game* game() const { return game_; }
    QString whiteName() const { return whiteProfile_.name; }
    QString blackName() const { return blackProfile_.name; }
    QString whiteId() const { return whiteProfile_.id; }
    QString blackId() const { return blackProfile_.id; }
    QString opening() const { return currentOpening_; }
    bool isRunning() const { return running_; }

    void start() {
        if (running_ || game_) return;
        game_ = new Game(this);
        TimeControl tc = config_.tc;
        tc.enabled = tc.enabled && tc.baseMs > 0;
        game_->setTimeControl(tc);
        GameTags tags;
        tags.white = whiteProfile_.name;
        tags.black = blackProfile_.name;
        tags.event = config_.name.trimmed().isEmpty() ? QStringLiteral("ArenaGUI Tournament") : config_.name;
        tags.round = QString::number(round_);
        game_->newGame(QString(), tags);
        game_->setMode(GameMode::EngineVsEngine);
        game_->setTags(tags);

        if (config_.useOpeningBook && config_.bookPlies > 0) {
            for (int i = 0; i < config_.bookPlies; ++i) {
                Move bm;
                if (config_.polyglotBook && config_.polyglotBook->isLoaded()) {
                    auto pm = config_.polyglotBook->findBestMoveForFen(game_->fen().toStdString());
                    if (pm.has_value()) {
                        Move cm = game_->position().parseUci(pm->toUci());
                        if (!cm.isNull()) bm = cm;
                    }
                }
                if (bm.isNull() && config_.pgnBook && !config_.pgnBook->isEmpty())
                    bm = config_.pgnBook->probe(game_->position(), rng_);
                if (bm.isNull() && book_) bm = book_->probe(game_->position(), rng_);
                if (bm.isNull()) break;
                if (!game_->play(bm)) break;
                captureOpening();
            }
        }
        captureOpening();

        connect(game_, &Game::moved, this, [this](int, Move lastMove, const QString&) {
            if (!running_ || !game_ || stopped_) return;
            if (onMoved) onMoved(game_->fen(), lastMove);
            ++lastMoveCount_;
            // Keep the most specific opening name seen during the first moves.
            if (game_->ply() <= 24) captureOpening();

            if (haveMoveEval_ && !game_->finished()) {
                haveMoveEval_ = false;
                if (lastSignedCp_ >= config_.resignCp) {
                    if (resignSide_ != WHITE) { resignSide_ = WHITE; resignStreak_ = 0; }
                    ++resignStreak_; drawStreak_ = 0;
                    if (resignStreak_ >= config_.resignMoves) {
                        finishCurrentGame(GameResult::WhiteWin, tr("Adjudicated: resign"));
                        return;
                    }
                } else if (lastSignedCp_ <= -config_.resignCp) {
                    if (resignSide_ != BLACK) { resignSide_ = BLACK; resignStreak_ = 0; }
                    ++resignStreak_; drawStreak_ = 0;
                    if (resignStreak_ >= config_.resignMoves) {
                        finishCurrentGame(GameResult::BlackWin, tr("Adjudicated: resign"));
                        return;
                    }
                } else if (std::abs(lastSignedCp_) <= config_.drawCp) {
                    ++drawStreak_; resignStreak_ = 0; resignSide_ = -1;
                    if (drawStreak_ >= config_.drawMoves && lastMoveCount_ > 40) {
                        finishCurrentGame(GameResult::Draw, tr("Adjudicated: draw"));
                        return;
                    }
                } else {
                    resignStreak_ = 0; drawStreak_ = 0; resignSide_ = -1;
                }
            } else {
                haveMoveEval_ = false;
            }

            if (lastMoveCount_ > config_.maxMoves) {
                finishCurrentGame(GameResult::Draw, tr("Move limit reached"));
                return;
            }
            if (game_->finished()) return;
            scheduleMove(game_->position().stm);
        });
        connect(game_, &Game::flagFell, this, [this](int color) {
            if (!game_ || !running_ || game_->finished()) return;
            if (color == WHITE) finishCurrentGame(GameResult::BlackWin, tr("White lost on time"));
            else finishCurrentGame(GameResult::WhiteWin, tr("Black lost on time"));
        });
        connect(game_, &Game::gameEnded, this, [this](GameResult r, const QString& reason) {
            if (game_) finishCurrentGame(r, reason);
        });
        connect(game_, &Game::clockChanged, this, [this](int, qint64) {
            if (game_ && onClocks) onClocks(game_->remainingMs(WHITE), game_->remainingMs(BLACK));
        });

        white_ = new EngineWorker(whiteProfile_, this);
        black_ = new EngineWorker(blackProfile_, this);
        white_->setLogging(true);
        black_->setLogging(true);

        auto hook = [this](EngineWorker* w, int side) {
            connect(w, &EngineWorker::logLine, this, [this](const QString& t, bool) {
                if (onLog) onLog(t);
            });
            connect(w, &EngineWorker::info, this, [this, w, side](const EngineInfo& info) {
                if (!game_ || game_->finished() || !running_) return;
                // Any info line proves the engine is alive; keep the stall
                // watchdog from firing while it is genuinely thinking.
                if (!stallGrace_ && side == pendingSide_ && stallTimer_.isActive())
                    stallTimer_.start();
                if (onInfo) onInfo(side, w->name(), info);
                if (info.multipv != 1 || info.pv.isEmpty()) return;
                int cp = 0;
                if (info.hasMate) cp = info.mate > 0 ? 20000 - info.mate * 10 : -20000 - info.mate * 10;
                else cp = info.scoreCp;
                cp = std::clamp(cp, -20000, 20000);
                lastSignedCp_ = side == WHITE ? cp : -cp;
                haveMoveEval_ = true;
            });
            connect(w, &EngineWorker::bestMove, this, [this, side](const QString& mv, const QString& ponder) {
                onBestMove(side, mv, ponder);
            });
            connect(w, &EngineWorker::engineDied, this, [this, side](const QString& reason) {
                onEngineDied(side, reason);
            });
        };
        hook(white_, WHITE);
        hook(black_, BLACK);

        QString err;
        if (!white_->start(&err) || !black_->start(&err)) {
            stopped_ = true;
            if (onFailed) onFailed(tr("Engine start failed: %1").arg(err));
            return;
        }

        running_ = true;
        lastMoveCount_ = 0;
        lastSignedCp_ = 0;
        resignStreak_ = drawStreak_ = 0;
        resignSide_ = -1;
        haveMoveEval_ = false;
        if (onStarted) onStarted();
        QTimer::singleShot(5, this, [this]() {
            if (game_ && running_ && !game_->finished()) scheduleMove(WHITE);
        });
    }

    // Abandon the game without reporting a result. Used when the tournament is
    // stopped; the pairing is replayed when the tournament is resumed.
    void stop() {
        stopped_ = true;
        running_ = false;
        pendingSide_ = -1;
        stallTimer_.stop();
        stallGraceTimer_.stop();
        if (white_) { white_->stop(); white_->quitGracefully(); }
        if (black_) { black_->stop(); black_->quitGracefully(); }
    }

private:
    void captureOpening() {
        if (!game_) return;
        const QString name = openings::nameFor(game_->position());
        if (!name.isEmpty()) currentOpening_ = name;
    }

    void scheduleMove(int side) {
        if (!game_ || game_->finished() || !running_ || stopped_) return;
        EngineWorker* w = side == WHITE ? white_ : black_;
        if (!w) return;
        pendingSide_ = side;
        if (!w->isReady()) {
            QTimer::singleShot(20, this, [this, side]() { scheduleMove(side); });
            return;
        }
        GoParams p;
        qint64 whiteMs = game_->remainingMs(WHITE);
        qint64 blackMs = game_->remainingMs(BLACK);
        p.wtime = int(std::max<qint64>(1, whiteMs));
        p.btime = int(std::max<qint64>(1, blackMs));
        p.winc = int(game_->timeControl().incMs);
        p.binc = int(game_->timeControl().incMs);
        if (!game_->timeControl().enabled) p.movetime = 3000;
        // Allow a slow engine to use up to a quarter of its own clock (plus
        // 5 s), but never watch it for less than a minute: fast, clock-aware
        // engines can legitimately think for tens of seconds near the end.
        const qint64 ownMs = side == WHITE ? whiteMs : blackMs;
        stallTimer_.setInterval(int(std::clamp<qint64>(ownMs / 4 + 5000, 60000, 600000)));
        stallGraceTimer_.stop();
        stallGrace_ = false;
        if (onSearchStarted) onSearchStarted(side, w->name(), game_->fen());
        // The worker replays the command set by setPosition() on every go(), so
        // it has to be refreshed for each move - otherwise the engine keeps
        // searching the previous position and answers with an illegal move.
        w->setChess960(game_->position().isChess960());
        w->setPosition(QString::fromStdString(game_->position().fen()), QString());
        w->go(p);
        stallTimer_.start();
    }

    void onBestMove(int side, const QString& move, const QString& ponder) {
        Q_UNUSED(ponder);
        if (!game_ || game_->finished() || !running_ || stopped_) return;
        if (side != pendingSide_) return;
        pendingSide_ = -1;
        stallTimer_.stop();
        stallGraceTimer_.stop();
        stallGrace_ = false;
        if (move.isEmpty() || move == "0000" || move == "(none)") {
            // engine gave nothing: treat as loss if it has no legal move
            if (!game_->position().anyLegalMove()) return; // gameEnded handles it
            finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin,
                              tr("Engine returned no move"));
            return;
        }
        Move m = game_->position().parseUci(move.toStdString());
        if (m.isNull() || !game_->play(m)) {
            MoveList list;
            list.reserve(256);
            game_->position().genMoves(list);
            for (Move cand : list) {
                if (game_->position().isLegal(cand) && game_->play(cand)) return;
            }
            finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin,
                              tr("Illegal move from engine"));
        }
    }

    void onEngineDied(int side, const QString& reason) {
        if (!running_ || !game_ || game_->finished() || stopped_) return;
        if (onLog) onLog(reason);
        finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin,
                          tr("Engine failure"));
    }

    void onStallTimeout() {
        if (!running_ || !game_ || game_->finished() || pendingSide_ < 0 || stallGrace_ || stopped_) return;
        const int side = pendingSide_;
        EngineWorker* w = side == WHITE ? white_ : black_;
        if (onLog) onLog(tr("Engine %1 is still thinking; asking it to finish the move.")
                             .arg(side == WHITE ? whiteProfile_.name : blackProfile_.name));
        qDebug().noquote() << "[tour] stall watchdog:" << (side == WHITE ? whiteProfile_.name : blackProfile_.name)
                           << "searching =" << (w && w->isSearching()) << "- sending stop, grace 3000 ms";
        if (w) w->requestStopKeepResult();
        stallGrace_ = true;
        stallGraceTimer_.start();
    }

    void onStallGraceTimeout() {
        if (!running_ || !game_ || game_->finished() || pendingSide_ < 0 || stopped_) return;
        const int side = pendingSide_;
        pendingSide_ = -1;
        stallGrace_ = false;
        qDebug().noquote() << "[tour] stall confirmed:" << (side == WHITE ? whiteProfile_.name : blackProfile_.name)
                           << "did not deliver a bestmove after stop";
        finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin,
                          tr("Engine did not answer (stall)"));
    }

    void finishCurrentGame(GameResult result, const QString& reason) {
        if (!game_ || finishing_ || stopped_) return;
        finishing_ = true;
        running_ = false;
        pendingSide_ = -1;
        stallTimer_.stop();
        stallGraceTimer_.stop();
        GameResult finalResult = game_->finished() ? game_->result() : result;
        if (!game_->finished()) game_->forceResult(finalResult, reason);
        game_->stopClock();
        const QString pgn = game_->pgn();
        const QString openingName = openingNameForGame(game_);
        if (white_) { white_->stop(); white_->quitGracefully(); }
        if (black_) { black_->stop(); black_->quitGracefully(); }
        if (onFinished) onFinished(finalResult, reason, pgn, openingName);
    }

    TournamentConfig config_;
    const Book* book_ = nullptr;
    int pairingIndex_ = -1;
    int round_ = 1;
    EngineProfile whiteProfile_, blackProfile_;
    Game* game_ = nullptr;
    EngineWorker* white_ = nullptr;
    EngineWorker* black_ = nullptr;
    QTimer stallTimer_;
    QTimer stallGraceTimer_;
    bool stallGrace_ = false;
    bool running_ = false;
    bool finishing_ = false;
    bool stopped_ = false;
    int resignStreak_ = 0, drawStreak_ = 0;
    int resignSide_ = -1;
    int lastSignedCp_ = 0;
    bool haveMoveEval_ = false;
    int lastMoveCount_ = 0;
    int pendingSide_ = -1;
    QString currentOpening_;
    std::mt19937 rng_{std::random_device{}()};
};

TournamentRunner::TournamentRunner(const TournamentConfig& config, EngineRegistry* registry, QObject* parent)
    : QObject(parent), config_(config), registry_(registry) {
    livePgnPath_ = config_.livePgn ? livePgnPathFor(config_.pgnFile) : QString();
    for (const QString& id : config_.engineIds) {
        if (EngineProfile* p = registry_->find(id)) {
            Standing s;
            s.engineId = p->id;
            s.name = p->name;
            standings_.push_back(s);
        }
    }
    sortStandings();
}

TournamentRunner::~TournamentRunner() {
    // A runner that is deleted mid-tournament (window closed, app quit) still
    // leaves a save behind. stop() has normally saved already; saving again is
    // harmless and keeps the state current.
    if (running_) {
        running_ = false;
        if (!pairings_.isEmpty() && completedCount_ < pairings_.size()) saveState();
    }
    for (TournamentGame* g : active_) {
        g->stop();
        g->deleteLater();
    }
    active_.clear();
    featured_ = nullptr;
}

Standing& TournamentRunner::standingFor(const QString& id) {
    for (auto& s : standings_) if (s.engineId == id) return s;
    static Standing dummy;
    return dummy;
}

void TournamentRunner::sortStandings() {
    std::sort(standings_.begin(), standings_.end(), [](const Standing& a, const Standing& b) {
        if (a.score() != b.score()) return a.score() > b.score();
        if (a.wins != b.wins) return a.wins > b.wins;
        const double ap = a.performance(), bp = b.performance();
        if (ap != bp) return ap > bp;
        return a.name.localeAwareCompare(b.name) < 0;
    });
}

QVector<HeadToHead> TournamentRunner::headToHead() const {
    QVector<HeadToHead> rows;
    for (int i = 0; i < standings_.size(); ++i) {
        for (int j = i + 1; j < standings_.size(); ++j) {
            HeadToHead row;
            row.aId = standings_[i].engineId;
            row.bId = standings_[j].engineId;
            for (const GameRecord& r : results_) {
                if (r.whiteId == row.aId && r.blackId == row.bId) {
                    ++row.games;
                    if (r.result > 0) ++row.aWins;
                    else if (r.result < 0) ++row.bWins;
                    else ++row.draws;
                } else if (r.whiteId == row.bId && r.blackId == row.aId) {
                    ++row.games;
                    if (r.result < 0) ++row.aWins;
                    else if (r.result > 0) ++row.bWins;
                    else ++row.draws;
                }
            }
            rows.push_back(row);
        }
    }
    return rows;
}

QVector<OpeningStat> TournamentRunner::openingStats() const {
    QMap<QString, OpeningStat> grouped;
    for (const GameRecord& r : results_) {
        const QString name = r.opening.trimmed().isEmpty() ? tr("Unknown opening") : r.opening;
        OpeningStat& s = grouped[name];
        s.name = name;
        ++s.games;
        if (r.result > 0) ++s.whiteWins;
        else if (r.result < 0) ++s.blackWins;
        else ++s.draws;
    }
    QVector<OpeningStat> rows;
    rows.reserve(grouped.size());
    for (auto it = grouped.cbegin(); it != grouped.cend(); ++it) rows.push_back(it.value());
    std::sort(rows.begin(), rows.end(), [](const OpeningStat& a, const OpeningStat& b) {
        if (a.games != b.games) return a.games > b.games;
        return a.name.localeAwareCompare(b.name) < 0;
    });
    return rows;
}

double TournamentRunner::losVsLeader(const Standing& s) const {
    if (standings_.isEmpty()) return 0.5;
    const Standing& leader = standings_.front();
    if (leader.engineId == s.engineId) return 0.5;
    return losBetween(s, leader);
}

void TournamentRunner::rebuildResultsFromPgn() {
    if (config_.pgnFile.trimmed().isEmpty() || !QFile::exists(config_.pgnFile)) return;
    std::vector<PgnGameInfo> games;
    if (!PgnBook::listGames(config_.pgnFile, games)) return;

    QHash<QString, QString> idByName;
    for (const Standing& s : standings_) idByName.insert(s.name, s.engineId);

    const int limit = std::min<int>(completedCount_, int(games.size()));
    for (int i = 0; i < limit; ++i) {
        const PgnGameInfo& info = games[size_t(i)];
        GameRecord record;
        record.pairingIndex = i;
        record.whiteId = idByName.value(info.white);
        record.blackId = idByName.value(info.black);
        if (record.whiteId.isEmpty() || record.blackId.isEmpty()) continue;
        if (info.result == "1-0") record.result = 1;
        else if (info.result == "0-1") record.result = -1;
        else record.result = 0;

        Game game;
        QString error;
        // Older PGNs may contain an ambiguous SAN move. loadPgn() stops at the
        // first bad token, but the moves before it are still usable for the
        // opening name and the result tag is already known.
        game.loadPgn(info.fullText, &error);
        record.opening = openingNameForGame(&game);
        results_.push_back(record);
    }
}

// Older saves stored the game result but not the opening. The tournament PGN
// is written in the same completion order as results_, so missing names can be
// recovered without changing the saved standings.
void TournamentRunner::fillOpeningsFromPgn() {
    if (config_.pgnFile.trimmed().isEmpty() || !QFile::exists(config_.pgnFile)) return;
    std::vector<PgnGameInfo> games;
    if (!PgnBook::listGames(config_.pgnFile, games)) return;

    const int limit = std::min<int>(results_.size(), int(games.size()));
    for (int i = 0; i < limit; ++i) {
        if (!results_[i].opening.trimmed().isEmpty()) continue;
        Game game;
        QString error;
        // Keep whatever could be parsed from a legacy PGN; an ambiguous SAN
        // move late in the game must not discard an opening recognised earlier.
        game.loadPgn(games[size_t(i)].fullText, &error);
        results_[i].opening = openingNameForGame(&game);
    }
}

void TournamentRunner::buildPairings() {
    pairings_.clear();
    const QVector<QString> ids = config_.engineIds;

    // Collect one match per opponent pairing and shuffle only those. Expanding
    // the colour-reversed game directly afterwards guarantees that consecutive
    // games always swap colours. Shuffling the full list (both colours mixed)
    // let a tournament start with several games where the same engine had White.
    QVector<Pairing> matches;
    for (int cycle = 0; cycle < std::max(1, config_.cycles); ++cycle) {
        if (config_.format == TournamentFormat::Gauntlet) {
            const QString anchor = ids.front();
            for (int i = 1; i < ids.size(); ++i) matches.push_back({anchor, ids[i]});
        } else {
            for (int i = 0; i < ids.size(); ++i) {
                for (int j = i + 1; j < ids.size(); ++j) matches.push_back({ids[i], ids[j]});
            }
        }
    }
    std::shuffle(matches.begin(), matches.end(), rng_);

    for (const Pairing& m : matches) {
        pairings_.push_back({m.whiteId, m.blackId});
        if (config_.swapColors) pairings_.push_back({m.blackId, m.whiteId});
    }
}

void TournamentRunner::start() {
    if (running_) return;
    if (!resumed_) {
        results_.clear();
        buildPairings();
        completed_.fill(false, pairings_.size());
        completedCount_ = 0;
    }
    resumed_ = false;
    if (completed_.size() != pairings_.size()) completed_.resize(pairings_.size());
    if (pairings_.isEmpty()) {
        emit logMessage(tr("Nothing to play: add at least two engines."));
        return;
    }
    running_ = true;
    const int parallel = std::clamp(config_.parallelGames, 1, 32);
    if (completedCount_ > 0)
        emit logMessage(tr("Tournament resumed: %1 of %2 games already played.")
                            .arg(completedCount_).arg(pairings_.size()));
    else
        emit logMessage(tr("Tournament started: %1 games%2.")
                            .arg(pairings_.size())
                            .arg(parallel > 1 ? tr(", %1 at a time").arg(parallel) : QString()));
    // Write the save immediately so even a crash during the first game can be
    // resumed (unfinished games are replayed).
    saveState();
    launchGames();
    maybeFinish();
}

void TournamentRunner::resumeFromSave(const TournamentSave& save) {
    config_ = save.config;
    livePgnPath_ = config_.livePgn ? livePgnPathFor(config_.pgnFile) : QString();
    pairings_ = save.pairings;
    standings_ = save.standings;
    results_ = save.results;
    resumed_ = !pairings_.isEmpty();

    const int legacyDone = std::clamp(save.gameIndex, 0, int(pairings_.size()));
    completed_.fill(false, pairings_.size());
    completedCount_ = 0;

    bool anyIndex = false;
    for (const GameRecord& r : results_) {
        if (r.pairingIndex >= 0) { anyIndex = true; break; }
    }
    if (!anyIndex) {
        // Saves from before parallel play: the first gameIndex pairings were
        // completed in order, and results were appended in that same order.
        completedCount_ = legacyDone;
        for (int i = 0; i < completedCount_; ++i) completed_[i] = true;
        for (int i = 0; i < results_.size() && i < completedCount_; ++i)
            results_[i].pairingIndex = i;
    } else {
        for (GameRecord& r : results_) {
            int idx = r.pairingIndex;
            if (idx < 0 || idx >= pairings_.size() || completed_[idx]) {
                idx = -1;
                for (int i = 0; i < pairings_.size(); ++i) {
                    if (completed_[i]) continue;
                    if (pairings_[i].whiteId == r.whiteId && pairings_[i].blackId == r.blackId) {
                        idx = i;
                        break;
                    }
                }
            }
            if (idx >= 0 && !completed_[idx]) {
                completed_[idx] = true;
                ++completedCount_;
                r.pairingIndex = idx;
            }
        }
    }

    // Make sure every participant still has a standings row, even if the save
    // predates an engine or an entry was lost.
    for (const QString& id : config_.engineIds) {
        bool found = false;
        for (const Standing& s : standings_) {
            if (s.engineId == id) { found = true; break; }
        }
        if (found) continue;
        Standing s;
        if (EngineProfile* p = registry_->find(id)) {
            s.engineId = p->id;
            s.name = p->name;
        } else {
            s.engineId = id;
            s.name = id;
        }
        standings_.push_back(s);
    }
    sortStandings();

    // Saves written before the statistics feature have no per-game records.
    // Recover them from the tournament PGN so head-to-head/opening tables are
    // complete instead of starting from the resume point.
    if (results_.isEmpty() && completedCount_ > 0) {
        rebuildResultsFromPgn();
        for (int i = 0; i < results_.size(); ++i) results_[i].pairingIndex = i;
    }
    if (completedCount_ > 0) fillOpeningsFromPgn();
}

void TournamentRunner::stop() {
    if (!running_ && active_.isEmpty()) return;
    running_ = false;
    featured_ = nullptr;
    for (TournamentGame* game : active_) {
        game->stop();
        game->deleteLater();
    }
    active_.clear();
    // Unfinished games were not written to the PGN, results or standings, so
    // the save keeps them unplayed and resuming replays them.
    if (!pairings_.isEmpty()) {
        if (completedCount_ >= pairings_.size()) removeStateFile();
        else saveState();
    }
    emit logMessage(tr("Tournament stopped."));
    emit finished();
}

Game* TournamentRunner::currentGame() const {
    return featured_ ? featured_->game() : nullptr;
}

int TournamentRunner::nextUncompletedPairing() const {
    for (int i = 0; i < pairings_.size(); ++i) {
        if (i < completed_.size() && completed_[i]) continue;
        bool inFlight = false;
        for (TournamentGame* game : active_) {
            if (game->pairingIndex() == i) { inFlight = true; break; }
        }
        if (!inFlight) return i;
    }
    return -1;
}

void TournamentRunner::launchGames() {
    if (!running_) return;
    const int parallel = std::clamp(config_.parallelGames, 1, 32);
    while (running_ && active_.size() < parallel) {
        const int idx = nextUncompletedPairing();
        if (idx < 0) break;
        const Pairing& pair = pairings_[idx];
        EngineProfile* wp = registry_->find(pair.whiteId);
        EngineProfile* bp = registry_->find(pair.blackId);
        if (!wp || !bp) {
            emit logMessage(tr("Engine missing, skipping game %1.").arg(idx + 1));
            if (!completed_[idx]) {
                completed_[idx] = true;
                ++completedCount_;
            }
            emit progress(completedCount_, pairings_.size());
            continue;
        }

        const int gamesPerCycle = std::max(1, int(pairings_.size()) / std::max(1, config_.cycles));
        const int round = std::min(std::max(1, config_.cycles), idx / gamesPerCycle + 1);
        auto* game = new TournamentGame(config_, &book_, idx, round, *wp, *bp, this);
        game->onLog = [this](const QString& text) { emit logMessage(text); };
        game->onInfo = [this, game](int side, const QString& name, const EngineInfo& info) {
            if (game != featured_) return;
            emit engineThinking(side, name, info);
        };
        game->onSearchStarted = [this, game](int side, const QString& name, const QString& fen) {
            if (game != featured_) return;
            emit engineSearchStarted(side, name, fen);
        };
        game->onMoved = [this, game](const QString& fen, Move lastMove) {
            if (!running_ || game != featured_ || !game->game()) return;
            emit gamePositionChanged(fen, lastMove);
            writeLivePgnText(game->game()->pgn());
        };
        game->onClocks = [this, game](qint64 whiteMs, qint64 blackMs) {
            if (game != featured_) return;
            emit gameClocks(whiteMs, blackMs);
        };
        game->onFinished = [this, game](GameResult result, const QString& reason,
                                        const QString& pgn, const QString& opening) {
            onGameFinished(game, result, reason, pgn, opening);
        };
        game->onFailed = [this, game](const QString& reason) {
            onGameFailed(game, reason);
        };
        game->onStarted = [this, game]() {
            if (!running_) return;
            if (!featured_) setFeatured(game);
        };
        active_.push_back(game);
        game->start();
    }
    if (active_.isEmpty()) maybeFinish();
}

void TournamentRunner::setFeatured(TournamentGame* game) {
    if (featured_ == game) return;
    featured_ = game;
    if (!game) return;
    currentWhiteName_ = game->whiteName();
    currentBlackName_ = game->blackName();
    emit gameStarted(game->pairingIndex() + 1, currentWhiteName_, currentBlackName_);
    if (Game* activeGame = game->game()) {
        emit gamePositionChanged(activeGame->fen(), Move());
        emit gameClocks(activeGame->remainingMs(WHITE), activeGame->remainingMs(BLACK));
        writeLivePgnText(activeGame->pgn());
    }
}

void TournamentRunner::dropGame(TournamentGame* game) {
    active_.removeAll(game);
    if (featured_ == game) featured_ = nullptr;
    game->stop();
    game->deleteLater();
}

void TournamentRunner::onGameFinished(TournamentGame* game, GameResult result,
                                      const QString& reason, const QString& pgn,
                                      const QString& opening) {
    if (!running_) return;
    const int idx = game->pairingIndex();
    if (idx < 0 || idx >= pairings_.size()) {
        dropGame(game);
        return;
    }

    GameRecord record;
    record.whiteId = game->whiteId();
    record.blackId = game->blackId();
    record.result = result == GameResult::WhiteWin ? 1
                  : result == GameResult::BlackWin ? -1 : 0;
    record.opening = opening;
    record.pairingIndex = idx;
    results_.push_back(record);

    Standing& white = standingFor(record.whiteId);
    Standing& black = standingFor(record.blackId);
    white.games++;
    black.games++;
    if (result == GameResult::WhiteWin) { white.wins++; black.losses++; }
    else if (result == GameResult::BlackWin) { black.wins++; white.losses++; }
    else { white.draws++; black.draws++; }

    if (idx < completed_.size() && !completed_[idx]) {
        completed_[idx] = true;
        ++completedCount_;
    }
    sortStandings();

    writePgn(pgn);
    if (game == featured_) {
        writeLivePgnText(pgn);
        featured_ = nullptr;
    }

    const QString text = result == GameResult::WhiteWin ? "1-0"
                       : result == GameResult::BlackWin ? "0-1" : "1/2-1/2";
    lastSummary_ = QString("%1 vs %2 %3 (%4)")
                       .arg(game->whiteName(), game->blackName(), text, reason);
    qDebug().noquote() << "[tour] game" << (idx + 1) << "finished:" << text << "-" << reason;
    emit logMessage(tr("Game %1 finished: %2 (%3)").arg(idx + 1).arg(text, reason));
    emit gameFinished(idx + 1, pgn, lastSummary_);
    emit standingsChanged();
    emit progress(completedCount_, pairings_.size());

    dropGame(game);

    // The board and the live PGN always follow one active game. When the
    // featured game ends, pick another one that is already running.
    if (!featured_) {
        for (TournamentGame* other : active_) {
            if (other->isRunning()) { setFeatured(other); break; }
        }
    }

    if (completedCount_ >= pairings_.size() && active_.isEmpty()) removeStateFile();
    else saveState();

    // Give the finished engine processes a moment to exit before filling the
    // freed slot with the next pairing.
    QTimer::singleShot(120, this, [this]() {
        if (!running_) return;
        launchGames();
        maybeFinish();
    });
}

void TournamentRunner::onGameFailed(TournamentGame* game, const QString& reason) {
    const int idx = game->pairingIndex();
    if (running_) {
        emit logMessage(tr("Game %1 could not start: %2").arg(idx + 1).arg(reason));
        if (idx >= 0 && idx < completed_.size() && !completed_[idx]) {
            completed_[idx] = true;
            ++completedCount_;
        }
    }
    dropGame(game);
    emit progress(completedCount_, pairings_.size());
    if (!running_) return;
    if (completedCount_ >= pairings_.size()) removeStateFile();
    else saveState();
    QTimer::singleShot(0, this, [this]() {
        if (!running_) return;
        launchGames();
        maybeFinish();
    });
}

void TournamentRunner::maybeFinish() {
    if (!running_) return;
    if (completedCount_ < pairings_.size() || !active_.isEmpty()) return;
    running_ = false;
    removeStateFile();
    emit logMessage(tr("Tournament finished."));
    emit standingsChanged();
    emit finished();
}

QString TournamentRunner::tournamentsDir() {
    // Documents/ArenaGUI/Tournaments is easy to find and survives reinstalling
    // the portable package. Fall back to the app config directory for systems
    // without a Documents folder.
    QString base = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (base.isEmpty()) base = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (base.isEmpty()) base = QDir::homePath();
    const QString dir = QDir(base).filePath(QStringLiteral("ArenaGUI/Tournaments"));
    QDir().mkpath(dir);
    return dir;
}

QString TournamentRunner::stateFilePath(const QString& name) {
    return QDir(tournamentsDir()).filePath(fileBaseForName(name) + ".json");
}

QString TournamentRunner::defaultPgnPath(const QString& name) {
    return QDir(tournamentsDir()).filePath(fileBaseForName(name) + ".pgn");
}

QString TournamentRunner::livePgnPathFor(const QString& pgnFile) {
    const QString path = pgnFile.trimmed();
    if (path.isEmpty()) return QString();
    const QFileInfo info(path);
    return QDir(info.absolutePath()).filePath(info.completeBaseName() + QStringLiteral("-live.pgn"));
}

QStringList TournamentRunner::savedTournamentNames() {
    QStringList names;
    const QDir dir(tournamentsDir());
    const QFileInfoList files = dir.entryInfoList({"*.json"}, QDir::Files, QDir::Time);
    for (const QFileInfo& fi : files) {
        QFile f(fi.absoluteFilePath());
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject()) continue;
        const QString name = doc.object().value("name").toString().trimmed();
        if (!name.isEmpty()) names << name;
    }
    names.removeDuplicates();
    names.sort(Qt::CaseInsensitive);
    return names;
}

bool TournamentRunner::loadSavedTournament(const QString& name, TournamentSave* save, QString* error) {
    if (!save) return false;
    const QString path = stateFilePath(name);
    QFile f(path);
    if (!f.exists()) {
        if (error) *error = tr("No saved tournament named \"%1\".").arg(name);
        return false;
    }
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = tr("Could not read the saved tournament: %1").arg(f.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) *error = tr("The saved tournament file is damaged: %1").arg(parseError.errorString());
        return false;
    }
    const QJsonObject root = doc.object();
    save->config = configFromJson(root.value("config").toObject());
    const QString storedName = root.value("name").toString().trimmed();
    if (!storedName.isEmpty()) save->config.name = storedName;
    if (save->config.name.trimmed().isEmpty()) save->config.name = name;

    save->pairings.clear();
    for (const QJsonValue& v : root.value("pairings").toArray()) {
        const QJsonObject o = v.toObject();
        Pairing p;
        p.whiteId = o.value("white").toString();
        p.blackId = o.value("black").toString();
        if (!p.whiteId.isEmpty() && !p.blackId.isEmpty()) save->pairings.push_back(p);
    }
    if (save->pairings.isEmpty()) {
        if (error) *error = tr("The saved tournament has no pairings.");
        return false;
    }

    save->standings.clear();
    for (const QJsonValue& v : root.value("standings").toArray()) {
        const QJsonObject o = v.toObject();
        Standing s;
        s.engineId = o.value("engineId").toString();
        s.name = o.value("name").toString();
        s.games = o.value("games").toInt();
        s.wins = o.value("wins").toInt();
        s.draws = o.value("draws").toInt();
        s.losses = o.value("losses").toInt();
        if (!s.engineId.isEmpty()) save->standings.push_back(s);
    }

    save->results.clear();
    for (const QJsonValue& v : root.value("results").toArray()) {
        const QJsonObject o = v.toObject();
        GameRecord r;
        r.whiteId = o.value("white").toString();
        r.blackId = o.value("black").toString();
        r.result = std::clamp(o.value("result").toInt(), -1, 1);
        r.opening = o.value("opening").toString();
        r.pairingIndex = o.value("index").toInt(-1);
        if (!r.whiteId.isEmpty() && !r.blackId.isEmpty()) save->results.push_back(r);
    }

    save->gameIndex = std::clamp(root.value("gameIndex").toInt(), 0, int(save->pairings.size()));
    return true;
}

bool TournamentRunner::deleteSavedTournament(const QString& name) {
    const QString path = stateFilePath(name);
    return !QFile::exists(path) || QFile::remove(path);
}

bool TournamentRunner::saveState() const {
    if (config_.name.trimmed().isEmpty() || pairings_.isEmpty()) return false;

    QJsonObject root;
    root["version"] = 1;
    root["name"] = config_.name;
    root["savedAt"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    root["config"] = configToJson(config_);

    QJsonArray pairings;
    for (const Pairing& p : pairings_) {
        QJsonObject o;
        o["white"] = p.whiteId;
        o["black"] = p.blackId;
        pairings.append(o);
    }
    root["pairings"] = pairings;

    QJsonArray standings;
    for (const Standing& s : standings_) {
        QJsonObject o;
        o["engineId"] = s.engineId;
        o["name"] = s.name;
        o["games"] = s.games;
        o["wins"] = s.wins;
        o["draws"] = s.draws;
        o["losses"] = s.losses;
        standings.append(o);
    }
    root["standings"] = standings;

    QJsonArray results;
    for (const GameRecord& r : results_) {
        QJsonObject o;
        o["white"] = r.whiteId;
        o["black"] = r.blackId;
        o["result"] = r.result;
        o["opening"] = r.opening;
        o["index"] = r.pairingIndex;
        results.append(o);
    }
    root["results"] = results;
    root["gameIndex"] = completedCount_;

    // QSaveFile writes to a temporary file and renames atomically, so a crash
    // while saving cannot leave a half-written tournament behind.
    QSaveFile f(stateFilePath(config_.name));
    if (!f.open(QIODevice::WriteOnly)) {
        qWarning().noquote() << "[tour] could not open state file:" << f.errorString();
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!f.commit()) {
        qWarning().noquote() << "[tour] could not save state:" << f.errorString();
        return false;
    }
    return true;
}

void TournamentRunner::removeStateFile() const {
    if (config_.name.trimmed().isEmpty()) return;
    const QString path = stateFilePath(config_.name);
    if (QFile::exists(path)) QFile::remove(path);
}

void TournamentRunner::writePgn(const QString& pgn) {
    if (config_.pgnFile.isEmpty()) return;
    QFile f(config_.pgnFile);
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        f.write(pgn.toUtf8());
        f.write("\n\n");
    }
}

void TournamentRunner::writeLivePgnText(const QString& pgn) {
    if (livePgnPath_.isEmpty() || pgn.isEmpty()) return;
    if (pgn == livePgnText_) return;
    // QSaveFile replaces the file atomically, so a broadcast tool watching it
    // never sees a half-written game.
    QSaveFile f(livePgnPath_);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning().noquote() << "[tour] cannot write live PGN:" << f.errorString();
        return;
    }
    f.write(pgn.toUtf8());
    f.write("\n");
    if (!f.commit()) {
        qWarning().noquote() << "[tour] cannot save live PGN:" << f.errorString();
        return;
    }
    livePgnText_ = pgn;
    emit livePgnChanged(livePgnText_);
}

} // namespace arena

#include "tournament.h"
#include "../engine/book.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <algorithm>
#include <cmath>

namespace arena {

TournamentRunner::TournamentRunner(const TournamentConfig& config, EngineRegistry* registry, QObject* parent)
    : QObject(parent), config_(config), registry_(registry) {
    stallTimer_.setSingleShot(true);
    stallTimer_.setTimerType(Qt::PreciseTimer);
    stallTimer_.setInterval(60000);
    connect(&stallTimer_, &QTimer::timeout, this, &TournamentRunner::onStallTimeout);
    // A slow engine is asked to stop, then gets a short grace period to deliver
    // its bestmove before the game is forfeited.
    stallGraceTimer_.setSingleShot(true);
    stallGraceTimer_.setTimerType(Qt::PreciseTimer);
    stallGraceTimer_.setInterval(3000);
    connect(&stallGraceTimer_, &QTimer::timeout, this, &TournamentRunner::onStallGraceTimeout);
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

TournamentRunner::~TournamentRunner() { cleanupGame(); }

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
    buildPairings();
    if (pairings_.isEmpty()) {
        emit logMessage(tr("Nothing to play: add at least two engines."));
        return;
    }
    gameIndex_ = 0;
    running_ = true;
    emit logMessage(tr("Tournament started: %1 games.").arg(pairings_.size()));
    if (!startNextGame()) {
        running_ = false;
        emit finished();
    }
}

void TournamentRunner::stop() {
    running_ = false;
    if (game_) {
        game_->stopClock();
        game_->abortGame(tr("Tournament aborted"));
    }
    cleanupGame();
    emit logMessage(tr("Tournament stopped."));
    emit finished();
}

void TournamentRunner::cleanupGame() {
    if (white_) { white_->quitGracefully(); white_->deleteLater(); white_ = nullptr; }
    if (black_) { black_->quitGracefully(); black_->deleteLater(); black_ = nullptr; }
    if (game_) { game_->deleteLater(); game_ = nullptr; }
    pendingSide_ = -1;
    stallTimer_.stop();
    stallGraceTimer_.stop();
    stallGrace_ = false;
    resignStreak_ = drawStreak_ = 0;
    resignSide_ = -1;
    haveMoveEval_ = false;
}

bool TournamentRunner::startNextGame() {
    if (!running_) return false;
    cleanupGame();
    if (gameIndex_ >= pairings_.size()) {
        running_ = false;
        emit logMessage(tr("Tournament finished."));
        emit standingsChanged();
        emit finished();
        return false;
    }

    const Pairing& pair = pairings_[gameIndex_];
    EngineProfile* wp = registry_->find(pair.whiteId);
    EngineProfile* bp = registry_->find(pair.blackId);
    if (!wp || !bp) {
        emit logMessage(tr("Engine missing, skipping game %1.").arg(gameIndex_ + 1));
        ++gameIndex_;
        return startNextGame();
    }
    whiteProfile_ = *wp;
    blackProfile_ = *bp;
    currentWhiteName_ = wp->name;
    currentBlackName_ = bp->name;

    game_ = new Game(this);
    TimeControl tc = config_.tc;
    tc.enabled = tc.enabled && tc.baseMs > 0;
    game_->setTimeControl(tc);
    GameTags tags;
    tags.white = wp->name;
    tags.black = bp->name;
    tags.event = "ArenaGUI Tournament";
    tags.round = QString::number(gameIndex_ / std::max<size_t>(1, pairings_.size() / std::max(1, config_.cycles)) + 1);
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
            if (bm.isNull()) bm = book_.probe(game_->position(), rng_);
            if (bm.isNull()) break;
            if (!game_->play(bm)) break;
        }
    }

    connect(game_, &Game::moved, this, [this](int, Move lastMove, const QString&) {
        if (!running_ || !game_) return;
        emit gamePositionChanged(game_->fen(), lastMove);
        emit gameClocks(game_->remainingMs(WHITE), game_->remainingMs(BLACK));
        ++lastMoveCount_;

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
        if (game_) emit gameClocks(game_->remainingMs(WHITE), game_->remainingMs(BLACK));
    });

    white_ = new EngineWorker(whiteProfile_, this);
    black_ = new EngineWorker(blackProfile_, this);
    white_->setLogging(true);
    black_->setLogging(true);

    auto hook = [this](EngineWorker* w, int side) {
        connect(w, &EngineWorker::logLine, this, [this](const QString& t, bool) { emit logMessage(t); });
        connect(w, &EngineWorker::info, this, [this, w, side](const EngineInfo& info) {
            if (!game_ || game_->finished()) return;
            // Any info line proves the engine is alive; keep the stall watchdog
            // from firing while it is genuinely thinking.
            if (!stallGrace_ && side == pendingSide_ && stallTimer_.isActive())
                stallTimer_.start();
            emit engineThinking(side, w->name(), info);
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
        emit logMessage(tr("Engine start failed: %1").arg(err));
        ++gameIndex_;
        cleanupGame();
        return startNextGame();
    }

    emit gameStarted(gameIndex_ + 1, currentWhiteName_, currentBlackName_);
    emit gamePositionChanged(game_->fen(), Move());
    emit progress(gameIndex_, pairings_.size());
    lastMoveCount_ = 0;
    lastSignedCp_ = 0;
    resignStreak_ = drawStreak_ = 0;
    resignSide_ = -1;
    haveMoveEval_ = false;

    QTimer::singleShot(5, this, [this]() {
        if (game_ && running_ && !game_->finished()) scheduleMove(WHITE);
    });
    return true;
}

void TournamentRunner::scheduleMove(int side) {
    if (!game_ || game_->finished() || !running_) return;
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
    // Allow a slow engine to use up to a quarter of its own clock (plus 5 s),
    // but never watch it for less than a minute: fast, clock-aware engines can
    // legitimately think for tens of seconds near the end of a long game.
    const qint64 ownMs = side == WHITE ? whiteMs : blackMs;
    stallTimer_.setInterval(int(std::clamp<qint64>(ownMs / 4 + 5000, 60000, 600000)));
    stallGraceTimer_.stop();
    stallGrace_ = false;
    emit engineSearchStarted(side, w->name(), game_->fen());
    // The worker replays the command set by setPosition() on every go(), so it has
    // to be refreshed for each move - otherwise the engine keeps searching the
    // previous (or starting) position and answers with an illegal move.
    w->setChess960(game_->position().isChess960());
    w->setPosition(QString::fromStdString(game_->position().fen()), QString());
    w->go(p);
    stallTimer_.start();
}

void TournamentRunner::onBestMove(int side, const QString& move, const QString& ponder) {
    Q_UNUSED(ponder);
    if (!game_ || game_->finished() || !running_) return;
    if (side != pendingSide_) return;
    pendingSide_ = -1;
    stallTimer_.stop();
    stallGraceTimer_.stop();
    stallGrace_ = false;
    if (move.isEmpty() || move == "0000" || move == "(none)") {
        // engine gave nothing: treat as loss if it has no legal move
        if (!game_->position().anyLegalMove()) return; // gameEnded handles it
        finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin, tr("Engine returned no move"));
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
        finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin, tr("Illegal move from engine"));
    }
}

void TournamentRunner::onEngineDied(int side, const QString& reason) {
    if (!running_ || !game_ || game_->finished()) return;
    emit logMessage(reason);
    finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin, tr("Engine failure"));
}

void TournamentRunner::onStallTimeout() {
    if (!running_ || !game_ || game_->finished() || pendingSide_ < 0 || stallGrace_) return;
    const int side = pendingSide_;
    EngineWorker* w = side == WHITE ? white_ : black_;
    emit logMessage(tr("Engine %1 is still thinking; asking it to finish the move.")
                        .arg(side == WHITE ? currentWhiteName_ : currentBlackName_));
    qDebug().noquote() << "[tour] stall watchdog:" << (side == WHITE ? currentWhiteName_ : currentBlackName_)
                       << "searching =" << (w && w->isSearching()) << "- sending stop, grace 3000 ms";
    if (w) w->requestStopKeepResult();
    stallGrace_ = true;
    stallGraceTimer_.start();
}

void TournamentRunner::onStallGraceTimeout() {
    if (!running_ || !game_ || game_->finished() || pendingSide_ < 0) return;
    const int side = pendingSide_;
    pendingSide_ = -1;
    stallGrace_ = false;
    qDebug().noquote() << "[tour] stall confirmed:" << (side == WHITE ? currentWhiteName_ : currentBlackName_)
                       << "did not deliver a bestmove after stop";
    finishCurrentGame(side == WHITE ? GameResult::BlackWin : GameResult::WhiteWin,
                      tr("Engine did not answer (stall)"));
}

void TournamentRunner::finishCurrentGame(GameResult result, const QString& reason) {
    if (!game_ || finishing_) return;
    finishing_ = true;
    GameResult finalResult = game_->finished() ? game_->result() : result;
    if (!game_->finished()) game_->forceResult(finalResult, reason);
    game_->stopClock();

    const QString pgn = game_->pgn();
    writePgn(pgn);

    Standing& w = standingFor(whiteProfile_.id);
    Standing& b = standingFor(blackProfile_.id);
    w.games++;
    b.games++;
    if (finalResult == GameResult::WhiteWin) { w.wins++; b.losses++; }
    else if (finalResult == GameResult::BlackWin) { b.wins++; w.losses++; }
    else { w.draws++; b.draws++; }

    // Rank by tournament points first; wins and performance break ties.
    sortStandings();

    const QString text = finalResult == GameResult::WhiteWin ? "1-0" : finalResult == GameResult::BlackWin ? "0-1" : "1/2-1/2";
    lastSummary_ = QString("%1 vs %2 %3 (%4)").arg(currentWhiteName_, currentBlackName_, text, reason);
    qDebug().noquote() << "[tour] game" << (gameIndex_ + 1) << "finished:" << text << "-" << reason;
    emit logMessage(tr("Game %1 finished: %2 (%3)").arg(gameIndex_ + 1).arg(text, reason));
    emit gameFinished(gameIndex_ + 1, pgn, lastSummary_);
    emit standingsChanged();

    ++gameIndex_;
    emit progress(gameIndex_, pairings_.size());
    cleanupGame();
    finishing_ = false;
    if (running_) QTimer::singleShot(120, this, [this]() { if (running_) startNextGame(); });
}

QString TournamentRunner::currentWhiteProfileId() const { return whiteProfile_.id; }

void TournamentRunner::writePgn(const QString& pgn) {
    if (config_.pgnFile.isEmpty()) return;
    QFile f(config_.pgnFile);
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        f.write(pgn.toUtf8());
        f.write("\n\n");
    }
}

} // namespace arena

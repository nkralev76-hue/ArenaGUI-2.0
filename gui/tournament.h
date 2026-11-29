// Engine tournament runner: pairings, adjudication, standings, PGN export.
#pragma once

#include "game.h"
#include "engineworker.h"
#include "engineregistry.h"
#include "../engine/book.h"
#include "pgnbook.h"
#include "polyglotbook.h"

#include <QObject>
#include <QTimer>
#include <QVector>
#include <QMap>
#include <random>

namespace arena {

enum class TournamentFormat { RoundRobin, Gauntlet };

struct TournamentConfig {
    QString name;
    QStringList engineIds;
    TournamentFormat format = TournamentFormat::RoundRobin;
    int cycles = 1;
    bool swapColors = true;
    TimeControl tc;
    int resignCp = 600;
    int resignMoves = 5;
    int drawCp = 10;
    int drawMoves = 8;
    int maxMoves = 250;
    bool useOpeningBook = true;
    int bookPlies = 8; // opening plies (half-moves) to take from book at game start
    const PgnBook* pgnBook = nullptr; // optional user repertoire, preferred over the built-in book
    const PolyglotBook* polyglotBook = nullptr; // optional Polyglot .bin book, highest priority
    QString pgnBookPath; // saved repertoire path, used when a tournament is resumed
    QString pgnFile;
    bool livePgn = true; // rewrite <pgn>-live.pgn after every move for broadcast
    int multiPv = 1;
};

struct Standing {
    QString engineId;
    QString name;
    int games = 0, wins = 0, losses = 0, draws = 0;
    double score() const { return wins + draws * 0.5; }
    double percent() const { return games ? score() / games * 100.0 : 0.0; }
    double performance() const {
        if (!games) return 0.0;
        const double p = score() / games;
        if (p >= 1.0) return 800.0;
        if (p <= 0.0) return -800.0;
        return 400.0 * std::log10(p / (1.0 - p));
    }
};

struct Pairing {
    QString whiteId, blackId;
};

// One finished game, kept for head-to-head and opening statistics.
struct GameRecord {
    QString whiteId, blackId;
    int result = 0; // 1 = White win, 0 = draw, -1 = Black win
    QString opening; // recognised ECO name, e.g. "C50 Italian Game"
};

struct OpeningStat {
    QString name;
    int games = 0;
    int whiteWins = 0, draws = 0, blackWins = 0;
    double whiteScore() const { return games ? (whiteWins + draws * 0.5) / games : 0.0; }
};

struct HeadToHead {
    QString aId, bId;
    int games = 0, aWins = 0, draws = 0, bWins = 0;
    double aScore() const { return games ? (aWins + draws * 0.5) / games : 0.0; }
    // Probability that A is stronger than B (normal approximation from W/D/L).
    double los() const;
};

// 95% confidence half-width of Standing::performance(), in Elo. Negative when
// there is not enough data (fewer than two games, or a 0%/100% score).
double performanceMargin95(const Standing& s);

// Probability that A is stronger than B from their overall tournament scores.
double losBetween(const Standing& a, const Standing& b);

// Everything needed to continue a tournament on another day.
struct TournamentSave {
    TournamentConfig config;
    QVector<Pairing> pairings;
    QVector<Standing> standings;
    QVector<GameRecord> results;
    int gameIndex = 0;
};

class TournamentRunner : public QObject {
    Q_OBJECT
public:
    explicit TournamentRunner(const TournamentConfig& config, EngineRegistry* registry, QObject* parent = nullptr);
    ~TournamentRunner() override;

    void start();
    void resumeFromSave(const TournamentSave& save);
    void stop();
    bool running() const { return running_; }

    // Tournament persistence. Saves live next to the PGN files so a tournament
    // can be continued on another day.
    static QString tournamentsDir();
    static QString stateFilePath(const QString& name);
    static QString defaultPgnPath(const QString& name);
    // <pgn base>-live.pgn, next to the tournament PGN. Empty when no PGN is set.
    static QString livePgnPathFor(const QString& pgnFile);
    static QStringList savedTournamentNames();
    static bool loadSavedTournament(const QString& name, TournamentSave* save, QString* error = nullptr);
    static bool deleteSavedTournament(const QString& name);

    const QVector<Standing>& standings() const { return standings_; }
    const QVector<GameRecord>& results() const { return results_; }
    QString livePgnFile() const { return livePgnPath_; }
    // PGN of the current (or last) game, exactly as written to the live file.
    QString livePgnText() const { return livePgnText_; }
    QVector<HeadToHead> headToHead() const;
    QVector<OpeningStat> openingStats() const;
    double losVsLeader(const Standing& s) const;
    int gameNumber() const { return gameIndex_; }
    int totalGames() const { return pairings_.size(); }
    QString currentWhite() const { return currentWhiteName_; }
    QString currentBlack() const { return currentBlackName_; }
    QString lastGameSummary() const { return lastSummary_; }
    QString currentWhiteProfileId() const;
    Game* currentGame() const { return game_; }

    void startAnalysisGame(const QString& fen); // unused hook

signals:
    void logMessage(const QString& text);
    void standingsChanged();
    void gameStarted(int number, const QString& white, const QString& black);
    void gameFinished(int number, const QString& pgn, const QString& resultText);
    void progress(int done, int total);
    void gamePositionChanged(const QString& fen, arena::Move lastMove);
    void gameClocks(qint64 whiteMs, qint64 blackMs);
    void engineSearchStarted(int side, const QString& engineName, const QString& fen);
    void engineThinking(int side, const QString& engineName, const arena::EngineInfo& info);
    void livePgnChanged(const QString& pgn);
    void finished();

private:
    void buildPairings();
    void sortStandings();
    bool startNextGame();
    void finishCurrentGame(GameResult result, const QString& reason);
    void onBestMove(int side, const QString& move, const QString& ponder);
    void onEngineDied(int side, const QString& reason);
    void onStallTimeout();
    void onStallGraceTimeout();
    void scheduleMove(int side);
    void handleBookOpening(Game& game);
    Standing& standingFor(const QString& id);
    bool saveState() const;
    void removeStateFile() const;
    void writePgn(const QString& pgn);
    void writeLivePgn();
    void cleanupGame();
    void captureOpening();
    void rebuildResultsFromPgn();

    TournamentConfig config_;
    EngineRegistry* registry_;
    QVector<Pairing> pairings_;
    QVector<Standing> standings_;
    QVector<GameRecord> results_;
    int gameIndex_ = 0;
    bool running_ = false;
    bool finishing_ = false;
    bool resumed_ = false; // pairings and standings come from a saved tournament
    Game* game_ = nullptr;
    EngineWorker* white_ = nullptr;
    EngineWorker* black_ = nullptr;
    EngineProfile whiteProfile_, blackProfile_;
    QString currentWhiteName_, currentBlackName_;
    QString currentOpening_;
    QString lastSummary_;
    QString livePgnPath_;
    QString livePgnText_;
    QTimer restartTimer_;
    QTimer stallTimer_;
    QTimer stallGraceTimer_;
    bool stallGrace_ = false;
    std::mt19937 rng_{std::random_device{}()};
    Book book_;
    int resignStreak_ = 0, drawStreak_ = 0;
    int resignSide_ = -1;
    int lastSignedCp_ = 0;
    bool haveMoveEval_ = false;
    int lastMoveCount_ = 0;
    int pendingSide_ = -1;
};

} // namespace arena

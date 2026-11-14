// Game state: legality, history, clocks, result detection, PGN.
#pragma once

#include "../core/chess.h"

#include <QObject>
#include <QTimer>
#include <QStringList>
#include <QDateTime>
#include <QMetaType>

namespace arena {

enum class GameMode { HumanVsHuman, HumanVsEngine, EngineVsEngine, Analysis, Tournament, EngineVsHuman };
enum class GameResult { InProgress, WhiteWin, BlackWin, Draw };

struct TimeControl {
    bool enabled = false;
    qint64 baseMs = 180000;
    qint64 incMs = 2000;
};

struct GameTags {
    QString white = "White";
    QString black = "Black";
    QString event = "ArenaGUI casual game";
    QString site = "ArenaGUI";
    QString round = "-";
    QString date;
    QString whiteElo;
    QString blackElo;
};

class Game : public QObject {
    Q_OBJECT
public:
    explicit Game(QObject* parent = nullptr);

    void newGame(const QString& startFen = QString(), const GameTags& tags = GameTags(), int chess960Index = -1);
    void setTimeControl(const TimeControl& tc);
    const TimeControl& timeControl() const { return tc_; }
    void setMode(GameMode m) { mode_ = m; }
    GameMode mode() const { return mode_; }

    const Position& position() const { return pos_; }
    const QString& startFen() const { return startFen_; }
    int ply() const { return moves_.size(); }
    int currentPly() const { return currentPly_; }
    bool isAtTip() const { return currentPly_ == moves_.size(); }
    QString sanAt(int i) const { return (i >= 0 && i < sans_.size()) ? sans_[i] : QString(); }
    int nagAt(int ply) const { return (ply >= 0 && ply < nags_.size()) ? nags_[ply] : 0; }
    void setNag(int ply, int nag);
    static QString nagString(int nag);
    QString commentAt(int ply) const { return (ply >= 0 && ply < comments_.size()) ? comments_[ply] : QString(); }
    void setComment(int ply, const QString& comment);
    Move moveAt(int i) const { return (i >= 0 && i < moves_.size()) ? moves_[i] : Move(); }

    bool play(Move m);
    bool playUci(const QString& uci);
    bool playSan(const QString& san);
    bool playLan(const QString& lan);
    void resign(int color);
    void declareDraw(const QString& reason);
    void forceResult(GameResult r, const QString& reason);
    void abortGame(const QString& reason);

    void undo();
    void goToPly(int ply);
    void goForward() { if (currentPly_ < moves_.size()) goToPly(currentPly_ + 1); }
    void goBack() { if (currentPly_ > 0) goToPly(currentPly_ - 1); }

    bool setFen(const QString& fen, QString* error = nullptr);
    QString fen() const { return QString::fromStdString(pos_.fen()); }
    QString uciMoveList() const;
    QString uciMoveOf(int i) const { return (i >= 0 && i < moves_.size()) ? QString::fromStdString(moves_[i].uci()) : QString(); }
    bool isLegal(Move m) const;

    GameResult result() const { return result_; }
    QString resultString() const;
    QString endReason() const { return endReason_; }
    bool finished() const { return result_ != GameResult::InProgress; }

    qint64 remainingMs(int color) const { return color == WHITE ? wMs_ : bMs_; }
    void setRemaining(int color, qint64 ms);
    bool clockRunning() const { return clockColor_ >= 0 && !finished(); }
    int clockSide() const { return clockColor_; }
    void startClock(int color);
    void stopClock();

    const GameTags& tags() const { return tags_; }
    void setTags(const GameTags& t) { tags_ = t; }
    QString movetextSan(int startPly = 0, int endPly = -1) const;
    QString pgn() const;
    bool loadPgn(const QString& text, QString* error = nullptr);
    static QString resultToPgn(GameResult r);

    void clearHistoryKeepPosition();

signals:
    void moved(int ply, arena::Move move, const QString& san);
    void positionChanged();
    void gameEnded(arena::GameResult result, const QString& reason);
    void clockChanged(int color, qint64 remainingMs);
    void flagFell(int color);

private:
    void rebuildTo(int ply);
    void afterMove();
    bool checkGameEnd();
    void tickClock();
    void finish(GameResult r, const QString& reason);

    Position pos_;
    Position startPos_;
    QString startFen_;
    int chess960StartIndex_ = -1;
    QVector<Move> moves_;
    QStringList sans_;
    QVector<qint64> wClockAfter_;
    QVector<qint64> bClockAfter_;
    QVector<int> nags_; // per move, 0 = none; 1=!,2=?,3=!!,4=??,5=!?,6=?!
    QVector<QString> comments_; // per move, PGN comment text (after move)
    int currentPly_ = 0;
    GameResult result_ = GameResult::InProgress;
    QString endReason_;
    GameMode mode_ = GameMode::HumanVsHuman;
    GameTags tags_;
    TimeControl tc_;
    qint64 wMs_ = 0, bMs_ = 0;
    int clockColor_ = -1;
    QTimer tick_;
    QDateTime started_;
};

} // namespace arena


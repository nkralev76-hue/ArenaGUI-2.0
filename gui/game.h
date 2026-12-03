// Game state: legality, history, clocks, result detection, PGN.

// Supports a move tree (mainline + variations).

#pragma once



#include "../core/chess.h"



#include <QObject>

#include <QTimer>

#include <QStringList>

#include <QDateTime>

#include <QMetaType>

#include <QVector>
#include <vector>

#include <memory>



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



struct MoveNode {

    Move move;

    QString san;

    int nag = 0;

    QString comment;

    qint64 wMsAfter = 0;

    qint64 bMsAfter = 0;

    MoveNode* parent = nullptr;

    std::vector<std::unique_ptr<MoveNode>> children; // [0] = main continuation

    int ply() const { return parent ? parent->ply() + 1 : 0; }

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

    bool isChess960() const { return startPos_.chess960; }



    int ply() const { return mainline_.size(); }

    int currentPly() const;

    bool isAtTip() const;

    QString sanAt(int i) const;

    int nagAt(int ply) const;

    void setNag(int ply, int nag);

    static QString nagString(int nag);

    QString commentAt(int ply) const;

    void setComment(int ply, const QString& comment);

    Move moveAt(int i) const;



    // asVariation = true keeps an existing continuation as a side line (used by the
    // PGN importer). Interactive play promotes the new move to the main line instead.
    bool play(Move m, bool asVariation = false);

    bool playUci(const QString& uci, bool asVariation = false);

    bool playSan(const QString& san, bool asVariation = false);

    bool playLan(const QString& lan);

    void resign(int color);

    void declareDraw(const QString& reason);

    void forceResult(GameResult r, const QString& reason);

    void abortGame(const QString& reason);



    void undo();

    void goToPly(int ply);
    void goToNode(MoveNode* node);

    void goForward();

    void goBack();

    MoveNode* rootNode() { return root_.get(); }
    const MoveNode* rootNode() const { return root_.get(); }
    MoveNode* currentNode() { return current_; }
    const MoveNode* currentNode() const { return current_; }
    void setNag(MoveNode* node, int nag);
    void setComment(MoveNode* node, const QString& comment);



    bool setFen(const QString& fen, QString* error = nullptr);

    QString fen() const { return QString::fromStdString(pos_.fen()); }

    QString uciMoveList() const;

    QString uciMoveOf(int i) const;

    // Remaining clock time after every move of the main line. Used by the crash
    // recovery file so browsing the restored game keeps the original times.
    QVector<qint64> mainlineClockMs(int color) const;

    void setMainlineClockMs(int color, const QVector<qint64>& values);

    // UCI string of the last played move, in the encoding of its position
    // (Chess960 castling is king-takes-rook).
    QString lastMoveUci() const { return lastMoveUci_; }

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

    void rebuildToNode(MoveNode* node);

    void rebuildMainlineCache();

    // Reorders the tree so the line through `node` becomes the main line.
    void promoteToMainline(MoveNode* node);

    void afterMove();

    bool checkGameEnd();

    void tickClock();

    void finish(GameResult r, const QString& reason);

    MoveNode* nodeAtMainlinePly(int ply) const;



    Position pos_;

    Position startPos_;

    QString startFen_;

    QString lastMoveUci_;

    int chess960StartIndex_ = -1;



    std::unique_ptr<MoveNode> root_;

    MoveNode* current_ = nullptr;

    QVector<MoveNode*> mainline_;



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


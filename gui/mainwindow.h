// Main application window.
#pragma once

#include "boardview.h"
#include "game.h"
#include "engineregistry.h"
#include "engineworker.h"
#include "panels.h"
#include "tournament.h"
#include "pgnbook.h"
#include "polyglotbook.h"
#include "theme.h"

#include <QMainWindow>
#include <QVector>
#include <QSettings>
#include <QJsonObject>
#include <random>

class QLabel;
class QComboBox;
class QSpinBox;
class QTabWidget;
class QListWidget;
class QDockWidget;
class QToolBar;
class QAction;
class QProgressBar;
class QTableWidget;
class QSoundEffect;
class QMenu;

namespace arena {

class UpdateChecker;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
    void selfTest();
    void autoPlay(int moves);
    void demoPosition();

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    void buildUi();
    void buildActions();
    void buildMenus();
    void buildToolBar();
    void buildDocks();
    void applyStyle();
    void loadSettings();
    void saveSettings();
    void setPanelVisible(QWidget* w, bool on);
    void resetPanelLayout(bool persist = true);

    void newGameDialog();
    void startGame(const QString& whiteId, bool whiteHuman, const QString& blackId, bool blackHuman,
                   const TimeControl& tc, const QString& fen, int chess960Index = -1, bool analyseMode = false);
    EngineWorker* createGameEngine(int side, QString* error);
    void endControlEngines();
    void stopAll();
    void stopEngineMatch();
    void onBoardMove(Move m);
    void onGameMoved(int ply, Move m, const QString& san);
    void onPositionChanged();
    void goToFirstPly();
    void goToPrevPly();
    void goToNextPly();
    void goToLastPly();
    void updateTurnIndicator();
    void updateOpeningLabel(Game* g);
    void maybeStartEngine();
    bool tryBookMove();
    void choosePgnBook();
    void clearPgnBook();
    void startAnalysisSearch();
    void stopAnalysisSearch();
    void refreshAnalysisForPosition();
    void abortHint();
    void abortMover();
    void startEngine(EngineWorker* worker);
    void sendPosition(EngineWorker* worker);
    void handleEngineBestMove(int side, const QString& move, const QString& ponder = QString());
    void handleEngineDeath(int side, const QString& reason);
    void applyEngineSettings(EngineWorker* w, int side, int multiPv);
    void setInteractiveForTurn();
    void toggleAnalysis(bool on);
    void showHint();
    void playEngineMove();
    void updateEvalFromInfo(int side, const EngineInfo& info);
    void refreshEngineCombos();
    void updateClocks(int color, qint64 ms);
    void updateAnalysisCastling(const Game* g, int ply);
    void setStatusText(const QString& text);
    void flashResult(const QString& text, bool good);
    void copyFen();
    void pasteFen();
    void savePgnDialog();
    void loadPgnDialog();
    void analyzeGame();
    void loadNextDbGame();
    void loadPrevDbGame();
    void resignSide(int color);
    void offerDraw();
    void startTournament();
    void stopTournament();
    void checkForUpdates(bool manual);
    void maybeAutoCheckUpdates();
    void refreshStandings();
    void refreshDbGamesList();
    void restoreLastPgnDb();
    void updateArrowFromPv(const QVector<Move>& pv);
    void clearAnalysisArrows();
    void beep(int kind);
    void ensureBundledEngine();
    void setUiMode(int mode);
    void boardFromGame();
    // Mirrors a position emitted by the tournament's featured game. The main
    // window's own game_ is not the game on the board there, so everything
    // (including the captured-pieces panel) has to be fed from this position.
    void showTournamentPosition(const QString& fen, Move lastMove);
    // Crash recovery: an unfinished game is snapshotted to a small JSON file and
    // offered back on the next start. The file is removed on a normal exit.
    QString recoveryFilePath() const;
    QJsonObject recoverySnapshot() const;
    void saveRecovery();
    void clearRecovery();
    bool maybeRestoreRecovery();
    bool restoreRecoverySnapshot(const QJsonObject& snapshot, QString* error);
    bool enginePlayable(int side) const;
    bool humanFlagForSide(int side) const;
    QString engineNameFor(const QString& id) const;
    void startPondering(int side, const QString& ponderMove);
    void stopPondering(int side);
    void stopAllPondering();
    bool isPondering(int side) const;
    EngineWorker* workerForSide(int side) const;

    // state
    Game* game_ = nullptr;
    BoardView* board_ = nullptr;
    EngineRegistry* registry_ = nullptr;
    TournamentRunner* tournament_ = nullptr;
    UpdateChecker* updateChecker_ = nullptr;
    EngineWorker* whiteEngine_ = nullptr;
    EngineWorker* blackEngine_ = nullptr;
    EngineWorker* analyser_ = nullptr;
    EngineWorker* hinter_ = nullptr;
    EngineWorker* mover_ = nullptr;
    QString whiteEngineId_, blackEngineId_;
    bool whiteHuman_ = true, blackHuman_ = true;
    bool analysisMode_ = false;
    bool animEnabled_ = true;
    bool soundEnabled_ = true;
    bool gameInProgress_ = false;
    int controlDepth_ = 0;
    int pendingEngineSide_ = -1;
    int searchGeneration_ = 0;
    int goSeq_ = 0;
    bool ignoreMoves_ = false;
    QString ponderMoveWhite_, ponderMoveBlack_;
    bool keepPonderOnce_ = false;
    bool ponderingWhite_ = false, ponderingBlack_ = false;
    QString lastPlayedMoveUci_;
    QString currentPgnPath_;
    std::vector<arena::PgnGameInfo> dbGames_;
    int dbGameIndex_ = -1;
    QString lastPgnPath_;
    int lastPgnGameIndex_ = -1;
    int multiPv_ = 3;
    QAction* prevGameAct_ = nullptr;
    QAction* nextGameAct_ = nullptr;

    // widgets
    ClockWidget* whiteClock_ = nullptr;
    ClockWidget* blackClock_ = nullptr;
    EvalBar* evalBar_ = nullptr;
    QLabel* turnLabel_ = nullptr;
    QLabel* openingLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* evalLabel_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    MoveListWidget* moveList_ = nullptr;
    AnalysisPanel* analysis_ = nullptr;
    QListWidget* dbGamesList_ = nullptr;
    QLineEdit* dbGamesFilter_ = nullptr;
    EvalGraphWidget* evalGraph_ = nullptr;
    CapturedPiecesWidget* captured_ = nullptr;
    EngineStatsWidget* engineStats_ = nullptr;
    QVector<int> evalHistory_;
    QTableWidget* standings_ = nullptr;
    QComboBox* whiteEngineCombo_ = nullptr;
    QComboBox* blackEngineCombo_ = nullptr;
    QSpinBox* minutesBox_ = nullptr;
    QSpinBox* incrementBox_ = nullptr;
    QProgressBar* tournamentProgress_ = nullptr;
    QAction* analyseAction_ = nullptr;
    QAction* soundAction_ = nullptr;
    QAction* coordsAction_ = nullptr;
    QAction* legalAction_ = nullptr;
    QAction* animAction_ = nullptr;
    QAction* blindfoldAction_ = nullptr;
    QAction* evalGraphAct_ = nullptr;
    QAction* capturedAct_ = nullptr;
    QAction* statsAct_ = nullptr;
    QVector<QAction*> gameActions_;
    QVector<QAction*> engineActions_;
    QAction* clearBookAct_ = nullptr;
    QMenu* viewMenu_ = nullptr;
    bool loadingSettings_ = false;
    QTimer* flagTimer_ = nullptr;
    QTimer* recoveryTimer_ = nullptr;
    bool recoveryDirty_ = false;
    bool restoringRecovery_ = false;
    QString recoveryPathOverride_; // only used by the offscreen self-test

    QSettings settings_;
    QByteArray defaultWindowState_;
    QAction* resetLayoutAction_ = nullptr;
    QSoundEffect* moveSound_ = nullptr;
    QSoundEffect* captureSound_ = nullptr;
    QString boardThemeId_ = "marble";
    QString pieceSetId_ = "classic";
    QString customPieceDir_;
    int uiMode_ = 0;
    bool showCoords_ = true;
    bool showLegal_ = true;
    bool blindfold_ = false;
    int pieceScale_ = 100;
    PgnBook pgnBook_;
    PgnBook tournamentBook_; // book chosen inside the tournament dialog
    QString tournamentBookPath_;
    QString pgnBookPath_;
    PolyglotBook polyglotBook_;
    QString polyglotBookPath_;
    int pgnBookPlies_ = PgnBook::bookPlies;
    std::mt19937 bookRng_{std::random_device{}()};
    bool bookMovePending_ = false;
    int bookSeq_ = 0;       // invalidates queued book moves from an older game/position
};

} // namespace arena

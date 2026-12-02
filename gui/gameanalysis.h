// Full-game analysis: engine evaluation of every position, move quality,
// accuracy statistics and annotated PGN export.
#pragma once

#include "engineworker.h"
#include "game.h"

#include <QDialog>
#include <QString>
#include <QVector>
#include <QTimer>

class QCloseEvent;
class QComboBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QDialogButtonBox;

namespace arena {

class EngineRegistry;

// Evaluation of one position, always from White's point of view.
struct PositionEval {
    int cp = 0;             // centipawns; mate scores are kept near +/-10000
    bool mate = false;
    int mateIn = 0;         // > 0: White mates in N; < 0: Black mates in N
    bool terminal = false;  // checkmate/stalemate/draw reached without search
};

enum class MoveQuality { Best, Excellent, Good, Inaccuracy, Mistake, Blunder };

QString moveQualityName(MoveQuality quality);

struct AnalyzedMove {
    int ply = 0;            // 0-based mainline index
    QString san;
    QString uci;
    QString bestUci;
    QString bestSan;
    int cpLoss = 0;         // capped at 1000 for display/statistics
    double winLoss = 0.0;   // win-probability drop, percentage points
    double accuracy = 100.0;
    MoveQuality quality = MoveQuality::Good;
    int nag = 0;            // NAG to write into the annotated PGN (0 = none)
    QString comment;        // analysis comment, empty for good moves
};

struct GameAnalysisResult {
    bool valid = false;
    QString engineName;
    int depth = 0;
    int movetimeMs = 0;
    QString sourcePgn;

    QVector<PositionEval> eval;      // moves.size() + 1 entries, White POV
    QVector<AnalyzedMove> moves;     // mainline moves

    double accuracy[2] = {100.0, 100.0};   // [WHITE], [BLACK]
    int acpl[2] = {0, 0};                  // average centipawn loss
    int inaccuracies[2] = {0, 0};
    int mistakes[2] = {0, 0};
    int blunders[2] = {0, 0};
    QString annotatedPgn;
};

class GameAnalyzer : public QObject {
    Q_OBJECT
public:
    struct Options {
        int depth = 14;
        int movetimeMs = 0;   // when > 0, use time per position instead of depth
    };

    explicit GameAnalyzer(QObject* parent = nullptr);
    ~GameAnalyzer() override;

    bool start(const QString& pgn, const EngineProfile& profile,
               const Options& options, QString* error);
    void cancel();
    bool isRunning() const { return running_; }
    const GameAnalysisResult& result() const { return result_; }

signals:
    void progress(int done, int total);
    void finished();
    void failed(const QString& message);
    void canceled();

private:
    void onReady();
    void analyzeNext();
    void onBestMove(const QString& move);
    void onPositionTimeout();
    void finalizePosition(const QString& bestUci);
    void complete();
    void fail(const QString& message);
    void stopWorker();
    int perPositionTimeoutMs() const;

    static PositionEval terminalEval(const Position& pos);
    static PositionEval evalFromInfo(const EngineInfo& info, int stm);
    static int cpOf(const PositionEval& eval);
    static double winPercent(int cp);

    Game* snapshot_ = nullptr;
    EngineWorker* worker_ = nullptr;
    Options options_;
    GameAnalysisResult result_;

    QVector<Position> positions_;
    QVector<PositionEval> eval_;
    QVector<bool> ready_;
    QVector<QString> bestUci_;
    QVector<QString> bestSan_;
    int currentIndex_ = 0;
    int done_ = 0;
    bool running_ = false;
    bool canceled_ = false;
    bool chess960_ = false;
    bool haveInfo_ = false;
    EngineInfo lastInfo_;
    QTimer positionTimer_;
};

class GameAnalysisDialog : public QDialog {
    Q_OBJECT
public:
    explicit GameAnalysisDialog(EngineRegistry* registry, const QString& pgn,
                                const QString& preferredEngine,
                                QWidget* parent = nullptr);
    ~GameAnalysisDialog() override;

    const GameAnalysisResult& result() const { return result_; }
    bool applyRequested() const { return applyRequested_; }
    const QString& sourcePgn() const { return sourcePgn_; }

protected:
    void closeEvent(QCloseEvent* event) override;
    void reject() override;

private:
    void startAnalysis();
    void stopAnalysis();
    void onFinished();
    void onFailed(const QString& message);
    void onCanceled();
    void onProgress(int done, int total);
    void fillTable();
    void updateSummary();
    void setRunningUi(bool running);
    void copyPgn();
    void savePgn();
    bool confirmClose();
    void resetAnalyzer();

    EngineRegistry* registry_ = nullptr;
    QString sourcePgn_;
    GameAnalysisResult result_;

    GameAnalyzer* analyzer_ = nullptr;
    QComboBox* engineCombo_ = nullptr;
    QComboBox* limitCombo_ = nullptr;
    QSpinBox* depthSpin_ = nullptr;
    QSpinBox* timeSpin_ = nullptr;
    QPushButton* startBtn_ = nullptr;
    QPushButton* stopBtn_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* summary_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* copyBtn_ = nullptr;
    QPushButton* saveBtn_ = nullptr;
    QPushButton* applyBtn_ = nullptr;
    QDialogButtonBox* buttons_ = nullptr;
    bool analyzing_ = false;
    bool applyRequested_ = false;
};

} // namespace arena

// UCI engine process wrapper with handshake, timeouts and crash handling.
#pragma once

#include "../core/chess.h"

#include <QObject>
#include <QProcess>
#include <QMap>
#include <QVector>
#include <QSet>
#include <QTimer>
#include <QVariant>

namespace arena {

struct EngineInfo {
    int depth = 0;
    int seldepth = 0;
    int multipv = 1;
    int scoreCp = 0;
    int mate = 0;          // positive = engine mates, negative = engine gets mated
    bool hasMate = false;
    bool lowerBound = false;
    bool upperBound = false;
    quint64 nodes = 0;
    quint64 nps = 0;
    int timeMs = 0;
    int hashfull = 0;
    QVector<Move> pv;
    QVector<QString> pvSan;
};

struct GoParams {
    int wtime = 0, btime = 0, winc = 0, binc = 0, movestogo = 0;
    int movetime = 0, depth = 0, nodes = 0;
    bool infinite = false, ponder = false;
    QStringList searchMoves;
};

struct UciOption {
    QString name;
    QString type;           // check, spin, combo, button, string
    QString def;
    int min = 0;
    int max = 0;
    QStringList vars;
    bool isButton() const { return type == QLatin1String("button"); }
};

struct EngineProfile {
    QString id;
    QString name;
    QString path;
    QString args;
    QString workingDir;
    QMap<QString, QVariant> options;
    bool ownBook = true;
    bool ponder = false;
    int hashMb = 128;
    int threads = 1;
    int skill = 20;
    int elo = 0;

    bool isValid() const { return !path.isEmpty(); }
};

class EngineWorker : public QObject {
    Q_OBJECT
public:
    explicit EngineWorker(const EngineProfile& profile, QObject* parent = nullptr);
    ~EngineWorker() override;

    bool start(QString* error);
    void quitGracefully();
    void killProcess();

    bool isReady() const { return state_ == State::Ready; }
    bool isSearching() const { return state_ == State::Searching; }
    const EngineProfile& profile() const { return profile_; }
    QString name() const { return profile_.name; }
    void setLogging(bool on) { logEnabled_ = on; }
    const QVector<UciOption>& advertisedOptions() const { return uciOptions_; }

    void send(const QString& line);
    void setOption(const QString& name, const QVariant& value);
    void sendUciNewGame();
    void setPosition(const QString& startFen, const QString& moves);
    void setChess960(bool on);
    void go(const GoParams& params);
    void stop();
    // Like stop(), but keeps the engine's next bestmove: the tournament watchdog
    // uses it to rescue a slow-but-alive engine without losing its answer.
    void requestStopKeepResult();
    void ponderHit();
    bool isPondering() const { return pondering_; }
    void setMultiPv(int n);

signals:
    void ready();
    void info(const arena::EngineInfo& info);
    void bestMove(const QString& move, const QString& ponder);
    void engineDied(const QString& reason);
    void logLine(const QString& text, bool fromEngine);

private:
    enum class State { Idle, Starting, Handshake, Ready, Searching };
    void onStdout();
    void onStderr();
    void onFinished(int exitCode, QProcess::ExitStatus status);
    void handleLine(const QString& line);
    void parseInfo(const QString& line);
    bool supportsOption(const QString& name) const { return uciOptionNames_.contains(name); }

    EngineProfile profile_;
    QProcess process_;
    QString buffer_;
    State state_ = State::Idle;
    QTimer handshakeTimer_;
    bool logEnabled_ = true;
    bool quitting_ = false;
    int mpv_ = 1;
    QString posCmd_;
    bool chess960_ = false;
    bool pondering_ = false;
    bool stopRequested_ = false;
    struct PendingGo { GoParams params; QString posCmd; bool valid = false; } pendingGo_;
    QSet<QString> uciOptionNames_;
    QVector<UciOption> uciOptions_;
};

} // namespace arena

#include "gameanalysis.h"

#include "engineregistry.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace arena {

namespace {

QString formatEvalText(const PositionEval& eval) {
    if (eval.mate) {
        const int n = std::abs(eval.mateIn);
        return QStringLiteral("%1M%2").arg(eval.mateIn < 0 ? "-" : "+").arg(n);
    }
    QString text = QString::number(eval.cp / 100.0, 'f', 2);
    if (eval.cp > 0) text.prepend(QLatin1Char('+'));
    return text;
}

QString formatEvalTag(const PositionEval& eval) {
    if (eval.mate) {
        if (eval.mateIn < 0) return QStringLiteral("#-%1").arg(-eval.mateIn);
        return QStringLiteral("#%1").arg(eval.mateIn);
    }
    QString text = QString::number(eval.cp / 100.0, 'f', 2);
    if (eval.cp > 0) text.prepend(QLatin1Char('+'));
    return text;
}

QString withoutOldAnalysis(QString comment) {
    const int marker = comment.indexOf(QStringLiteral("[ArenaGUI]"));
    if (marker >= 0) comment = comment.left(marker);
    return comment.trimmed();
}

QString pgnTagValue(QString value) {
    value.replace(QLatin1Char('"'), QLatin1Char('\''));
    value.replace(QLatin1Char('\n'), QLatin1Char(' '));
    return value.trimmed();
}

QString buildAnnotatedPgn(const QString& pgn, const GameAnalysisResult& result) {
    Game annotated;
    QString error;
    if (!annotated.loadPgn(pgn, &error)) return pgn;

    for (int i = 0; i < result.moves.size(); ++i) {
        const AnalyzedMove& move = result.moves[i];
        const QString oldComment = annotated.commentAt(i);
        const bool hadAnalysis = oldComment.contains(QStringLiteral("[ArenaGUI]"));
        if (move.nag != 0) annotated.setNag(i, move.nag);
        else if (hadAnalysis) annotated.setNag(i, 0);

        if (!move.comment.isEmpty()) {
            const QString kept = withoutOldAnalysis(oldComment);
            annotated.setComment(i, kept.isEmpty() ? move.comment : kept + QLatin1Char(' ') + move.comment);
        } else if (hadAnalysis) {
            annotated.setComment(i, withoutOldAnalysis(oldComment));
        }
    }

    QString out = annotated.pgn();
    QString tags = QStringLiteral("[Annotator \"ArenaGUI\"]\n");
    if (!result.engineName.isEmpty())
        tags += QStringLiteral("[AnalysisEngine \"%1\"]\n").arg(pgnTagValue(result.engineName));
    if (result.movetimeMs > 0)
        tags += QStringLiteral("[AnalysisTime \"%1 ms\"]\n").arg(result.movetimeMs);
    else
        tags += QStringLiteral("[AnalysisDepth \"%1\"]\n").arg(result.depth);
    tags += QStringLiteral("[WhiteAccuracy \"%1\"]\n")
                .arg(QString::number(result.accuracy[WHITE], 'f', 1));
    tags += QStringLiteral("[BlackAccuracy \"%1\"]\n")
                .arg(QString::number(result.accuracy[BLACK], 'f', 1));
    tags += QStringLiteral("[WhiteACPL \"%1\"]\n").arg(result.acpl[WHITE]);
    tags += QStringLiteral("[BlackACPL \"%1\"]\n").arg(result.acpl[BLACK]);

    const int separator = out.indexOf(QStringLiteral("\n\n"));
    if (separator >= 0) out.insert(separator + 1, tags);
    else out.prepend(tags + QLatin1Char('\n'));
    return out;
}

} // namespace

QString moveQualityName(MoveQuality quality) {
    switch (quality) {
    case MoveQuality::Best: return QCoreApplication::translate("GameAnalysis", "Best");
    case MoveQuality::Excellent: return QCoreApplication::translate("GameAnalysis", "Excellent");
    case MoveQuality::Good: return QCoreApplication::translate("GameAnalysis", "Good");
    case MoveQuality::Inaccuracy: return QCoreApplication::translate("GameAnalysis", "Inaccuracy");
    case MoveQuality::Mistake: return QCoreApplication::translate("GameAnalysis", "Mistake");
    case MoveQuality::Blunder: return QCoreApplication::translate("GameAnalysis", "Blunder");
    }
    return QString();
}

GameAnalyzer::GameAnalyzer(QObject* parent) : QObject(parent) {
    snapshot_ = new Game(this);
    positionTimer_.setSingleShot(true);
    connect(&positionTimer_, &QTimer::timeout, this, &GameAnalyzer::onPositionTimeout);
}

GameAnalyzer::~GameAnalyzer() {
    running_ = false;
    positionTimer_.stop();
    if (worker_) {
        worker_->killProcess();
        worker_ = nullptr;
    }
}

bool GameAnalyzer::start(const QString& pgn, const EngineProfile& profile,
                         const Options& options, QString* error) {
    if (running_) {
        if (error) *error = tr("Analysis is already running.");
        return false;
    }
    if (!profile.isValid()) {
        if (error) *error = tr("No engine executable configured.");
        return false;
    }

    QString loadError;
    if (!snapshot_->loadPgn(pgn, &loadError)) {
        if (error) *error = loadError.isEmpty() ? tr("Cannot parse the game.") : loadError;
        return false;
    }
    if (snapshot_->ply() <= 0) {
        if (error) *error = tr("The game has no moves to analyze.");
        return false;
    }

    result_ = GameAnalysisResult();
    result_.engineName = profile.name;
    result_.depth = options.movetimeMs > 0 ? 0 : options.depth;
    result_.movetimeMs = options.movetimeMs;
    result_.sourcePgn = pgn;
    options_ = options;
    canceled_ = false;
    haveInfo_ = false;
    lastInfo_ = EngineInfo();
    currentIndex_ = 0;
    done_ = 0;
    chess960_ = snapshot_->isChess960();

    positions_.clear();
    Position pos;
    if (!pos.setFen(snapshot_->startFen().toStdString())) {
        if (error) *error = tr("The starting position is invalid.");
        return false;
    }
    // A Chess960 game may use the standard starting layout (position 518).
    // Its FEN then looks normal, so the Variant tag is the only clue.
    if (chess960_) pos.setChess960(true);
    positions_.reserve(snapshot_->ply() + 1);
    positions_.push_back(pos);
    for (int i = 0; i < snapshot_->ply(); ++i) {
        const Move move = snapshot_->moveAt(i);
        if (move.isNull()) {
            if (error) *error = tr("The game contains an invalid move.");
            return false;
        }
        pos.makeMove(move);
        positions_.push_back(pos);
    }

    const int count = positions_.size();
    eval_ = QVector<PositionEval>(count);
    ready_ = QVector<bool>(count, false);
    bestUci_ = QVector<QString>(count);
    bestSan_ = QVector<QString>(count);
    for (int i = 0; i < count; ++i) {
        const PositionEval terminal = terminalEval(positions_[i]);
        if (terminal.terminal) {
            eval_[i] = terminal;
            ready_[i] = true;
            ++done_;
        }
    }

    EngineProfile analysisProfile = profile;
    analysisProfile.ownBook = false;
    analysisProfile.ponder = false;
    worker_ = new EngineWorker(analysisProfile, this);
    worker_->setLogging(false);
    connect(worker_, &EngineWorker::ready, this, &GameAnalyzer::onReady);
    connect(worker_, &EngineWorker::info, this, [this](const EngineInfo& info) {
        if (!running_ || info.multipv > 1) return;
        if (info.depth < lastInfo_.depth) return;
        lastInfo_ = info;
        haveInfo_ = true;
    });
    connect(worker_, &EngineWorker::bestMove, this, &GameAnalyzer::onBestMove);
    connect(worker_, &EngineWorker::engineDied, this, [this](const QString& reason) {
        fail(reason);
    });

    QString startError;
    if (!worker_->start(&startError)) {
        worker_->deleteLater();
        worker_ = nullptr;
        if (error) *error = startError;
        return false;
    }

    running_ = true;
    if (error) error->clear();
    emit progress(done_, count);
    return true;
}

void GameAnalyzer::cancel() {
    if (!running_) return;
    running_ = false;
    canceled_ = true;
    positionTimer_.stop();
    if (worker_) {
        worker_->killProcess();
        worker_->deleteLater();
        worker_ = nullptr;
    }
    emit canceled();
}

void GameAnalyzer::onReady() {
    if (!running_ || !worker_) return;
    const auto& options = worker_->advertisedOptions();
    const bool hasMultiPv = std::any_of(options.begin(), options.end(), [](const UciOption& option) {
        return option.name.compare(QStringLiteral("MultiPV"), Qt::CaseInsensitive) == 0;
    });
    if (hasMultiPv) worker_->setMultiPv(1);
    if (chess960_) worker_->setChess960(true);
    worker_->sendUciNewGame();
    QTimer::singleShot(0, this, &GameAnalyzer::analyzeNext);
}

void GameAnalyzer::analyzeNext() {
    if (!running_ || !worker_) return;
    const int total = positions_.size();
    while (currentIndex_ < total && ready_[currentIndex_]) ++currentIndex_;
    if (currentIndex_ >= total) {
        complete();
        return;
    }
    if (!worker_->isReady()) {
        fail(tr("The analysis engine is not ready."));
        return;
    }

    haveInfo_ = false;
    lastInfo_ = EngineInfo();
    worker_->setPosition(QString::fromStdString(positions_[currentIndex_].fen()), QString());
    GoParams params;
    if (options_.movetimeMs > 0) params.movetime = options_.movetimeMs;
    else params.depth = std::max(1, options_.depth);
    positionTimer_.start(perPositionTimeoutMs());
    emit progress(done_, total);
    worker_->go(params);
}

void GameAnalyzer::onBestMove(const QString& move) {
    positionTimer_.stop();
    if (!running_) return;
    if (move.isEmpty() || move == QLatin1String("(none)")) {
        fail(tr("The engine returned no move for the current position."));
        return;
    }
    if (!haveInfo_) {
        fail(tr("The engine did not return an evaluation for the current position."));
        return;
    }
    finalizePosition(move);
}

void GameAnalyzer::finalizePosition(const QString& bestUci) {
    if (currentIndex_ < 0 || currentIndex_ >= positions_.size()) return;
    const int index = currentIndex_;
    const Position& pos = positions_[index];
    eval_[index] = evalFromInfo(lastInfo_, pos.stm);
    ready_[index] = true;

    QString uci = bestUci.trimmed().toLower();
    Move best = pos.parseUci(uci.toStdString());
    if (best.isNull() && !lastInfo_.pv.isEmpty()) best = pos.resolveMove(lastInfo_.pv.first());
    if (!best.isNull()) {
        uci = QString::fromStdString(pos.uciMove(best)).toLower();
        bestSan_[index] = QString::fromStdString(pos.toSan(best));
    } else {
        bestSan_[index].clear();
    }
    bestUci_[index] = uci;

    ++done_;
    ++currentIndex_;
    emit progress(done_, positions_.size());
    QTimer::singleShot(0, this, &GameAnalyzer::analyzeNext);
}

void GameAnalyzer::onPositionTimeout() {
    if (!running_ || !worker_) return;
    const int index = currentIndex_;
    if (worker_->isSearching()) worker_->requestStopKeepResult();
    QTimer::singleShot(5000, this, [this, index]() {
        if (running_ && currentIndex_ == index && worker_ && worker_->isSearching())
            fail(tr("The engine stopped responding during the analysis."));
    });
}

void GameAnalyzer::complete() {
    if (!running_) return;
    running_ = false;
    positionTimer_.stop();
    stopWorker();

    GameAnalysisResult& result = result_;
    result.moves.clear();
    result.eval = eval_;
    result.valid = true;

    double accuracySum[2] = {0.0, 0.0};
    int accuracyCount[2] = {0, 0};
    int lossSum[2] = {0, 0};
    int lossCount[2] = {0, 0};

    for (int i = 0; i < snapshot_->ply(); ++i) {
        const int mover = i % 2;
        const PositionEval& before = eval_[i];
        const PositionEval& after = eval_[i + 1];
        const int beforeMover = cpOf(before) * (mover == WHITE ? 1 : -1);
        const int afterMover = cpOf(after) * (mover == WHITE ? 1 : -1);
        const int rawLoss = std::max(0, beforeMover - afterMover);
        const double drop = std::max(0.0, winPercent(beforeMover) - winPercent(afterMover));

        AnalyzedMove move;
        move.ply = i;
        move.san = snapshot_->sanAt(i);
        move.uci = QString::fromStdString(positions_[i].uciMove(snapshot_->moveAt(i))).toLower();
        move.bestUci = bestUci_[i];
        move.bestSan = bestSan_[i];
        move.cpLoss = std::min(rawLoss, 1000);
        move.winLoss = drop;
        move.accuracy = std::clamp(103.1668 * std::exp(-0.04354 * drop) - 3.1669, 0.0, 100.0);
        if (drop <= 0.001) move.accuracy = 100.0;

        const bool playedBest = !move.bestUci.isEmpty() &&
                                move.uci.compare(move.bestUci, Qt::CaseInsensitive) == 0;
        if (playedBest) move.quality = MoveQuality::Best;
        else if (drop < 2.0) move.quality = MoveQuality::Excellent;
        else if (drop < 5.0) move.quality = MoveQuality::Good;
        else if (drop < 10.0) move.quality = MoveQuality::Inaccuracy;
        else if (drop < 20.0) move.quality = MoveQuality::Mistake;
        else move.quality = MoveQuality::Blunder;

        if (move.quality == MoveQuality::Inaccuracy) {
            move.nag = 6;
            ++result.inaccuracies[mover];
        } else if (move.quality == MoveQuality::Mistake) {
            move.nag = 2;
            ++result.mistakes[mover];
        } else if (move.quality == MoveQuality::Blunder) {
            move.nag = 4;
            ++result.blunders[mover];
        }

        if (move.nag != 0) {
            const QString label = moveQualityName(move.quality);
            move.comment = QStringLiteral("[ArenaGUI] [%eval %1] [%best %2] %3 (%4)")
                               .arg(formatEvalTag(after))
                               .arg(move.bestSan.isEmpty() ? QStringLiteral("-") : move.bestSan)
                               .arg(label)
                               .arg(tr("loss %1 cp").arg(move.cpLoss));
        }

        accuracySum[mover] += move.accuracy;
        ++accuracyCount[mover];
        lossSum[mover] += move.cpLoss;
        ++lossCount[mover];
        result.moves.push_back(move);
    }

    for (int color = 0; color < 2; ++color) {
        result.accuracy[color] = accuracyCount[color] > 0
                                     ? accuracySum[color] / accuracyCount[color]
                                     : 100.0;
        result.acpl[color] = lossCount[color] > 0
                                 ? qRound(double(lossSum[color]) / lossCount[color])
                                 : 0;
    }
    result.annotatedPgn = buildAnnotatedPgn(result.sourcePgn, result);
    emit progress(result.eval.size(), result.eval.size());
    emit finished();
}

void GameAnalyzer::fail(const QString& message) {
    if (!running_) return;
    running_ = false;
    positionTimer_.stop();
    stopWorker();
    emit failed(message);
}

void GameAnalyzer::stopWorker() {
    if (!worker_) return;
    worker_->quitGracefully();
    worker_->deleteLater();
    worker_ = nullptr;
}

int GameAnalyzer::perPositionTimeoutMs() const {
    if (options_.movetimeMs > 0)
        return std::clamp(options_.movetimeMs * 20, 15000, 120000);
    return std::clamp(10000 + options_.depth * 2000, 15000, 180000);
}

PositionEval GameAnalyzer::terminalEval(const Position& pos) {
    PositionEval eval;
    eval.terminal = true;
    if (!pos.anyLegalMove()) {
        if (pos.inCheck()) {
            eval.mate = true;
            eval.mateIn = pos.stm == WHITE ? -1 : 1;
            eval.cp = eval.mateIn > 0 ? 9990 : -9990;
        }
        return eval;
    }
    if (pos.isDraw()) {
        eval.cp = 0;
        return eval;
    }
    eval.terminal = false;
    return eval;
}

PositionEval GameAnalyzer::evalFromInfo(const EngineInfo& info, int stm) {
    PositionEval eval;
    if (info.hasMate) {
        eval.mate = true;
        eval.mateIn = stm == WHITE ? info.mate : -info.mate;
        const int n = std::min(std::abs(eval.mateIn), 100);
        eval.cp = (eval.mateIn >= 0 ? 1 : -1) * (10000 - n * 10);
    } else {
        eval.cp = stm == WHITE ? info.scoreCp : -info.scoreCp;
    }
    return eval;
}

int GameAnalyzer::cpOf(const PositionEval& eval) {
    return eval.cp;
}

double GameAnalyzer::winPercent(int cp) {
    return 100.0 / (1.0 + std::exp(-0.00368208 * double(cp)));
}

GameAnalysisDialog::GameAnalysisDialog(EngineRegistry* registry, const QString& pgn,
                                       const QString& preferredEngine, QWidget* parent)
    : QDialog(parent), registry_(registry), sourcePgn_(pgn) {
    setWindowTitle(tr("Game analysis"));
    resize(1000, 740);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    auto* settingsBox = new QGroupBox(tr("Analysis settings"), this);
    auto* settings = new QHBoxLayout(settingsBox);
    engineCombo_ = new QComboBox(settingsBox);
    engineCombo_->setMinimumWidth(180);
    if (registry_) {
        for (const EngineProfile& profile : registry_->engines())
            engineCombo_->addItem(profile.name, profile.id);
    }
    const int preferred = engineCombo_->findData(preferredEngine);
    if (preferred >= 0) engineCombo_->setCurrentIndex(preferred);

    limitCombo_ = new QComboBox(settingsBox);
    limitCombo_->addItem(tr("Depth"), 0);
    limitCombo_->addItem(tr("Time per move"), 1);

    depthSpin_ = new QSpinBox(settingsBox);
    depthSpin_->setRange(6, 30);
    depthSpin_->setValue(14);

    timeSpin_ = new QSpinBox(settingsBox);
    timeSpin_->setRange(100, 30000);
    timeSpin_->setSingleStep(100);
    timeSpin_->setValue(500);
    timeSpin_->setSuffix(tr(" ms"));
    timeSpin_->setEnabled(false);

    startBtn_ = new QPushButton(tr("Analyze"), settingsBox);
    startBtn_->setProperty("accent", true);
    stopBtn_ = new QPushButton(tr("Stop"), settingsBox);
    stopBtn_->setEnabled(false);

    settings->addWidget(new QLabel(tr("Engine:"), settingsBox));
    settings->addWidget(engineCombo_, 1);
    settings->addSpacing(8);
    settings->addWidget(new QLabel(tr("Limit:"), settingsBox));
    settings->addWidget(limitCombo_);
    settings->addWidget(depthSpin_);
    settings->addWidget(timeSpin_);
    settings->addSpacing(8);
    settings->addWidget(startBtn_);
    settings->addWidget(stopBtn_);
    root->addWidget(settingsBox);

    progress_ = new QProgressBar(this);
    progress_->setRange(0, 1);
    progress_->setValue(0);
    progress_->setFormat(tr("%v / %m positions"));
    root->addWidget(progress_);
    status_ = new QLabel(tr("Choose the engine and press Analyze."), this);
    status_->setWordWrap(true);
    root->addWidget(status_);

    auto* summaryBox = new QGroupBox(tr("Summary"), this);
    auto* summaryLayout = new QVBoxLayout(summaryBox);
    summary_ = new QLabel(tr("No analysis yet."), summaryBox);
    summary_->setTextFormat(Qt::RichText);
    summary_->setWordWrap(true);
    summaryLayout->addWidget(summary_);
    root->addWidget(summaryBox);

    table_ = new QTableWidget(this);
    table_->setColumnCount(6);
    table_->setHorizontalHeaderLabels({tr("#"), tr("Move"), tr("Eval"), tr("Best"),
                                       tr("Loss"), tr("Verdict")});
    table_->verticalHeader()->setVisible(false);
    // "1..." needs more room than the header text, and ResizeToContents alone
    // clips it to a single character.
    table_->horizontalHeader()->setMinimumSectionSize(52);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setWordWrap(false);
    table_->setMinimumHeight(260);
    root->addWidget(table_, 1);

    buttons_ = new QDialogButtonBox(this);
    copyBtn_ = buttons_->addButton(tr("Copy annotated PGN"), QDialogButtonBox::ActionRole);
    saveBtn_ = buttons_->addButton(tr("Save annotated PGN…"), QDialogButtonBox::ActionRole);
    applyBtn_ = buttons_->addButton(tr("Apply to game"), QDialogButtonBox::ApplyRole);
    buttons_->addButton(QDialogButtonBox::Close);
    root->addWidget(buttons_);

    connect(startBtn_, &QPushButton::clicked, this, &GameAnalysisDialog::startAnalysis);
    connect(stopBtn_, &QPushButton::clicked, this, &GameAnalysisDialog::stopAnalysis);
    connect(copyBtn_, &QPushButton::clicked, this, &GameAnalysisDialog::copyPgn);
    connect(saveBtn_, &QPushButton::clicked, this, &GameAnalysisDialog::savePgn);
    connect(applyBtn_, &QPushButton::clicked, this, [this]() {
        applyRequested_ = true;
        accept();
    });
    connect(buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(limitCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        depthSpin_->setEnabled(!analyzing_ && index == 0);
        timeSpin_->setEnabled(!analyzing_ && index == 1);
    });

    setRunningUi(false);
}

GameAnalysisDialog::~GameAnalysisDialog() = default;

void GameAnalysisDialog::startAnalysis() {
    if (analyzing_) return;
    if (!registry_ || engineCombo_->count() == 0) {
        QMessageBox::warning(this, tr("Game analysis"), tr("No engine is configured."));
        return;
    }
    const EngineProfile* profile = registry_->find(engineCombo_->currentData().toString());
    if (!profile) {
        QMessageBox::warning(this, tr("Game analysis"), tr("The selected engine was not found."));
        return;
    }

    resetAnalyzer();
    analyzer_ = new GameAnalyzer(this);
    connect(analyzer_, &GameAnalyzer::progress, this, &GameAnalysisDialog::onProgress);
    connect(analyzer_, &GameAnalyzer::finished, this, &GameAnalysisDialog::onFinished);
    connect(analyzer_, &GameAnalyzer::failed, this, &GameAnalysisDialog::onFailed);
    connect(analyzer_, &GameAnalyzer::canceled, this, &GameAnalysisDialog::onCanceled);

    result_ = GameAnalysisResult();
    applyRequested_ = false;
    table_->clearContents();
    table_->setRowCount(0);
    summary_->setText(tr("Analyzing…"));
    progress_->setRange(0, 1);
    progress_->setValue(0);
    status_->setText(tr("Starting the engine…"));
    setRunningUi(true);

    GameAnalyzer::Options options;
    if (limitCombo_->currentIndex() == 0) options.depth = depthSpin_->value();
    else options.movetimeMs = timeSpin_->value();

    QString error;
    if (!analyzer_->start(sourcePgn_, *profile, options, &error)) {
        setRunningUi(false);
        status_->setText(tr("Analysis failed."));
        QMessageBox::warning(this, tr("Game analysis"), error);
    }
}

void GameAnalysisDialog::stopAnalysis() {
    if (analyzer_ && analyzer_->isRunning()) analyzer_->cancel();
}

void GameAnalysisDialog::onFinished() {
    if (!analyzer_) return;
    result_ = analyzer_->result();
    fillTable();
    updateSummary();
    const int positions = int(result_.eval.size());
    progress_->setRange(0, std::max(1, positions));
    progress_->setValue(positions);
    status_->setText(tr("Analysis complete: %1 moves.").arg(result_.moves.size()));
    setRunningUi(false);
    resetAnalyzer();
}

void GameAnalysisDialog::onFailed(const QString& message) {
    resetAnalyzer();
    setRunningUi(false);
    status_->setText(tr("Analysis failed."));
    progress_->setValue(0);
    QMessageBox::warning(this, tr("Game analysis"), message);
}

void GameAnalysisDialog::onCanceled() {
    resetAnalyzer();
    setRunningUi(false);
    status_->setText(tr("Analysis stopped."));
    progress_->setValue(0);
    summary_->setText(tr("Analysis stopped."));
    table_->clearContents();
    table_->setRowCount(0);
}

void GameAnalysisDialog::onProgress(int done, int total) {
    if (total > 0) progress_->setRange(0, total);
    progress_->setValue(done);
    if (done < total)
        status_->setText(tr("Analyzed %1 of %2 positions…").arg(done).arg(total));
}

void GameAnalysisDialog::fillTable() {
    table_->setSortingEnabled(false);
    table_->clearContents();
    table_->setRowCount(result_.moves.size());

    for (int i = 0; i < result_.moves.size(); ++i) {
        const AnalyzedMove& move = result_.moves[i];
        const QString number = QString::number(i / 2 + 1) + (i % 2 == 0 ? "." : "...");
        const PositionEval& after = i + 1 < result_.eval.size() ? result_.eval[i + 1] : PositionEval();

        auto* numberItem = new QTableWidgetItem(number);
        auto* moveItem = new QTableWidgetItem(move.san);
        auto* evalItem = new QTableWidgetItem(formatEvalText(after));
        auto* bestItem = new QTableWidgetItem(move.bestSan.isEmpty() ? QStringLiteral("-") : move.bestSan);
        auto* lossItem = new QTableWidgetItem(move.cpLoss >= 1000 ? QStringLiteral("1000+")
                                                                  : QString::number(move.cpLoss));
        auto* verdictItem = new QTableWidgetItem(moveQualityName(move.quality));
        for (QTableWidgetItem* item : {numberItem, moveItem, evalItem, bestItem, lossItem, verdictItem})
            item->setTextAlignment(Qt::AlignCenter);

        QColor background;
        QColor foreground;
        switch (move.quality) {
        case MoveQuality::Best:
            foreground = QColor("#7ec88c");
            break;
        case MoveQuality::Excellent:
            foreground = QColor("#9ed4a8");
            break;
        case MoveQuality::Good:
            break;
        case MoveQuality::Inaccuracy:
            background = QColor(242, 196, 106, 38);
            foreground = QColor("#f2c46a");
            break;
        case MoveQuality::Mistake:
            background = QColor(239, 128, 120, 48);
            foreground = QColor("#ef8078");
            break;
        case MoveQuality::Blunder:
            background = QColor(214, 69, 69, 80);
            foreground = QColor("#ff7b72");
            break;
        }
        for (QTableWidgetItem* item : {numberItem, moveItem, evalItem, bestItem, lossItem, verdictItem}) {
            if (background.isValid()) item->setBackground(background);
        }
        if (foreground.isValid()) verdictItem->setForeground(foreground);
        verdictItem->setToolTip(move.comment.isEmpty()
                                    ? tr("Eval %1, loss %2 cp, best %3")
                                          .arg(formatEvalText(after))
                                          .arg(move.cpLoss)
                                          .arg(move.bestSan.isEmpty() ? QStringLiteral("-") : move.bestSan)
                                    : move.comment);

        table_->setItem(i, 0, numberItem);
        table_->setItem(i, 1, moveItem);
        table_->setItem(i, 2, evalItem);
        table_->setItem(i, 3, bestItem);
        table_->setItem(i, 4, lossItem);
        table_->setItem(i, 5, verdictItem);
        table_->setRowHeight(i, 26);
    }
    table_->scrollToTop();
}

void GameAnalysisDialog::updateSummary() {
    const QString accuracy = tr("<b>Accuracy:</b> White %1% · Black %2%")
                                 .arg(QString::number(result_.accuracy[WHITE], 'f', 1))
                                 .arg(QString::number(result_.accuracy[BLACK], 'f', 1));
    const QString loss = tr("<b>Average loss:</b> %1 cp · %2 cp")
                             .arg(result_.acpl[WHITE])
                             .arg(result_.acpl[BLACK]);
    const QString counts = tr("<b>Inaccuracies:</b> %1 · %2 &nbsp;&nbsp; "
                              "<b>Mistakes:</b> %3 · %4 &nbsp;&nbsp; "
                              "<b>Blunders:</b> %5 · %6")
                               .arg(result_.inaccuracies[WHITE])
                               .arg(result_.inaccuracies[BLACK])
                               .arg(result_.mistakes[WHITE])
                               .arg(result_.mistakes[BLACK])
                               .arg(result_.blunders[WHITE])
                               .arg(result_.blunders[BLACK]);
    summary_->setText(accuracy + QStringLiteral("<br/>") + loss + QStringLiteral("<br/>") + counts);
}

void GameAnalysisDialog::setRunningUi(bool running) {
    analyzing_ = running;
    startBtn_->setEnabled(!running && engineCombo_->count() > 0);
    stopBtn_->setEnabled(running);
    engineCombo_->setEnabled(!running);
    limitCombo_->setEnabled(!running);
    depthSpin_->setEnabled(!running && limitCombo_->currentIndex() == 0);
    timeSpin_->setEnabled(!running && limitCombo_->currentIndex() == 1);
    copyBtn_->setEnabled(!running && result_.valid && !result_.annotatedPgn.isEmpty());
    saveBtn_->setEnabled(!running && result_.valid && !result_.annotatedPgn.isEmpty());
    applyBtn_->setEnabled(!running && result_.valid);
}

void GameAnalysisDialog::copyPgn() {
    if (!result_.valid || result_.annotatedPgn.isEmpty()) return;
    QApplication::clipboard()->setText(result_.annotatedPgn);
    status_->setText(tr("Annotated PGN copied to the clipboard."));
}

void GameAnalysisDialog::savePgn() {
    if (!result_.valid || result_.annotatedPgn.isEmpty()) return;
    const QString path = QFileDialog::getSaveFileName(this, tr("Save annotated PGN"),
                                                      QStringLiteral("analysis.pgn"),
                                                      tr("PGN (*.pgn);;All (*)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Game analysis"), tr("Cannot write %1").arg(path));
        return;
    }
    file.write(result_.annotatedPgn.toUtf8());
    file.close();
    status_->setText(tr("Annotated PGN saved to %1").arg(path));
}

bool GameAnalysisDialog::confirmClose() {
    if (!analyzer_ || !analyzer_->isRunning()) return true;
    return QMessageBox::question(this, tr("Game analysis"),
                                 tr("The analysis is still running. Stop it and close?"),
                                 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

void GameAnalysisDialog::closeEvent(QCloseEvent* event) {
    if (!confirmClose()) {
        event->ignore();
        return;
    }
    if (analyzer_ && analyzer_->isRunning()) analyzer_->cancel();
    QDialog::closeEvent(event);
}

void GameAnalysisDialog::reject() {
    if (!confirmClose()) return;
    if (analyzer_ && analyzer_->isRunning()) analyzer_->cancel();
    QDialog::reject();
}

void GameAnalysisDialog::resetAnalyzer() {
    if (analyzer_) {
        analyzer_->deleteLater();
        analyzer_ = nullptr;
    }
}

} // namespace arena

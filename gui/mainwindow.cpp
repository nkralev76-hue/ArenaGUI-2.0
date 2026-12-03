#include "mainwindow.h"
#include "dialogs/dialogs.h"
#include "gameanalysis.h"
#include "piecepainter.h"
#include "livepgn.h"
#include "openings.h"
#include "theme.h"
#include "tournamentstats.h"
#include "updatechecker.h"
#include "../engine/eval.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QSignalBlocker>
#include <QClipboard>
#include <QDir>
#include <QPainter>
#include <QPointer>
#include <QTextStream>
#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QDateTime>
#include <QDesktopServices>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QScreen>
#include <QSoundEffect>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QListWidget>
#include <QTableWidget>
#include <QTimer>
#include <QDebug>
#include <QToolBar>
#include <QMenu>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QLineEdit>
#include <QtMath>
#include <algorithm>
#include <functional>
#include <memory>

namespace arena {

namespace {

QIcon makeIcon(const QString& glyph, const QColor& color = QColor("#e6ecf5")) {
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    QFont f("Segoe UI Symbol");
    f.setPixelSize(34);
    f.setBold(true);
    p.setFont(f);
    p.setPen(color);
    p.drawText(pm.rect(), Qt::AlignCenter, glyph);
    return QIcon(pm);
}

QString writeTone(const QString& name, double freq, int ms, QObject* parent) {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    if (dir.isEmpty()) return {};
    QDir().mkpath(dir);
    const QString path = QDir(dir).filePath("arenagui-" + name + ".wav");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return {};
    const int rate = 22050;
    const int samples = rate * ms / 1000;
    QByteArray data;
    data.reserve(samples * 2 + 44);
    auto put32 = [&data](quint32 v) { data.append(char(v & 0xff)).append(char((v >> 8) & 0xff)).append(char((v >> 16) & 0xff)).append(char((v >> 24) & 0xff)); };
    auto put16 = [&data](quint16 v) { data.append(char(v & 0xff)).append(char((v >> 8) & 0xff)); };
    data.append("RIFF");
    put32(quint32(samples * 2 + 36));
    data.append("WAVEfmt ");
    put32(16);
    put16(1);
    put16(1);
    put32(rate);
    put32(rate * 2);
    put16(2);
    put16(16);
    data.append("data");
    put32(quint32(samples * 2));
    for (int i = 0; i < samples; ++i) {
        const double t = double(i) / rate;
        const double env = std::exp(-t * 22.0);
        const double v = std::sin(2 * M_PI * freq * t) * env * 0.35;
        put16(quint16(32767 * v) & 0xffff);
    }
    f.write(data);
    f.close();
    Q_UNUSED(parent);
    return path;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      // The explicit format keeps the settings store switchable: the selftest
      // redirects it to a throwaway INI file, normal runs use the native store.
      settings_(QSettings::defaultFormat(), QSettings::UserScope, "ArenaGUI", "ArenaGUI") {
    setWindowTitle(tr("ArenaGUI %1 - Chess Arena")
                       .arg(QCoreApplication::applicationVersion()));
    zob::init();
    eval::init();

    registry_ = new EngineRegistry(this);
    registry_->load();
    ensureBundledEngine();

    game_ = new Game(this);
    game_->newGame();
    game_->setMode(GameMode::HumanVsHuman);

    buildUi();
    buildActions();
    buildMenus();
    buildToolBar();
    buildDocks();

    const QString toneMove = writeTone("move", 520, 70, this);
    const QString toneCapture = writeTone("capture", 300, 110, this);
    if (!toneMove.isEmpty()) {
        moveSound_ = new QSoundEffect(this);
        moveSound_->setSource(QUrl::fromLocalFile(toneMove));
        moveSound_->setVolume(0.35);
    }
    if (!toneCapture.isEmpty()) {
        captureSound_ = new QSoundEffect(this);
        captureSound_->setSource(QUrl::fromLocalFile(toneCapture));
        captureSound_->setVolume(0.4);
    }

    connect(game_, &Game::moved, this, &MainWindow::onGameMoved);
    connect(game_, &Game::positionChanged, this, &MainWindow::onPositionChanged);
    connect(game_, &Game::clockChanged, this, &MainWindow::updateClocks);
    connect(game_, &Game::flagFell, this, [this](int color) {
        if (!gameInProgress_ || game_->finished()) return;
        if (color == WHITE) game_->forceResult(GameResult::BlackWin, tr("White ran out of time"));
        else game_->forceResult(GameResult::WhiteWin, tr("Black ran out of time"));
    });
    connect(game_, &Game::gameEnded, this, [this](GameResult r, const QString& reason) {
        gameInProgress_ = false;
        clearRecovery();
        board_->setInteractive(false);
        if (whiteEngine_) whiteEngine_->stop();
        if (blackEngine_) blackEngine_->stop();
        const QString text = r == GameResult::WhiteWin ? tr("1-0 · %1").arg(reason)
                             : r == GameResult::BlackWin ? tr("0-1 · %1").arg(reason)
                                                         : tr("½-½ · %1").arg(reason);
        flashResult(text, r != GameResult::Draw || true);
        moveList_->refresh();
    });

    connect(registry_, &EngineRegistry::changed, this, &MainWindow::refreshEngineCombos);
    refreshEngineCombos();
    loadSettings();
    boardFromGame();
    updateTurnIndicator();
    setStatusText(tr("Ready — press New Game (Ctrl+N) to start."));

    // Autosave once a second while a game is active. The file is written only
    // when something changed (or a clock is running), and QSaveFile keeps a
    // power loss from leaving a truncated snapshot behind.
    recoveryTimer_ = new QTimer(this);
    recoveryTimer_->setInterval(1000);
    connect(recoveryTimer_, &QTimer::timeout, this, [this]() {
        if (restoringRecovery_ || !gameInProgress_ || game_->finished()) return;
        if (recoveryDirty_ || game_->clockRunning()) saveRecovery();
    });
    recoveryTimer_->start();

    // Wait for the window to appear before a modal restore prompt. If there is
    // no unfinished game, keep the old behaviour of reopening the last PGN.
    QTimer::singleShot(0, this, [this]() {
        if (!maybeRestoreRecovery()) restoreLastPgnDb();
    });
    QTimer::singleShot(3000, this, &MainWindow::maybeAutoCheckUpdates);

    // Automated runs end with QApplication::quit(), which skips closeEvent().
    // Clear their snapshot on the way out so a test cannot leave a prompt for
    // the next interactive start. A force-killed process still keeps the file,
    // which is exactly what the crash test needs.
    const QStringList runArgs = QCoreApplication::arguments();
    const QStringList automatedFlags = {QStringLiteral("--selftest"), QStringLiteral("--tourtest"),
                                        QStringLiteral("--autoplay"), QStringLiteral("--screenshot")};
    for (const QString& flag : automatedFlags) {
        if (runArgs.contains(flag)) {
            connect(qApp, &QCoreApplication::aboutToQuit, this, &MainWindow::clearRecovery);
            break;
        }
    }
}

MainWindow::~MainWindow() {
    stopAll();
}

void MainWindow::ensureBundledEngine() {
    registry_->ensureDefaults();
    refreshEngineCombos();
}

// ------------------------------------------------------------------ UI build
void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(10, 6, 10, 8);
    root->setSpacing(6);

    auto* topRow = new QHBoxLayout();
    blackClock_ = new ClockWidget(central);
    blackClock_->setPlayerName(tr("Black"));
    topRow->addWidget(blackClock_);
    topRow->addStretch();
    evalLabel_ = new QLabel(tr("0.00"), central);
    evalLabel_->setStyleSheet("font-family:Consolas,monospace;font-weight:700;color:#9aa7b8;");
    topRow->addWidget(evalLabel_);
    root->addLayout(topRow);

    auto* boardRow = new QHBoxLayout();
    boardRow->setSpacing(8);
    evalBar_ = new EvalBar(central);
    boardRow->addWidget(evalBar_);
    board_ = new BoardView(central);
    board_->setStatusTip(tr("Wheel: zoom board · Middle-drag: pan when zoomed in · Middle double-click: reset view"));
    boardRow->addWidget(board_, 1);
    root->addLayout(boardRow, 1);

    auto* bottomRow = new QHBoxLayout();
    whiteClock_ = new ClockWidget(central);
    whiteClock_->setPlayerName(tr("White"));
    bottomRow->addWidget(whiteClock_);
    openingLabel_ = new QLabel(central);
    openingLabel_->setStyleSheet("color:#8d9aab;font-style:italic;font-weight:600;");
    openingLabel_->setVisible(false);
    bottomRow->addSpacing(14);
    bottomRow->addWidget(openingLabel_);
    bottomRow->addStretch();
    turnLabel_ = new QLabel(tr("White to move"), central);
    turnLabel_->setStyleSheet("color:#a9b6c7;font-weight:600;");
    bottomRow->addWidget(turnLabel_);
    root->addLayout(bottomRow);

    setCentralWidget(central);

    statusLabel_ = new QLabel(this);
    statusBar()->addWidget(statusLabel_, 1);

    connect(board_, &BoardView::moveRequested, this, &MainWindow::onBoardMove);
    connect(board_, &BoardView::boardContextMenuRequested, this, [this](const QPoint& pos) {
        QMenu menu(this);
        QAction* flipAct = menu.addAction(tr("Flip board"));
        QAction* copyFenAct = menu.addAction(tr("Copy FEN"));
        QAction* copyPgnAct = menu.addAction(tr("Copy PGN"));
        menu.addSeparator();
        QAction* clearArrowsAct = menu.addAction(tr("Clear drawn arrows/highlights"));
        QAction* resetViewAct = menu.addAction(tr("Reset board view"));
        QAction* chosen = menu.exec(pos);
        if (!chosen) return;
        if (chosen == flipAct) { board_->setFlipped(!board_->flipped()); }
        else if (chosen == copyFenAct) { QApplication::clipboard()->setText(game_->fen()); setStatusText(tr("FEN copied.")); }
        else if (chosen == copyPgnAct) { QApplication::clipboard()->setText(game_->pgn()); setStatusText(tr("PGN copied to clipboard.")); }
        else if (chosen == clearArrowsAct) { board_->clearUserAnnotations(); board_->clearArrows(); }
        else if (chosen == resetViewAct) { board_->resetView(); }
    });
    connect(board_, &BoardView::selectionChanged, this, [this](int) {});
}

void MainWindow::buildActions() {
    auto make = [this](const QString& text, const QString& glyph, const QKeySequence& key, auto slot) {
        auto* a = new QAction(makeIcon(glyph), text, this);
        if (!key.isEmpty()) a->setShortcut(key);
        connect(a, &QAction::triggered, this, slot);
        return a;
    };

    auto* newAct = make(tr("&New game…"), "♟", QKeySequence::New, [this]() { newGameDialog(); });
    auto* undoAct = make(tr("&Undo"), "↶", QKeySequence::Undo, [this]() {
        if (!gameInProgress_) return;
        if (whiteEngine_) whiteEngine_->stop();
        if (blackEngine_) blackEngine_->stop();
        pendingEngineSide_ = -1;
        const bool engineToMove = !whiteHuman_ || !blackHuman_;
        game_->undo();
        if (engineToMove && gameInProgress_ && !humanFlagForSide(game_->position().stm)) game_->undo();
        moveList_->refresh();
        updateTurnIndicator();
        maybeStartEngine();
    });
    gameActions_ << newAct << undoAct;

    auto* flipAct = new QAction(makeIcon("⇅"), tr("&Flip board"), this);
    flipAct->setShortcut(QKeySequence("Ctrl+F"));
    connect(flipAct, &QAction::triggered, this, [this]() {
        board_->setFlipped(!board_->flipped());
        evalBar_->setFlipped(board_->flipped());
    });

    auto* firstAct = new QAction(makeIcon("⏮"), tr("&First move"), this);
    firstAct->setShortcut(QKeySequence("Home"));
    connect(firstAct, &QAction::triggered, this, &MainWindow::goToFirstPly);
    auto* prevAct = new QAction(makeIcon("⏪"), tr("&Previous move"), this);
    prevAct->setShortcut(QKeySequence("Left"));
    connect(prevAct, &QAction::triggered, this, &MainWindow::goToPrevPly);
    auto* nextAct = new QAction(makeIcon("⏩"), tr("&Next move"), this);
    nextAct->setShortcut(QKeySequence("Right"));
    connect(nextAct, &QAction::triggered, this, &MainWindow::goToNextPly);
    auto* lastAct = new QAction(makeIcon("⏭"), tr("&Last move"), this);
    lastAct->setShortcut(QKeySequence("End"));
    connect(lastAct, &QAction::triggered, this, &MainWindow::goToLastPly);

    auto* resignAct = new QAction(makeIcon("⚑", QColor("#ef8078")), tr("&Resign"), this);
    connect(resignAct, &QAction::triggered, this, [this]() { resignSide(game_->position().stm); });
    auto* drawAct = new QAction(makeIcon("½"), tr("Offer &draw"), this);
    connect(drawAct, &QAction::triggered, this, &MainWindow::offerDraw);

    auto* copyFenAct = new QAction(tr("Copy &FEN"), this);
    copyFenAct->setShortcut(QKeySequence("Ctrl+Shift+C"));
    connect(copyFenAct, &QAction::triggered, this, &MainWindow::copyFen);
    auto* pasteFenAct = new QAction(tr("&Paste FEN / position…"), this);
    pasteFenAct->setShortcut(QKeySequence("Ctrl+Shift+V"));
    connect(pasteFenAct, &QAction::triggered, this, &MainWindow::pasteFen);
    auto* copyPgnAct = new QAction(tr("Copy P&GN"), this);
    connect(copyPgnAct, &QAction::triggered, this, [this]() {
        QApplication::clipboard()->setText(game_->pgn());
        setStatusText(tr("PGN copied to clipboard."));
    });
    auto* loadPgnAct = new QAction(tr("&Load PGN…"), this);
    loadPgnAct->setShortcut(QKeySequence("Ctrl+Shift+O"));
    connect(loadPgnAct, &QAction::triggered, this, &MainWindow::loadPgnDialog);
    auto* savePgnAct = new QAction(tr("&Save PGN…"), this);
    savePgnAct->setShortcut(QKeySequence("Ctrl+S"));
    connect(savePgnAct, &QAction::triggered, this, &MainWindow::savePgnDialog);
    auto* analyzeGameAct = new QAction(makeIcon("📊", QColor("#8fc7ff")), tr("Analyze &game…"), this);
    analyzeGameAct->setShortcut(QKeySequence("Ctrl+Shift+A"));
    analyzeGameAct->setToolTip(tr("Evaluate every move, show the mistakes and export an annotated PGN"));
    connect(analyzeGameAct, &QAction::triggered, this, &MainWindow::analyzeGame);
    setProperty("analyzeGameAct", QVariant::fromValue(analyzeGameAct));
    prevGameAct_ = new QAction(tr("&Previous game in database"), this);
    prevGameAct_->setShortcut(QKeySequence("Ctrl+Left"));
    connect(prevGameAct_, &QAction::triggered, this, &MainWindow::loadPrevDbGame);
    nextGameAct_ = new QAction(tr("&Next game in database"), this);
    nextGameAct_->setShortcut(QKeySequence("Ctrl+Right"));
    connect(nextGameAct_, &QAction::triggered, this, &MainWindow::loadNextDbGame);
    auto* quitAct = new QAction(tr("E&xit"), this);
    quitAct->setShortcut(QKeySequence::Quit);
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

    auto* engineMgrAct = new QAction(makeIcon("⚙"), tr("&Engine manager…"), this);
    connect(engineMgrAct, &QAction::triggered, this, [this]() {
        EngineManagerDialog dlg(registry_, this);
        dlg.exec();
    });
    auto* analyseAct = new QAction(makeIcon("🔎", QColor("#8fc7ff")), tr("&Analysis mode"), this);
    analyseAct->setCheckable(true);
    analyseAct->setShortcut(QKeySequence("F4"));
    connect(analyseAct, &QAction::toggled, this, &MainWindow::toggleAnalysis);
    analyseAction_ = analyseAct;
    auto* hintAct = new QAction(makeIcon("⚡", QColor("#f2c46a")), tr("&Hint"), this);
    hintAct->setShortcut(QKeySequence("H"));
    connect(hintAct, &QAction::triggered, this, &MainWindow::showHint);
    auto* playEngineAct = new QAction(makeIcon("▶", QColor("#8fc7ff")), tr("&Play engine move"), this);
    playEngineAct->setShortcut(QKeySequence("Ctrl+Shift+M"));
    playEngineAct->setToolTip(tr("Play the best move suggested by analysis for the side to move"));
    connect(playEngineAct, &QAction::triggered, this, &MainWindow::playEngineMove);

    auto* tourAct = new QAction(makeIcon("🏆"), tr("&Tournament…"), this);
    tourAct->setShortcut(QKeySequence("Ctrl+T"));
    connect(tourAct, &QAction::triggered, this, &MainWindow::startTournament);
    auto* stopTourAct = new QAction(makeIcon("■", QColor("#ff9b9b")), tr("&Stop tournament"), this);
    connect(stopTourAct, &QAction::triggered, this, &MainWindow::stopTournament);

    auto* resetLayoutAct = make(tr("Reset &panel layout"), "▦", QKeySequence("Ctrl+Shift+L"),
                                [this]() { resetPanelLayout(); });
    resetLayoutAct->setStatusTip(tr("Restore the default panel positions and visibility"));
    resetLayoutAct->setToolTip(tr("Reset panel layout (Ctrl+Shift+L)"));
    resetLayoutAction_ = resetLayoutAct;

    auto* themeAct = new QAction(makeIcon("🎨"), tr("&Appearance…"), this);
    connect(themeAct, &QAction::triggered, this, [this]() {
        ThemeDialog dlg(this);
        dlg.setBoardThemeId(boardThemeId_);
        dlg.setPieceSetId(pieceSetId_);
        dlg.setCustomPieceSetDir(customPieceDir_);
        dlg.setUiStyle(uiMode_);
        dlg.setShowCoords(showCoords_);
        dlg.setShowLegal(showLegal_);
        dlg.setAnimate(animEnabled_);
        dlg.setBlindfold(blindfold_);
        dlg.setPieceScale(pieceScale_);
        if (dlg.exec() != QDialog::Accepted) {
            setCustomPieceSetDir(customPieceDir_); // drop any folder previewed in the dialog
            board_->update();
            return;
        }
        boardThemeId_ = dlg.boardThemeId();
        board_->setThemeId(boardThemeId_);
        pieceSetId_ = dlg.pieceSetId();
        customPieceDir_ = dlg.customPieceSetDir();
        setCustomPieceSetDir(customPieceDir_);
        board_->setPieceSetId(pieceSetId_);
        setUiMode(dlg.uiStyle());
        coordsAction_->setChecked(dlg.showCoords());
        legalAction_->setChecked(dlg.showLegal());
        animAction_->setChecked(dlg.animate());
        if (blindfoldAction_) blindfoldAction_->setChecked(dlg.blindfold());
        else { blindfold_ = dlg.blindfold(); board_->setBlindfold(blindfold_); }
        pieceScale_ = dlg.pieceScale();
        board_->setPieceSetScale(pieceScale_ / 100.0);
        saveSettings();
    });
    auto* updateAct = new QAction(tr("Check for &updates…"), this);
    connect(updateAct, &QAction::triggered, this, [this]() { checkForUpdates(true); });
    auto* aboutAct = new QAction(tr("&About ArenaGUI"), this);
    connect(aboutAct, &QAction::triggered, this, [this]() { AboutDialog(this).exec(); });

    auto* coordsAct = new QAction(tr("Show &coordinates"), this);
    coordsAct->setCheckable(true);
    coordsAct->setChecked(true);
    connect(coordsAct, &QAction::toggled, this, [this](bool on) {
        showCoords_ = on;
        board_->setShowCoordinates(on);
        saveSettings();
    });
    coordsAction_ = coordsAct;
    auto* blindfoldAct = new QAction(tr("&Blindfold mode (hide pieces)"), this);
    blindfoldAct->setCheckable(true);
    blindfoldAct->setChecked(false);
    connect(blindfoldAct, &QAction::toggled, this, [this](bool on) {
        blindfold_ = on;
        board_->setBlindfold(on);
        saveSettings();
    });
    blindfoldAction_ = blindfoldAct;
    auto* legalAct = new QAction(tr("Show &legal moves"), this);
    legalAct->setCheckable(true);
    legalAct->setChecked(true);
    connect(legalAct, &QAction::toggled, this, [this](bool on) {
        showLegal_ = on;
        board_->setShowLegalMoves(on);
        saveSettings();
    });
    legalAction_ = legalAct;
    auto* animAct = new QAction(tr("&Animate moves"), this);
    animAct->setCheckable(true);
    animAct->setChecked(true);
    connect(animAct, &QAction::toggled, this, [this](bool on) { animEnabled_ = on; saveSettings(); });
    animAction_ = animAct;
    auto* soundAct = new QAction(tr("&Sound"), this);
    soundAct->setCheckable(true);
    soundAct->setChecked(true);
    soundAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_M));
    soundAct->setShortcutContext(Qt::ApplicationShortcut);
    soundAct->setToolTip(tr("Sound on/off (Ctrl+M)"));
    connect(soundAct, &QAction::toggled, this, [this](bool on) {
        soundEnabled_ = on;
        if (!on) {
            if (moveSound_) moveSound_->stop();
            if (captureSound_) captureSound_->stop();
        }
        saveSettings();
    });
    soundAction_ = soundAct;

    // Experimental panels inside the ENGINES dock (can be hidden again).
    auto* evalGraphAct = new QAction(tr("Eval &graph"), this);
    evalGraphAct->setCheckable(true);
    evalGraphAct->setChecked(true);
    connect(evalGraphAct, &QAction::toggled, this, [this](bool on) {
        setPanelVisible(evalGraph_, on);
        saveSettings();
    });
    evalGraphAct_ = evalGraphAct;

    auto* capturedAct = new QAction(tr("&Captured pieces"), this);
    capturedAct->setCheckable(true);
    capturedAct->setChecked(true);
    connect(capturedAct, &QAction::toggled, this, [this](bool on) {
        setPanelVisible(captured_, on);
        saveSettings();
    });
    capturedAct_ = capturedAct;

    auto* statsAct = new QAction(tr("Engine &info panel"), this);
    statsAct->setCheckable(true);
    statsAct->setChecked(true);
    connect(statsAct, &QAction::toggled, this, [this](bool on) {
        setPanelVisible(engineStats_, on);
        saveSettings();
    });
    statsAct_ = statsAct;

    // keep action pointers in the class
    setProperty("newAct", QVariant::fromValue(newAct));
    gameActions_ << resignAct << drawAct << loadPgnAct << savePgnAct << copyFenAct << copyPgnAct
                 << firstAct << prevAct << nextAct << lastAct;
    engineActions_ << engineMgrAct << analyseAct << hintAct << playEngineAct;
    setProperty("tourAct", QVariant::fromValue(tourAct));
    setProperty("stopTourAct", QVariant::fromValue(stopTourAct));
    setProperty("resetLayoutAct", QVariant::fromValue(resetLayoutAct));
    setProperty("themeAct", QVariant::fromValue(themeAct));
    setProperty("updateAct", QVariant::fromValue(updateAct));
    setProperty("aboutAct", QVariant::fromValue(aboutAct));
    setProperty("playEngineAct", QVariant::fromValue(playEngineAct));
    setProperty("flipAct", QVariant::fromValue(flipAct));
    setProperty("quitAct", QVariant::fromValue(quitAct));
    setProperty("copyPgnAct", QVariant::fromValue(copyPgnAct));
    setProperty("pasteFenAct", QVariant::fromValue(pasteFenAct));
    setProperty("coordsAct", QVariant::fromValue(coordsAct));
    setProperty("blindfoldAct", QVariant::fromValue(blindfoldAct));
    setProperty("legalAct", QVariant::fromValue(legalAct));
    setProperty("animAct", QVariant::fromValue(animAct));
    setProperty("soundAct", QVariant::fromValue(soundAct));
    setProperty("evalGraphAct", QVariant::fromValue(evalGraphAct));
    setProperty("capturedAct", QVariant::fromValue(capturedAct));
    setProperty("statsAct", QVariant::fromValue(statsAct));
}

void MainWindow::buildMenus() {
    auto* gameMenu = menuBar()->addMenu(tr("&Game"));
    gameMenu->addAction(property("newAct").value<QAction*>());
    gameMenu->addAction(gameActions_.value(1));
    gameMenu->addSeparator();
    gameMenu->addAction(property("flipAct").value<QAction*>());
    gameMenu->addAction(property("pasteFenAct").value<QAction*>());
    gameMenu->addAction(gameActions_.value(2));
    gameMenu->addAction(gameActions_.value(3));
    gameMenu->addAction(prevGameAct_);
    gameMenu->addAction(nextGameAct_);
    gameMenu->addSeparator();
    gameMenu->addAction(gameActions_.value(4));
    gameMenu->addAction(property("copyPgnAct").value<QAction*>());
    gameMenu->addAction(gameActions_.value(6));
    gameMenu->addAction(gameActions_.value(5));
    gameMenu->addAction(property("analyzeGameAct").value<QAction*>());
    gameMenu->addSeparator();
    gameMenu->addAction(property("quitAct").value<QAction*>());

    auto* engineMenu = menuBar()->addMenu(tr("&Engine"));
    engineMenu->addAction(property("tourAct").value<QAction*>());
    engineMenu->addAction(property("stopTourAct").value<QAction*>());
    engineMenu->addSeparator();
    engineMenu->addAction(engineActions_.value(0));
    engineMenu->addAction(engineActions_.value(1));
    engineMenu->addAction(engineActions_.value(2));
    engineMenu->addAction(engineActions_.value(3));
    engineMenu->addSeparator();
    auto* bookAct = engineMenu->addAction(tr("Opening book from PGN…"));
    connect(bookAct, &QAction::triggered, this, &MainWindow::choosePgnBook);
    clearBookAct_ = engineMenu->addAction(tr("Clear opening book"));
    clearBookAct_->setEnabled(false);
    connect(clearBookAct_, &QAction::triggered, this, &MainWindow::clearPgnBook);
    auto* bookDepthAct = engineMenu->addAction(tr("Opening book depth…"));
    connect(bookDepthAct, &QAction::triggered, this, [this]() {
        bool ok = false;
        const int d = QInputDialog::getInt(this, tr("Opening book depth"), tr("Maximum plies to read from each PGN game:"), pgnBookPlies_, 1, 200, 1, &ok);
        if (!ok) return;
        pgnBookPlies_ = d;
        settings_.setValue("pgnBookPlies", pgnBookPlies_);
        if (!pgnBookPath_.isEmpty()) {
            QString err;
            if (pgnBook_.loadFile(pgnBookPath_, pgnBookPlies_, &err)) {
                setStatusText(tr("PGN book reloaded: %1 — %2 games, %3 positions (depth %4 plies).").arg(QFileInfo(pgnBookPath_).fileName()).arg(pgnBook_.gameCount()).arg(pgnBook_.entryCount()).arg(pgnBookPlies_));
            } else {
                setStatusText(tr("Opening book reload failed: %1").arg(err.isEmpty() ? tr("no positions found") : err));
            }
        } else {
            setStatusText(tr("Opening book depth set to %1 plies.").arg(pgnBookPlies_));
        }
    });
    auto* bookReloadAct = engineMenu->addAction(tr("Reload opening book"));
    connect(bookReloadAct, &QAction::triggered, this, [this]() {
        if (pgnBookPath_.isEmpty()) { setStatusText(tr("No opening book loaded.")); return; }
        QString err;
        if (pgnBook_.loadFile(pgnBookPath_, pgnBookPlies_, &err)) {
            setStatusText(tr("PGN book reloaded: %1 — %2 games, %3 positions (depth %4 plies).").arg(QFileInfo(pgnBookPath_).fileName()).arg(pgnBook_.gameCount()).arg(pgnBook_.entryCount()).arg(pgnBookPlies_));
        } else {
            setStatusText(tr("Opening book reload failed: %1").arg(err.isEmpty() ? tr("no positions found") : err));
        }
    });
    engineMenu->addSeparator();
    auto* polyLoadAct = engineMenu->addAction(tr("Load Polyglot book (.bin)…"));
    connect(polyLoadAct, &QAction::triggered, this, [this]() {
        const QString start = polyglotBookPath_.isEmpty() ? QString() : QFileInfo(polyglotBookPath_).absolutePath();
        const QString path = QFileDialog::getOpenFileName(this, tr("Load Polyglot book"), start, tr("Polyglot book (*.bin);;All files (*)"));
        if (path.isEmpty()) return;
        std::string err;
        if (polyglotBook_.loadFile(path.toStdString(), &err)) {
            polyglotBookPath_ = path;
            setStatusText(tr("Polyglot book loaded: %1 (%2 entries).").arg(QFileInfo(path).fileName()).arg((qulonglong)polyglotBook_.entryCount()));
        } else {
            setStatusText(tr("Polyglot book failed: %1").arg(QString::fromStdString(err)));
        }
    });
    auto* polyClearAct = engineMenu->addAction(tr("Clear Polyglot book"));
    connect(polyClearAct, &QAction::triggered, this, [this]() {
        polyglotBook_.clear();
        polyglotBookPath_.clear();
        setStatusText(tr("Polyglot book cleared."));
    });
    engineMenu->addSeparator();
    auto* tbAct = engineMenu->addAction(tr("Syzygy tablebases path…"));
    connect(tbAct, &QAction::triggered, this, [this]() {
        QSettings st(QSettings::defaultFormat(), QSettings::UserScope, "ArenaGUI", "ArenaGUI");
        const QString cur = st.value("syzygyPath").toString();
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Choose Syzygy tablebases folder"), cur);
        if (dir.isEmpty()) return;
        st.setValue("syzygyPath", dir);
        setStatusText(tr("Syzygy tablebases path set: %1").arg(QDir::toNativeSeparators(dir)));
    });
    auto* tbClearAct = engineMenu->addAction(tr("Clear Syzygy tablebases path"));
    connect(tbClearAct, &QAction::triggered, this, [this]() {
        QSettings st(QSettings::defaultFormat(), QSettings::UserScope, "ArenaGUI", "ArenaGUI");
        st.remove("syzygyPath");
        setStatusText(tr("Syzygy tablebases path cleared."));
    });
    auto* epdAct = engineMenu->addAction(tr("EPD test suite…"));
    connect(epdAct, &QAction::triggered, this, [this]() { EpdTestDialog(registry_, this).exec(); });

    auto* viewMenu = menuBar()->addMenu(tr("&View"));
    viewMenu_ = viewMenu;
    viewMenu->addAction(property("coordsAct").value<QAction*>());
    viewMenu->addAction(property("blindfoldAct").value<QAction*>());
    viewMenu->addAction(property("legalAct").value<QAction*>());
    viewMenu->addAction(property("animAct").value<QAction*>());
    viewMenu->addAction(property("soundAct").value<QAction*>());
    viewMenu->addSeparator();
    viewMenu->addAction(property("evalGraphAct").value<QAction*>());
    viewMenu->addAction(property("capturedAct").value<QAction*>());
    viewMenu->addAction(property("statsAct").value<QAction*>());
    viewMenu->addSeparator();
    viewMenu->addAction(property("themeAct").value<QAction*>());
    viewMenu->addSeparator();

    // Language choice is applied at startup by main(); a restart is the safest
    // way to retranslate every already-created widget.
    auto* langMenu = viewMenu->addMenu(tr("&Language"));
    auto* langGroup = new QActionGroup(this);
    langGroup->setExclusive(true);
    QSettings uiSettings(QSettings::defaultFormat(), QSettings::UserScope, "ArenaGUI", "ArenaGUI");
    const QString currentLang = uiSettings.value("ui/language", "bg").toString().trimmed().toLower();
    auto addLanguage = [&](const QString& code, const QString& label) {
        QAction* act = langMenu->addAction(label);
        act->setCheckable(true);
        act->setChecked(currentLang == code);
        langGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, code]() {
            QSettings st(QSettings::defaultFormat(), QSettings::UserScope, "ArenaGUI", "ArenaGUI");
            st.setValue("ui/language", code);
            QMessageBox::information(this, tr("Language"),
                tr("The language change will take effect after ArenaGUI is restarted."));
        });
    };
    addLanguage(QStringLiteral("auto"), tr("Automatic (system language)"));
    addLanguage(QStringLiteral("bg"), QStringLiteral("Български"));
    addLanguage(QStringLiteral("en"), QStringLiteral("English"));

    auto* helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(property("updateAct").value<QAction*>());
    helpMenu->addSeparator();
    helpMenu->addAction(property("aboutAct").value<QAction*>());
}

void MainWindow::buildToolBar() {
    auto* tb = addToolBar(tr("Main"));
    tb->setMovable(false);
    tb->setIconSize(QSize(40, 40));
    tb->setToolButtonStyle(Qt::ToolButtonIconOnly);
    tb->addAction(property("newAct").value<QAction*>());
    tb->addAction(gameActions_.value(1));
    tb->addAction(property("flipAct").value<QAction*>());
    tb->addSeparator();
    tb->addAction(gameActions_.value(8)); // first
    tb->addAction(gameActions_.value(9)); // prev
    tb->addAction(gameActions_.value(10)); // next
    tb->addAction(gameActions_.value(11)); // last
    tb->addSeparator();
    tb->addAction(engineActions_.value(1));
    tb->addAction(engineActions_.value(2));
    tb->addSeparator();
    tb->addAction(property("tourAct").value<QAction*>());
    tb->addAction(property("stopTourAct").value<QAction*>());
    tb->addSeparator();
    tb->addAction(gameActions_.value(2));
    tb->addAction(gameActions_.value(3));
    tb->addWidget(new QLabel("  "));
    auto* soundBtn = new QToolButton(tb);
    soundBtn->setCheckable(true);
    soundBtn->setAutoRaise(true);
    soundBtn->setFocusPolicy(Qt::NoFocus);
    soundBtn->setMinimumWidth(34);
    auto syncSoundBtn = [soundBtn](bool on) {
        if (soundBtn->isChecked() != on) soundBtn->setChecked(on);
        soundBtn->setText(on ? QString::fromUtf8("🔊") : QString::fromUtf8("🔇"));
        soundBtn->setToolTip(on ? tr("Sound is on (Ctrl+M)") : tr("Sound is off (Ctrl+M)"));
    };
    syncSoundBtn(soundEnabled_);
    soundBtn->setChecked(soundEnabled_);
    connect(soundBtn, &QToolButton::toggled, this, [this](bool on) {
        if (soundAction_) soundAction_->setChecked(on);
    });
    if (soundAction_)
        connect(soundAction_, &QAction::toggled, this, [syncSoundBtn](bool on) { syncSoundBtn(on); });
    tb->addWidget(soundBtn);
    tb->addAction(property("themeAct").value<QAction*>());
    tb->addAction(property("resetLayoutAct").value<QAction*>());
    tb->addAction(engineActions_.value(0));
}

void MainWindow::buildDocks() {
    // Engine dock
    auto* engineDock = new QDockWidget(tr("ENGINES"), this);
    engineDock->setObjectName("engineDock");
    engineDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    auto* enginePanel = new QWidget(engineDock);
    auto* form = new QFormLayout(enginePanel);
    form->setContentsMargins(10, 10, 10, 10);
    whiteEngineCombo_ = new QComboBox(enginePanel);
    blackEngineCombo_ = new QComboBox(enginePanel);
    form->addRow(tr("White engine"), whiteEngineCombo_);
    form->addRow(tr("Black engine"), blackEngineCombo_);

    minutesBox_ = new QSpinBox(enginePanel);
    minutesBox_->setRange(1, 180);
    minutesBox_->setValue(5);
    minutesBox_->setSuffix(tr(" min"));
    incrementBox_ = new QSpinBox(enginePanel);
    incrementBox_->setRange(0, 60);
    incrementBox_->setValue(3);
    incrementBox_->setSuffix(tr(" s"));
    form->addRow(tr("Base time"), minutesBox_);
    form->addRow(tr("Increment"), incrementBox_);

    auto* multi = new QSpinBox(enginePanel);
    multi->setRange(1, 6);
    multi->setValue(multiPv_);
    connect(multi, &QSpinBox::valueChanged, this, [this](int v) { multiPv_ = v; });
    form->addRow(tr("Analysis lines"), multi);

    auto* startBtn = new QPushButton(tr("Start game (engines)"), enginePanel);
    startBtn->setProperty("accent", true);
    connect(startBtn, &QPushButton::clicked, this, [this]() {
        TimeControl tc;
        tc.enabled = true;
        tc.baseMs = qint64(minutesBox_->value()) * 60000;
        tc.incMs = qint64(incrementBox_->value()) * 1000;
        const QString w = whiteEngineCombo_->currentData().toString();
        const QString b = blackEngineCombo_->currentData().toString();
        if (w.isEmpty() || b.isEmpty()) { setStatusText(tr("Add engines in the engine manager first.")); return; }
        startGame(w, false, b, false, tc, QString());
    });
    auto* stopBtn = new QPushButton(tr("Stop engines"), enginePanel);
    connect(stopBtn, &QPushButton::clicked, this, [this]() { stopEngineMatch(); });
    form->addRow(startBtn);
    form->addRow(stopBtn);

    evalGraph_ = new EvalGraphWidget(enginePanel);
    evalGraph_->setToolTip(tr("Evaluation history for the current game"));
    form->addRow(tr("Eval graph"), evalGraph_);
    captured_ = new CapturedPiecesWidget(enginePanel);
    captured_->setToolTip(tr("Captured pieces (experimental)"));
    form->addRow(tr("Captured"), captured_);
    engineStats_ = new EngineStatsWidget(enginePanel);
    engineStats_->setToolTip(tr("Live position and search numbers (experimental)"));
    form->addRow(tr("Info"), engineStats_);
    evalHistory_ = {0};
    evalGraph_->setHistory(evalHistory_, 0);

    engineDock->setWidget(enginePanel);
    addDockWidget(Qt::LeftDockWidgetArea, engineDock);

    // Right docks
    auto* moveDock = new QDockWidget(tr("MOVES"), this);
    moveDock->setObjectName("moveDock");
    moveList_ = new MoveListWidget(moveDock);
    moveList_->setGame(game_);
    moveDock->setWidget(moveList_);
    addDockWidget(Qt::RightDockWidgetArea, moveDock);
    connect(moveList_, &MoveListWidget::nodeActivated, this, [this](MoveNode* node) {
        if (!node) return;
        // Same as the toolbar navigation: a click in the history aborts the running
        // search, otherwise a stale bestmove for the old position arrives later.
        stopAllPondering();
        if (whiteEngine_) whiteEngine_->stop();
        if (blackEngine_) blackEngine_->stop();
        pendingEngineSide_ = -1;
        game_->goToNode(node);
        boardFromGame();
        setInteractiveForTurn();
        updateTurnIndicator();
        maybeStartEngine();
    });

    auto* analysisDock = new QDockWidget(tr("ANALYSIS"), this);
    analysisDock->setObjectName("analysisDock");
    analysis_ = new AnalysisPanel(analysisDock);
    analysisDock->setWidget(analysis_);
    addDockWidget(Qt::RightDockWidgetArea, analysisDock);
    connect(analysis_, &AnalysisPanel::pvHovered, this, &MainWindow::updateArrowFromPv);

    auto* gamesDock = new QDockWidget(tr("GAMES"), this);
    gamesDock->setObjectName("gamesDock");
    {
        auto* w = new QWidget(gamesDock);
        auto* lay = new QVBoxLayout(w);
        lay->setContentsMargins(4,4,4,4);
        lay->setSpacing(4);
        dbGamesFilter_ = new QLineEdit(w);
        dbGamesFilter_->setPlaceholderText(tr("Filter by player or year…"));
        connect(dbGamesFilter_, &QLineEdit::textChanged, this, [this]() { refreshDbGamesList(); });
        auto* clearBtn = new QPushButton(tr("Clear"), w);
        connect(clearBtn, &QPushButton::clicked, this, [this]() { if (dbGamesFilter_) dbGamesFilter_->clear(); });
        auto* filterRow = new QHBoxLayout();
        filterRow->setContentsMargins(0,0,0,0);
        filterRow->addWidget(dbGamesFilter_, 1);
        filterRow->addWidget(clearBtn);
        dbGamesList_ = new QListWidget(w);
        dbGamesList_->setAlternatingRowColors(true);
        dbGamesList_->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(dbGamesList_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
            if (!dbGamesList_) return;
            QListWidgetItem* item = dbGamesList_->itemAt(pos);
            if (!item) return;
            const int idx = item->data(Qt::UserRole).toInt();
            if (idx < 0 || idx >= (int)dbGames_.size()) return;
            QMenu menu(this);
            QAction* copyAct = menu.addAction(tr("Copy game PGN"));
            QAction* saveBackAct = menu.addAction(tr("Save current game to this slot in database"));
            saveBackAct->setEnabled(idx == dbGameIndex_ && !currentPgnPath_.isEmpty() && game_);
            QAction* chosen = menu.exec(dbGamesList_->viewport()->mapToGlobal(pos));
            if (!chosen) return;
            if (chosen == copyAct) {
                QApplication::clipboard()->setText(dbGames_[idx].fullText);
                setStatusText(tr("Game PGN copied to clipboard."));
            } else if (chosen == saveBackAct) {
                // save current game_ PGN back into dbGames_[idx] and rewrite file
                if (idx != dbGameIndex_ || currentPgnPath_.isEmpty() || !game_) return;
                const QString newPgn = game_->pgn();
                dbGames_[idx].fullText = newPgn;
                // rebuild file: join all game texts
                QString out;
                for (size_t i = 0; i < dbGames_.size(); ++i) {
                    QString t = dbGames_[i].fullText;
                    if (!t.endsWith("\n")) t += "\n";
                    out += t;
                    if (i + 1 < dbGames_.size()) out += "\n";
                }
                QFile f(currentPgnPath_);
                if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
                    setStatusText(tr("Failed to save database: %1").arg(f.errorString()));
                    return;
                }
                f.write(out.toUtf8());
                f.close();
                // update info fields roughly by re-parsing tags from newPgn? minimal: keep display but maybe refresh list
                // try to update basic tags
                {
                    arena::Position tmp; QString err;
                    // reload info for this game only by simple tag extraction? easier: reload list metadata for this entry
                }
                // refresh list labels by reloading metadata for all games (cheap enough)
                {
                    std::vector<arena::PgnGameInfo> fresh;
                    QString err2;
                    if (arena::PgnBook::listGames(currentPgnPath_, fresh, &err2) && (int)fresh.size() == (int)dbGames_.size()) {
                        dbGames_ = std::move(fresh);
                    }
                }
                refreshDbGamesList();
                setStatusText(tr("Current game saved to database."));
            }
        });
        lay->addLayout(filterRow);
        lay->addWidget(dbGamesList_, 1);
        gamesDock->setWidget(w);
    }
    addDockWidget(Qt::RightDockWidgetArea, gamesDock);
    connect(dbGamesList_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        if (!item) return;
        const int idx = item->data(Qt::UserRole).toInt();
        if (idx < 0 || idx >= (int)dbGames_.size()) return;
        if (idx == dbGameIndex_) return;
        dbGameIndex_ = idx;
        QString err;
        if (!game_->loadPgn(dbGames_[dbGameIndex_].fullText, &err)) {
            QMessageBox::warning(this, tr("Load PGN"), err);
            return;
        }
        evalHistory_ = QVector<int>(game_->ply() + 1, 0);
        game_->goToPly(game_->ply());
        stopAll();
        gameInProgress_ = true;
        whiteHuman_ = true;
        blackHuman_ = true;
        whiteEngineId_.clear();
        blackEngineId_.clear();
        boardFromGame();
        setInteractiveForTurn();
        updateTurnIndicator();
        const auto& g = dbGames_[dbGameIndex_];
        QString info = tr("Game %1/%2").arg(dbGameIndex_+1).arg((int)dbGames_.size());
        if (!g.white.isEmpty() || !g.black.isEmpty()) info += QString(": %1 - %2").arg(g.white.isEmpty()?"?":g.white).arg(g.black.isEmpty()?"?":g.black);
        setStatusText(info);
        refreshDbGamesList();
    });

    auto* tabDock = new QDockWidget(tr("TOURNAMENT"), this);
    tabDock->setObjectName("tabDock");
    auto* tourWidget = new QWidget(tabDock);
    auto* tourLay = new QVBoxLayout(tourWidget);
    tourLay->setContentsMargins(6, 6, 6, 6);
    tournamentProgress_ = new QProgressBar(tourWidget);
    tournamentProgress_->setTextVisible(true);
    standings_ = new QTableWidget(tourWidget);
    standings_->setColumnCount(6);
    standings_->setHorizontalHeaderLabels({tr("Engine"), tr("Pts"), tr("G"), tr("W"), tr("D"), tr("L")});
    standings_->horizontalHeaderItem(1)->setToolTip(tr("Tournament points: win = 1, draw = 0.5. Ranking: points, then wins, then performance."));
    auto* standingsHeader = standings_->horizontalHeader();
    standingsHeader->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 6; ++c) standingsHeader->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    standingsHeader->setDefaultAlignment(Qt::AlignCenter);
    standingsHeader->setMinimumSectionSize(36);
    standings_->setMinimumWidth(280);
    standings_->verticalHeader()->setVisible(false);
    standings_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    standings_->setSelectionBehavior(QAbstractItemView::SelectRows);
    auto* liveBtn = new QPushButton(tr("Live PGN"), tourWidget);
    connect(liveBtn, &QPushButton::clicked, this, [this]() {
        if (!tournament_) {
            QMessageBox::information(this, tr("Live PGN"),
                                     tr("No tournament data yet. Start a tournament first."));
            return;
        }
        LivePgnDialog dlg(tournament_, this);
        dlg.exec();
    });
    auto* statsBtn = new QPushButton(tr("Statistics…"), tourWidget);
    connect(statsBtn, &QPushButton::clicked, this, [this]() {
        if (!tournament_) {
            QMessageBox::information(this, tr("Tournament statistics"),
                                     tr("No tournament data yet. Start a tournament first."));
            return;
        }
        TournamentStatsDialog dlg(tournament_, this);
        dlg.exec();
    });
    auto* exportBtn = new QPushButton(tr("Export standings"), tourWidget);
    connect(exportBtn, &QPushButton::clicked, this, [this]() {
        const QString f = QFileDialog::getSaveFileName(this, tr("Export standings"), {}, tr("Text (*.txt);;CSV (*.csv)"));
        if (f.isEmpty()) return;
        QFile file(f);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        QTextStream out(&file);
        out << "Rank\tEngine\tGames\tWins\tDraws\tLosses\tScore\tPercent\tPerf\tError95\tLOS\n";
        if (tournament_) {
            const auto& rows = tournament_->standings();
            for (int i = 0; i < rows.size(); ++i) {
                const Standing& s = rows[i];
                const double margin = performanceMargin95(s);
                out << (i + 1) << '\t' << s.name << '\t' << s.games << '\t' << s.wins << '\t' << s.draws
                    << '\t' << s.losses << '\t' << QString::number(s.score(), 'f', 1)
                    << '\t' << QString::number(s.percent(), 'f', 1)
                    << '\t' << QString::number(s.performance(), 'f', 1)
                    << '\t' << (margin < 0.0 ? QString() : QString::number(margin, 'f', 1))
                    << '\t' << (i == 0 ? QString() : QString::number(tournament_->losVsLeader(s) * 100.0, 'f', 1))
                    << '\n';
            }
        }
    });
    auto* tournamentButtons = new QHBoxLayout();
    tournamentButtons->addWidget(liveBtn);
    tournamentButtons->addWidget(statsBtn);
    tournamentButtons->addWidget(exportBtn);
    tourLay->addWidget(tournamentProgress_);
    tourLay->addWidget(standings_, 1);
    tourLay->addLayout(tournamentButtons);
    tabDock->setWidget(tourWidget);
    addDockWidget(Qt::RightDockWidgetArea, tabDock);

    setTabPosition(Qt::RightDockWidgetArea, QTabWidget::North);
    tabifyDockWidget(moveDock, analysisDock);
    tabifyDockWidget(analysisDock, gamesDock);
    tabifyDockWidget(gamesDock, tabDock);
    moveDock->raise();
    resizeDocks({moveDock}, {320}, Qt::Horizontal);

    // Closed panels must be reachable again: every dock gets a View menu entry.
    if (viewMenu_) {
        viewMenu_->addSeparator();
        for (QDockWidget* dock : {engineDock, moveDock, analysisDock, gamesDock, tabDock}) {
            QAction* act = dock->toggleViewAction();
            act->setText(dock->windowTitle());
            viewMenu_->addAction(act);
        }
        if (resetLayoutAction_) {
            viewMenu_->addSeparator();
            viewMenu_->addAction(resetLayoutAction_);
        }
    }
}

void MainWindow::applyStyle() {
    const int mode = std::clamp(uiMode_, 0, uiStyleCount() - 1);
    qApp->setStyleSheet(buildStyleSheet(UiStyleMode(mode)));
    QPalette pal = qApp->palette();
    const UiPalette& p = uiPalette(UiStyleMode(mode));
    pal.setColor(QPalette::Window, p.window);
    pal.setColor(QPalette::WindowText, p.text);
    pal.setColor(QPalette::Base, p.windowAlt);
    pal.setColor(QPalette::AlternateBase, p.panelAlt);
    pal.setColor(QPalette::Text, p.text);
    pal.setColor(QPalette::Button, p.panel);
    pal.setColor(QPalette::ButtonText, p.text);
    pal.setColor(QPalette::Highlight, p.accent);
    const QColor hiText = p.accent.lightness() > 150 ? QColor("#10151c") : QColor("#ffffff");
    pal.setColor(QPalette::HighlightedText, hiText);
    pal.setColor(QPalette::ToolTipBase, p.panel);
    pal.setColor(QPalette::ToolTipText, p.text);
    qApp->setPalette(pal);
}

void MainWindow::setUiMode(int mode) {
    uiMode_ = std::clamp(mode, 0, uiStyleCount() - 1);
    applyStyle();
}

// ------------------------------------------------------------------ settings
void MainWindow::loadSettings() {
    // setChecked() on the saved actions emits toggled -> saveSettings(), which would
    // write the default dock layout before restoreState() gets its turn.
    loadingSettings_ = true;
    const QString theme = settings_.value("boardTheme", "marble").toString();
    boardThemeId_ = theme;
    pieceSetId_ = settings_.value("pieceSet", "classic").toString();
    customPieceDir_ = settings_.value("customPieceDir").toString();
    setCustomPieceSetDir(customPieceDir_);
    board_->setThemeId(theme);
    uiMode_ = settings_.value("uiStyle", 0).toInt();
    applyStyle();
    showCoords_ = settings_.value("showCoords", true).toBool();
    showLegal_ = settings_.value("showLegal", true).toBool();
    animEnabled_ = settings_.value("animate", true).toBool();
    soundEnabled_ = settings_.value("sound", false).toBool();
    blindfold_ = settings_.value("blindfold", false).toBool();
    pieceScale_ = settings_.value("pieceScale", 100).toInt();
    board_->setShowCoordinates(showCoords_);
    board_->setShowLegalMoves(showLegal_);
    board_->setPieceSetScale(pieceScale_ / 100.0);
    board_->setPieceSetId(pieceSetId_);
    board_->setBlindfold(blindfold_);
    coordsAction_->setChecked(showCoords_);
    legalAction_->setChecked(showLegal_);
    animAction_->setChecked(animEnabled_);
    soundAction_->setChecked(soundEnabled_);
    if (blindfoldAction_) blindfoldAction_->setChecked(blindfold_);
    multiPv_ = settings_.value("multiPv", 3).toInt();
    minutesBox_->setValue(settings_.value("minutes", 5).toInt());
    incrementBox_->setValue(settings_.value("increment", 3).toInt());
    whiteEngineId_ = settings_.value("whiteEngine").toString();
    blackEngineId_ = settings_.value("blackEngine").toString();
    refreshEngineCombos();
    pgnBookPlies_ = settings_.value("pgnBookPlies", PgnBook::bookPlies).toInt();
    if (pgnBookPlies_ < 1) pgnBookPlies_ = PgnBook::bookPlies;
    pgnBookPath_ = settings_.value("pgnBookFile").toString();
    if (!pgnBookPath_.isEmpty() && pgnBook_.loadFile(pgnBookPath_, pgnBookPlies_) && clearBookAct_)
        clearBookAct_->setEnabled(true);
    polyglotBookPath_ = settings_.value("polyglotBookFile").toString();
    if (!polyglotBookPath_.isEmpty()) {
        std::string err;
        if (polyglotBook_.loadFile(polyglotBookPath_.toStdString(), &err)) { /* loaded */ }
        else { polyglotBookPath_.clear(); }
    }
    const QString fen = settings_.value("lastFen").toString();
    if (!fen.isEmpty()) game_->setFen(fen);
    lastPgnPath_ = settings_.value("lastPgnPath").toString();
    lastPgnGameIndex_ = settings_.value("lastPgnGameIndex", -1).toInt();
    boardFromGame();
    defaultWindowState_ = saveState();
    restoreGeometry(settings_.value("geometry").toByteArray());
    restoreState(settings_.value("windowState").toByteArray());
    if (evalGraphAct_) evalGraphAct_->setChecked(settings_.value("showEvalGraph", true).toBool());
    if (capturedAct_) capturedAct_->setChecked(settings_.value("showCaptured", true).toBool());
    if (statsAct_) statsAct_->setChecked(settings_.value("showStats", true).toBool());
    loadingSettings_ = false;
    // The setChecked() calls above could not save while loading; apply the panel state now.
    if (evalGraphAct_) setPanelVisible(evalGraph_, evalGraphAct_->isChecked());
    if (capturedAct_) setPanelVisible(captured_, capturedAct_->isChecked());
    if (statsAct_) setPanelVisible(engineStats_, statsAct_->isChecked());
}

void MainWindow::setPanelVisible(QWidget* w, bool on) {
    if (!w) return;
    w->setVisible(on);
    // A QFormLayout row keeps its label separately; hide it together with the widget.
    if (QWidget* parent = w->parentWidget()) {
        if (auto* form = qobject_cast<QFormLayout*>(parent->layout())) {
            if (QWidget* label = form->labelForField(w)) label->setVisible(on);
        }
    }
}

void MainWindow::resetPanelLayout(bool persist) {
    if (!defaultWindowState_.isEmpty()) restoreState(defaultWindowState_);
    auto restoreSection = [this](QAction* act, QWidget* w) {
        if (!act) return;
        QSignalBlocker blocker(act);
        act->setChecked(true);
        setPanelVisible(w, true);
    };
    restoreSection(evalGraphAct_, evalGraph_);
    restoreSection(capturedAct_, captured_);
    restoreSection(statsAct_, engineStats_);
    if (persist) saveSettings();
    setStatusText(tr("Panel layout restored to defaults."));
}

void MainWindow::saveSettings() {
    if (loadingSettings_) return;
    settings_.setValue("boardTheme", boardThemeId_);
    settings_.setValue("pieceSet", pieceSetId_);
    settings_.setValue("customPieceDir", customPieceDir_);
    settings_.setValue("uiStyle", uiMode_);
    settings_.setValue("showCoords", showCoords_);
    settings_.setValue("showLegal", showLegal_);
    settings_.setValue("animate", animEnabled_);
    settings_.setValue("sound", soundEnabled_);
    settings_.setValue("blindfold", blindfold_);
    if (evalGraphAct_) settings_.setValue("showEvalGraph", evalGraphAct_->isChecked());
    if (capturedAct_) settings_.setValue("showCaptured", capturedAct_->isChecked());
    if (statsAct_) settings_.setValue("showStats", statsAct_->isChecked());
    settings_.setValue("pieceScale", pieceScale_);
    settings_.setValue("multiPv", multiPv_);
    settings_.setValue("minutes", minutesBox_->value());
    settings_.setValue("increment", incrementBox_->value());
    settings_.setValue("whiteEngine", whiteEngineCombo_->currentData().toString());
    settings_.setValue("blackEngine", blackEngineCombo_->currentData().toString());
    settings_.setValue("pgnBookFile", pgnBookPath_);
    settings_.setValue("pgnBookPlies", pgnBookPlies_);
    settings_.setValue("polyglotBookFile", polyglotBookPath_);
    settings_.setValue("lastFen", game_->fen());
    settings_.setValue("lastPgnPath", currentPgnPath_);
    settings_.setValue("lastPgnGameIndex", dbGameIndex_);
    settings_.setValue("geometry", saveGeometry());
    settings_.setValue("windowState", saveState());
}

void MainWindow::checkForUpdates(bool manual) {
    if (!updateChecker_) {
        updateChecker_ = new UpdateChecker(this);

        connect(updateChecker_, &UpdateChecker::updateAvailable, this,
                [this](const QString& version, const QString& releaseUrl,
                       const QString& downloadUrl, const QString& notes, bool wasManual) {
            if (!wasManual && settings_.value("update/skippedVersion").toString() == version)
                return;
            const QString current = QCoreApplication::applicationVersion();
            QMessageBox box(this);
            box.setWindowTitle(tr("Update available"));
            box.setIcon(QMessageBox::Information);
            box.setTextFormat(Qt::RichText);
            box.setText(tr("<b>ArenaGUI %1</b> is available — you are using %2.")
                            .arg(version.toHtmlEscaped(), current.toHtmlEscaped()));
            if (!notes.trimmed().isEmpty()) box.setDetailedText(notes.trimmed());
            QPushButton* download = box.addButton(tr("Download"), QMessageBox::AcceptRole);
            box.addButton(tr("Later"), QMessageBox::RejectRole);
            box.exec();
            if (box.clickedButton() == download) {
                QDesktopServices::openUrl(QUrl(downloadUrl.isEmpty() ? releaseUrl : downloadUrl));
            } else if (!wasManual) {
                // Remember the dismissal so the daily background check does not
                // keep asking about the same release.
                settings_.setValue("update/skippedVersion", version);
            }
        });

        connect(updateChecker_, &UpdateChecker::upToDate, this,
                [this](const QString& version, bool wasManual) {
            if (!wasManual) return;
            setStatusText(tr("ArenaGUI %1 is up to date.").arg(version));
            QMessageBox::information(this, tr("No updates"),
                                     tr("You already have the latest version (%1).").arg(version));
        });

        connect(updateChecker_, &UpdateChecker::checkFailed, this,
                [this](const QString& error, bool wasManual) {
            if (!wasManual) {
                qInfo() << "Update check failed:" << error;
                return;
            }
            QMessageBox::warning(this, tr("Update check failed"),
                                 tr("Could not check for updates:\n%1").arg(error));
        });
    }

    settings_.setValue("update/lastCheckMs", QDateTime::currentMSecsSinceEpoch());
    if (manual) setStatusText(tr("Checking for updates…"));
    updateChecker_->check(manual);
}

void MainWindow::maybeAutoCheckUpdates() {
    // Test/automation modes must never touch the network.
    const QStringList args = QCoreApplication::arguments();
    const QStringList quietFlags = {QStringLiteral("--selftest"), QStringLiteral("--tourtest"),
                                    QStringLiteral("--autoplay"), QStringLiteral("--screenshot"),
                                    QStringLiteral("--updatecheck")};
    for (const QString& flag : quietFlags) {
        if (args.contains(flag)) return;
    }
    if (!settings_.value("update/autoCheck", true).toBool()) return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 last = settings_.value("update/lastCheckMs", 0).toLongLong();
    if (last > 0 && now >= last && now - last < 24LL * 60 * 60 * 1000) return;
    checkForUpdates(false);
}

void MainWindow::closeEvent(QCloseEvent* e) {
    saveSettings();
    stopAll();
    // A normal exit is not a crash: do not offer this game on the next start.
    clearRecovery();
    e->accept();
}

// ------------------------------------------------------------------ helpers
bool MainWindow::enginePlayable(int side) const {
    return side == WHITE ? !whiteHuman_ : !blackHuman_;
}

bool MainWindow::humanFlagForSide(int side) const {
    return side == WHITE ? whiteHuman_ : blackHuman_;
}

void MainWindow::refreshEngineCombos() {
    const QString wKeep = whiteEngineCombo_ ? whiteEngineCombo_->currentData().toString() : whiteEngineId_;
    const QString bKeep = blackEngineCombo_ ? blackEngineCombo_->currentData().toString() : blackEngineId_;
    if (!whiteEngineCombo_) return;
    whiteEngineCombo_->clear();
    blackEngineCombo_->clear();
    for (const auto& e : registry_->engines()) {
        whiteEngineCombo_->addItem(e.name, e.id);
        blackEngineCombo_->addItem(e.name, e.id);
    }
    const int wi = whiteEngineCombo_->findData(wKeep.isEmpty() ? whiteEngineId_ : wKeep);
    const int bi = blackEngineCombo_->findData(bKeep.isEmpty() ? blackEngineId_ : bKeep);
    if (wi >= 0) whiteEngineCombo_->setCurrentIndex(wi);
    if (bi >= 0) blackEngineCombo_->setCurrentIndex(bi);
    else if (blackEngineCombo_->count() > 1) blackEngineCombo_->setCurrentIndex(1);
}

void MainWindow::boardFromGame() {
    board_->setPosition(game_->position());
    if (game_->ply() > 0) {
        const Move m = game_->moveAt(game_->currentPly() - 1);
        board_->setLastMove(m);
        if (game_->position().inCheck()) board_->setCheckSquare(game_->position().king(game_->position().stm));
        else board_->setCheckSquare(-1);
    } else {
        board_->setLastMove(Move());
        board_->setCheckSquare(-1);
    }
    moveList_->refresh();
    updateTurnIndicator();
    updateOpeningLabel(game_);
    if (evalHistory_.isEmpty()) evalHistory_ = {0};
    const int need = game_->ply() + 1;
    if (evalHistory_.size() < need) evalHistory_.resize(need, evalHistory_.isEmpty() ? 0 : evalHistory_.last());
    if (evalHistory_.size() > need) evalHistory_.resize(need);
    if (evalGraph_) evalGraph_->setHistory(evalHistory_, game_->currentPly());
    if (captured_) captured_->setPosition(game_->position());
    if (engineStats_) engineStats_->setPosition(game_->position(), game_->currentPly());
    if (analysis_) analysis_->setBoardPosition(game_->position(), game_->currentPly());
    updateAnalysisCastling(game_, game_->currentPly());
}

void MainWindow::updateAnalysisCastling(const Game* g, int ply) {
    if (!analysis_) return;
    QString white, black;
    if (g) {
        const int last = std::min(ply, g->ply());
        for (int i = 1; i <= last; ++i) {
            const QString san = g->sanAt(i - 1);
            const bool whiteMove = (i % 2) == 1; // ply 1 = White's first move
            if (san.startsWith("O-O-O")) {
                if (whiteMove) white = QStringLiteral("O-O-O");
                else black = QStringLiteral("O-O-O");
            } else if (san.startsWith("O-O")) {
                if (whiteMove) white = QStringLiteral("O-O");
                else black = QStringLiteral("O-O");
            }
        }
    }
    analysis_->setPlayedCastling(white, black);
}

void MainWindow::updateClocks(int color, qint64 ms) {
    if (color == WHITE) whiteClock_->setTimeMs(ms);
    else blackClock_->setTimeMs(ms);
    const bool low = ms < 20000;
    if (color == WHITE) whiteClock_->setLowTime(low);
    else blackClock_->setLowTime(low);
}

void MainWindow::setStatusText(const QString& text) { statusLabel_->setText(text); }

void MainWindow::flashResult(const QString& text, bool good) {
    turnLabel_->setText(text);
    turnLabel_->setStyleSheet(QString("font-weight:700;color:%1;").arg(good ? "#f2c46a" : "#ef8078"));
    setStatusText(text);
}

void MainWindow::updateTurnIndicator() {
    if (!gameInProgress_) {
        if (!game_->finished()) {
            turnLabel_->setStyleSheet("color:#a9b6c7;font-weight:600;");
            turnLabel_->setText(game_->position().stm == WHITE ? tr("White to move") : tr("Black to move"));
            whiteClock_->setActive(false);
            blackClock_->setActive(false);
        }
        return;
    }
    const bool white = game_->position().stm == WHITE;
    turnLabel_->setStyleSheet("color:#a9b6c7;font-weight:600;");
    turnLabel_->setText(white ? tr("White to move") : tr("Black to move"));
    whiteClock_->setActive(white);
    blackClock_->setActive(!white);
    evalBar_->setFlipped(board_->flipped());
}

namespace {
// Walks the game from its starting position and returns the deepest opening name
// recognised along the way. The last known name sticks, so the label does not
// blank out as soon as play leaves the part of the tree the table covers.
QString openingNameFor(Game* g) {
    if (!g) return QString();
    Position pos;
    if (g->startFen().isEmpty()) pos.setStartPos();
    else if (!pos.setFen(g->startFen().toStdString())) return QString();
    QString name = openings::nameFor(pos);
    const int ply = g->currentPly();
    for (int i = 0; i < ply; ++i) {
        const Move m = g->moveAt(i);
        if (m.isNull()) break;
        pos.makeMove(m);
        const QString deeper = openings::nameFor(pos);
        if (!deeper.isEmpty()) name = deeper;
    }
    return name;
}
} // namespace

void MainWindow::updateOpeningLabel(Game* g) {
    if (!openingLabel_) return;
    const QString name = openingNameFor(g);
    openingLabel_->setText(name);
    openingLabel_->setToolTip(name.isEmpty() ? QString() : tr("Opening recognised from the position"));
    openingLabel_->setVisible(!name.isEmpty());
}

void MainWindow::onPositionChanged() {
    // Game::play() emits moved, then positionChanged. Stopping all pondering here
    // would kill the ponder that onGameMoved() has just started, so skip it once.
    const bool keepPonder = keepPonderOnce_;
    keepPonderOnce_ = false;
    if (ignoreMoves_) return;
    if (!keepPonder) stopAllPondering();
    // Looking at an earlier position (or editing the tree) must cancel a running
    // engine search: its bestmove belongs to another position and would otherwise
    // be applied to the line on screen.
    if (gameInProgress_ && !game_->finished() && game_->currentPly() != game_->ply() && pendingEngineSide_ != -1) {
        if (whiteEngine_) whiteEngine_->stop();
        if (blackEngine_) blackEngine_->stop();
        pendingEngineSide_ = -1;
    }
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();
    // The analyser was only ever started once, so after a move it kept showing the
    // previous position and "Play engine move" replayed a stale (often illegal) move.
    if (analysisMode_ && gameInProgress_ && !game_->finished()) refreshAnalysisForPosition();
    recoveryDirty_ = true;
}

void MainWindow::setInteractiveForTurn() {
    if (!gameInProgress_ || analysisMode_ || game_->finished()) {
        board_->setInteractive(false);
        return;
    }
    const int stm = game_->position().stm;
    const bool human = stm == WHITE ? whiteHuman_ : blackHuman_;
    board_->setHumanSide(human ? stm : -1);
    board_->setInteractive(human);
}

void MainWindow::goToFirstPly() {
    if (!gameInProgress_) return;
    stopAllPondering();
    if (whiteEngine_) whiteEngine_->stop();
    if (blackEngine_) blackEngine_->stop();
    pendingEngineSide_ = -1;
    game_->goToPly(0);
    boardFromGame();
    updateTurnIndicator();
    maybeStartEngine();
}

void MainWindow::goToPrevPly() {
    stopAllPondering();
    if (!gameInProgress_) return;
    if (whiteEngine_) whiteEngine_->stop();
    if (blackEngine_) blackEngine_->stop();
    pendingEngineSide_ = -1;
    game_->goBack();
    boardFromGame();
    updateTurnIndicator();
    maybeStartEngine();
}

void MainWindow::goToNextPly() {
    stopAllPondering();
    if (!gameInProgress_) return;
    if (whiteEngine_) whiteEngine_->stop();
    if (blackEngine_) blackEngine_->stop();
    pendingEngineSide_ = -1;
    game_->goForward();
    boardFromGame();
    updateTurnIndicator();
    maybeStartEngine();
}

void MainWindow::goToLastPly() {
    stopAllPondering();
    if (!gameInProgress_) return;
    if (whiteEngine_) whiteEngine_->stop();
    if (blackEngine_) blackEngine_->stop();
    pendingEngineSide_ = -1;
    game_->goToPly(game_->ply());
    boardFromGame();
    updateTurnIndicator();
    maybeStartEngine();
}

// ------------------------------------------------------------------ game flow
void MainWindow::newGameDialog() {
    NewGameDialog dlg(registry_, this);
    if (dlg.exec() != QDialog::Accepted) return;
    startGame(dlg.whiteEngineId(), dlg.whiteIsHuman(), dlg.blackEngineId(), dlg.blackIsHuman(),
              dlg.timeControl(), dlg.startFen(), dlg.isChess960() ? dlg.chess960Index() : -1);
}

EngineWorker* MainWindow::createGameEngine(int side, QString* error) {
    if (side == WHITE ? whiteHuman_ : blackHuman_) return nullptr;
    const QString id = side == WHITE ? whiteEngineId_ : blackEngineId_;
    EngineProfile* profile = registry_->find(id);
    if (!profile) {
        if (error) *error = tr("Engine not found: %1").arg(id.isEmpty() ? tr("(not selected)") : id);
        return nullptr;
    }
    auto* worker = new EngineWorker(*profile, this);
    QString startError;
    if (!worker->start(&startError)) {
        if (error) *error = tr("%1: %2").arg(profile->name, startError);
        worker->deleteLater();
        return nullptr;
    }
    connect(worker, &EngineWorker::logLine, this, [this](const QString& text, bool fromEngine) {
        if (fromEngine) analysis_->appendRaw(text);
    });
    connect(worker, &EngineWorker::info, this, [this, side](const EngineInfo& info) {
        // Only the engine searching the *current* position may update the PV list
        // and the eval bar. A pondering engine searches a future position (after
        // the opponent's predicted reply), so mixing its lines in produced a PV
        // that alternated between White's and Black's moves.
        EngineWorker* active = side == WHITE ? whiteEngine_ : blackEngine_;
        if (analysisMode_ || !active || active->isPondering()) return;
        if (pendingEngineSide_ != side) return;
        if (info.multipv == 1) updateEvalFromInfo(side, info);
        analysis_->addInfo(info);
    });
    connect(worker, &EngineWorker::bestMove, this, [this, side](const QString& move, const QString& ponder) {
        handleEngineBestMove(side, move, ponder);
    });
    connect(worker, &EngineWorker::engineDied, this, [this, side](const QString& reason) {
        handleEngineDeath(side, reason);
    });
    return worker;
}

void MainWindow::startGame(const QString& whiteId, bool whiteHuman, const QString& blackId, bool blackHuman,
                           const TimeControl& tc, const QString& fen, int chess960Index, bool analyseMode) {
    stopAll();
    stopAnalysisSearch();
    const bool engineGame = !whiteHuman && !blackHuman;
    game_->setMode(engineGame ? GameMode::EngineVsEngine : (whiteHuman && blackHuman ? GameMode::HumanVsHuman : GameMode::HumanVsEngine));
    whiteHuman_ = whiteHuman;
    blackHuman_ = blackHuman;
    whiteEngineId_ = whiteId;
    blackEngineId_ = blackId;
    game_->setTimeControl(tc);

    if ((whiteHuman && !blackHuman) || (!whiteHuman && blackHuman)) {
        board_->setFlipped(blackHuman);
        evalBar_->setFlipped(board_->flipped());
    }

    GameTags tags;
    tags.white = whiteHuman ? tr("Human") : engineNameFor(whiteId);
    tags.black = blackHuman ? tr("Human") : engineNameFor(blackId);
    tags.event = tr("ArenaGUI casual game");
    QString err;
    if (chess960Index >= 0) {
        game_->newGame(QString(), tags, chess960Index);
    } else if (!fen.isEmpty()) {
        if (!game_->setFen(fen, &err)) { QMessageBox::warning(this, tr("Invalid FEN"), err); return; }
        game_->newGame(fen, tags);
    } else {
        game_->newGame(QString(), tags);
    }
    if (tc.enabled) {
        game_->setRemaining(WHITE, tc.baseMs);
        game_->setRemaining(BLACK, tc.baseMs);
    }
    gameInProgress_ = true;
    pendingEngineSide_ = -1;
    evalBar_->setEval(0, false, 0);
    evalLabel_->setText("0.00");
    evalHistory_ = {0};
    if (evalGraph_) evalGraph_->setHistory(evalHistory_, 0);
    if (engineStats_) engineStats_->clear();
    whiteClock_->setPlayerName(tags.white);
    blackClock_->setPlayerName(tags.black);
    analysis_->clear();
    board_->clearArrows();
    boardFromGame();
    setInteractiveForTurn();

    // workers
    QString engineError;
    if (!whiteHuman) {
        whiteEngine_ = createGameEngine(WHITE, &engineError);
        if (!whiteEngine_) {
            QMessageBox::warning(this, tr("Engine failed"), engineError);
            stopAll();
            gameInProgress_ = false;
            clearRecovery();
            return;
        }
    }
    if (!blackHuman) {
        blackEngine_ = createGameEngine(BLACK, &engineError);
        if (!blackEngine_) {
            QMessageBox::warning(this, tr("Engine failed"), engineError);
            stopAll();
            gameInProgress_ = false;
            clearRecovery();
            return;
        }
    }

    if (tc.enabled) game_->startClock(WHITE);
    if (chess960Index >= 0)
        setStatusText(tr("Chess960 #%1 started: %2 vs %3").arg(chess960Index).arg(tags.white, tags.black));
    else
        setStatusText(tr("Game started: %1 vs %2").arg(tags.white, tags.black));
    // Capture the starting position immediately; waiting for the first timer
    // tick would lose the game if the program died right after New Game.
    recoveryDirty_ = true;
    saveRecovery();
    maybeStartEngine();
}

QString MainWindow::engineNameFor(const QString& id) const {
    if (const EngineProfile* p = const_cast<EngineRegistry*>(registry_)->find(id)) return p->name;
    return tr("Engine");
}

void MainWindow::onBoardMove(Move m) {
    if (!gameInProgress_ || game_->finished()) return;
    if (!game_->play(m)) return;
}

void MainWindow::onGameMoved(int ply, Move m, const QString& san) {
    keepPonderOnce_ = true;   // consumed by the positionChanged() that follows moved()
    const int moved = game_->position().stm == WHITE ? BLACK : WHITE;
    lastPlayedMoveUci_ = game_->lastMoveUci();
    if (animEnabled_) board_->animateMove(m, moved);
    boardFromGame();
    setInteractiveForTurn();
    const bool capture = m.isCapture();
    if (capture) board_->setLastMove(m);
    beep(capture ? 1 : 0);
    evalBar_->setFlipped(board_->flipped());
    moveList_->refresh();
    board_->clearArrows();
    if (game_->finished()) {
        stopAllPondering();
        gameInProgress_ = false;
        board_->setInteractive(false);
        return;
    }
    // If the side to move was pondering on this exact reply, convert to a normal search.
    const int stm = game_->position().stm;
    bool ponderHitHandled = false;
    if (isPondering(stm)) {
        const QString expected = (stm == WHITE) ? ponderMoveWhite_ : ponderMoveBlack_;
        qDebug() << "[ponder]" << "stm pondering, expected" << expected << "got" << lastPlayedMoveUci_;
        if (!expected.isEmpty() && expected == lastPlayedMoveUci_) {
            EngineWorker* w = workerForSide(stm);
            // Clear pondering flags but keep control: we are now waiting for this side's move.
            if (stm == WHITE) { ponderingWhite_ = false; ponderMoveWhite_.clear(); }
            else { ponderingBlack_ = false; ponderMoveBlack_.clear(); }
            if (w) {
                pendingEngineSide_ = stm;
                const int seq = ++goSeq_;
                qDebug() << "[ponder] hit, searching=" << w->isSearching() << "ready=" << w->isReady();
                if (w->isSearching()) {
                    // Continue the same ponder search; do not send a new position/go.
                    // The predicted move was played, so from now on the search covers the
                    // current position: rebase the PV panel, otherwise the engine's PV is
                    // converted to SAN against the stale position and shows nonsense.
                    if (!analysisMode_) {
                        analysis_->setBoardPosition(game_->position(), game_->currentPly());
                        analysis_->beginSession(w->name(), 1);
                    }
                    w->ponderHit();
                    setStatusText(tr("%1: ponder hit - thinking...").arg(w->name()));
                    QTimer::singleShot(45000, this, [this, stm, seq]() {
                        if (!gameInProgress_ || game_->finished()) return;
                        if (pendingEngineSide_ != stm || goSeq_ != seq) return;
                        qDebug() << "[ponder] 45s timeout fallback after hit for side" << stm;
                        MoveList list; list.reserve(256);
                        game_->position().genMoves(list);
                        for (Move cand : list) {
                            if (game_->position().isLegal(cand)) {
                                pendingEngineSide_ = -1;
                                game_->play(cand);
                                setStatusText(tr("Engine timed out - fallback move played."));
                                return;
                            }
                        }
                    });
                    ponderHitHandled = true;
                } else if (w->isReady()) {
                    // Engine already finished pondering (bestmove may arrive shortly or be missed);
                    // fall back to a normal search on the current position.
                    pendingEngineSide_ = -1;
                    ponderHitHandled = false;
                } else {
                    pendingEngineSide_ = -1;
                }
            }
        } else {
            qDebug() << "[ponder] miss, stopping ponder for stm" << stm;
            stopPondering(stm);
        }
    }
    // The side that just moved may have a predicted reply to ponder on.
    const QString moverPonder = (moved == WHITE) ? ponderMoveWhite_ : ponderMoveBlack_;
    if (!ponderHitHandled) maybeStartEngine();
    // Start pondering only after the side-to-move's search/ponder-hit has been handled.
    if (!game_->finished() && !moverPonder.isEmpty() && !analysisMode_ && gameInProgress_) {
        qDebug() << "[ponder] try start pondering for moved side" << moved << "move" << moverPonder;
        startPondering(moved, moverPonder);
    } else if (!moverPonder.isEmpty()) {
        qDebug() << "[ponder] skip start pondering for moved side" << moved << "move" << moverPonder
                 << "finished" << game_->finished() << "analysis" << analysisMode_ << "inprog" << gameInProgress_;
    }
}

void MainWindow::maybeStartEngine() {
    if (!gameInProgress_ || analysisMode_ || game_->finished() || game_->currentPly() != game_->ply()) return;
    if (bookMovePending_) return;
    const int stm = game_->position().stm;
    if (!enginePlayable(stm)) return;
    if (tryBookMove()) return;
    EngineWorker* w = stm == WHITE ? whiteEngine_ : blackEngine_;
    if (!w) return;
    startEngine(w);
}

// Plays a move from the user's own PGN repertoire or Polyglot book instead of searching.
bool MainWindow::tryBookMove() {
    if (bookMovePending_) return false;
    if (game_->currentPly() != game_->ply()) return false;
    const int side = game_->position().stm;
    const int ply = game_->ply();
    const QString fen = game_->fen();
    Move m = Move();
    QString bookLabel;
    if (polyglotBook_.isLoaded() && game_->ply() < pgnBookPlies_) {
        auto pm = polyglotBook_.findBestMoveForFen(fen.toStdString());
        if (pm.has_value()) {
            std::string uci = pm->toUci();
            Move cm = game_->position().parseUci(uci);
            if (!cm.isNull()) { m = cm; bookLabel = tr("Polyglot book"); }
        }
    }
    if (m.isNull() && !pgnBook_.isEmpty() && game_->ply() < pgnBookPlies_) {
        m = pgnBook_.probe(game_->position(), bookRng_);
        if (!m.isNull()) bookLabel = tr("PGN book");
    }
    if (m.isNull()) return false;

    bookMovePending_ = true;
    const int seq = ++bookSeq_;
    EngineWorker* mover = side == WHITE ? whiteEngine_ : blackEngine_;
    setStatusText(tr("%1 plays a move from %2").arg(mover ? mover->name() : tr("Engine"), bookLabel));
    QTimer::singleShot(180, this, [this, m, ply, fen, seq]() {
        if (seq != bookSeq_) return;   // a new game started meanwhile
        bookMovePending_ = false;
        if (!gameInProgress_ || game_->finished() || game_->ply() != ply || game_->fen() != fen) {
            // The position changed before the book move was due, so it no longer
            // applies. Play it anyway would corrupt the game; instead continue with a
            // normal search. Without this the engine could stay idle forever.
            maybeStartEngine();
            return;
        }
        if (!game_->play(m)) maybeStartEngine();
    });
    return true;
}

void MainWindow::choosePgnBook() {
    const QString start = pgnBookPath_.isEmpty() ? QString() : QFileInfo(pgnBookPath_).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Opening book from PGN"), start,
                                                      tr("PGN files (*.pgn);;All files (*)"));
    if (path.isEmpty()) return;
    QString err;
    const bool loaded = pgnBook_.loadFile(path, pgnBookPlies_, &err);
    if (!loaded) {
        pgnBook_.clear();
        if (clearBookAct_) clearBookAct_->setEnabled(false);
        QMessageBox::warning(this, tr("PGN opening book"),
                             err.isEmpty() ? tr("No games could be read from this file.") : err);
        return;
    }
    pgnBookPath_ = path;
    if (clearBookAct_) clearBookAct_->setEnabled(true);
    setStatusText(tr("PGN book: %1 — %2 games, %3 positions (depth %4 plies)")
                      .arg(QFileInfo(path).fileName())
                      .arg(pgnBook_.gameCount()).arg(pgnBook_.entryCount()).arg(pgnBookPlies_));
}

void MainWindow::clearPgnBook() {
    pgnBook_.clear();
    pgnBookPath_.clear();
    if (clearBookAct_) clearBookAct_->setEnabled(false);
    setStatusText(tr("PGN opening book cleared."));
}

void MainWindow::startEngine(EngineWorker* w) {
    if (!w || !w->isReady()) {
        QTimer::singleShot(60, this, [this]() { maybeStartEngine(); });
        return;
    }
    const int side = game_->position().stm;
    if (isPondering(side)) stopPondering(side);
    pendingEngineSide_ = side;
    if (!analysisMode_) {
        analysis_->setBoardPosition(game_->position(), game_->currentPly());
        analysis_->beginSession(w->name(), 1);
    }
    sendPosition(w);
    GoParams p;
    if (game_->timeControl().enabled) {
        p.wtime = int(std::max<qint64>(1, game_->remainingMs(WHITE)));
        p.btime = int(std::max<qint64>(1, game_->remainingMs(BLACK)));
        p.winc = int(game_->timeControl().incMs);
        p.binc = int(game_->timeControl().incMs);
    } else {
        p.movetime = 4000;
    }
    w->go(p);
    setStatusText(tr("%1 is thinking...").arg(w->name()));
    const int seq = ++goSeq_;
    QTimer::singleShot(45000, this, [this, side, seq]() {
        if (!gameInProgress_ || game_->finished()) return;
        if (pendingEngineSide_ != side || goSeq_ != seq) return;
        qDebug() << "[engine] 45s timeout fallback for side" << side;
        MoveList list;
        list.reserve(256);
        game_->position().genMoves(list);
        for (Move cand : list) {
            if (game_->position().isLegal(cand)) {
                pendingEngineSide_ = -1;
                game_->play(cand);
                setStatusText(tr("Engine timed out — fallback move played."));
                return;
            }
        }
    });
}

void MainWindow::sendPosition(EngineWorker* worker) {
    if (!worker) return;
    worker->setChess960(game_->position().isChess960());
    worker->setPosition(QString::fromStdString(game_->position().fen()), QString());
}

void MainWindow::handleEngineBestMove(int side, const QString& move, const QString& ponder) {
    if (!gameInProgress_ || game_->finished()) return;
    // Only accept a move from the side we are actually waiting for (normal or ponder-hit).
    if (pendingEngineSide_ != side) {
        qDebug() << "[engine] ignore bestmove from side" << side << "move" << move << "pending" << pendingEngineSide_;
        return;
    }
    // Clear any stale pondering state for this side.
    if (side == WHITE) ponderingWhite_ = false; else ponderingBlack_ = false;
    pendingEngineSide_ = -1;
    if (move.isEmpty() || move == "(none)" || move == "0000") {
        if (side == WHITE) ponderMoveWhite_.clear(); else ponderMoveBlack_.clear();
        return;
    }
    // Remember predicted reply so we can ponder after this move is played.
    if (side == WHITE) ponderMoveWhite_ = ponder.trimmed();
    else ponderMoveBlack_ = ponder.trimmed();
    qDebug() << "[engine] bestmove accepted from side" << side << "move" << move << "ponder" << ponder.trimmed();
    Move m = game_->position().parseUci(move.toStdString());
    if (m.isNull() || !game_->position().isLegal(m)) {
        // The bestmove belongs to a position that no longer matches the board (for
        // example the user rewound the history and continued on another line). Playing
        // a random fallback move would corrupt the game, so drop it and search again.
        qDebug() << "[engine] ignoring bestmove" << move << "for side" << side
                 << "- not legal in the current position";
        if (side == WHITE) ponderMoveWhite_.clear(); else ponderMoveBlack_.clear();
        if (gameInProgress_ && !game_->finished() && game_->currentPly() == game_->ply())
            QTimer::singleShot(0, this, [this]() { maybeStartEngine(); });
        return;
    }
    if (!game_->play(m)) {
        qDebug() << "[engine] failed to play bestmove" << move << "for side" << side;
        if (side == WHITE) ponderMoveWhite_.clear(); else ponderMoveBlack_.clear();
        return;
    }
}

void MainWindow::handleEngineDeath(int side, const QString& reason) {
    if (!gameInProgress_ || game_->finished()) return;
    QMessageBox::warning(this, tr("Engine problem"), reason);
    gameInProgress_ = false;
    board_->setInteractive(false);
    if (side == WHITE) game_->forceResult(GameResult::BlackWin, tr("White engine failed"));
    else game_->forceResult(GameResult::WhiteWin, tr("Black engine failed"));
}

void MainWindow::updateEvalFromInfo(int side, const EngineInfo& info) {
    // The tournament owns the board through its own Game, so gameInProgress_ stays
    // false there - without this check the eval bar froze for whole tournaments.
    const bool tournamentRunning = tournament_ && tournament_->running();
    if (!gameInProgress_ && !analysisMode_ && !tournamentRunning) return;
    int cp = info.hasMate ? (info.mate > 0 ? 10000 : -10000) : info.scoreCp;
    int signedCp = side == WHITE ? cp : -cp;
    // Mate distance has to follow the same side flip, otherwise a mate for Black
    // fills the bar as if White were winning.
    const int signedMate = info.hasMate ? (signedCp > 0 ? std::abs(info.mate) : -std::abs(info.mate)) : 0;
    evalBar_->setEval(signedCp, info.hasMate, signedMate);
    // During a tournament the active position belongs to the tournament's
    // game, not to the main window's game_, which stays where the user left it.
    Game* evalGame = game_;
    if (tournamentRunning) {
        if (Game* tg = tournament_->currentGame()) evalGame = tg;
    }
    if (evalGame) {
        const int ply = evalGame->currentPly();
        if (ply >= 0 && ply < evalHistory_.size()) evalHistory_[ply] = signedCp;
        else if (ply >= 0) { evalHistory_.resize(ply + 1, signedCp); evalHistory_[ply] = signedCp; }
        if (evalGraph_) evalGraph_->setHistory(evalHistory_, ply);
    }
    if (engineStats_) {
        engineStats_->setEval(signedCp, info.hasMate, signedMate);
        engineStats_->setSearch(info.depth, info.nodes, info.nps);
    }
    // Every number here is White's perspective (like the bar), so a mate against
    // White is labelled "-M3" instead of an ambiguous "M3".
    QString text = info.hasMate ? QString("%1M%2").arg(signedMate > 0 ? "" : "-").arg(std::abs(info.mate))
                                : QString("%1%2").arg(signedCp > 0 ? "+" : "").arg(signedCp / 100.0, 0, 'f', 2);
    evalLabel_->setText(text);
    setStatusText(tr("depth %1 · %2 kn/s · %3").arg(info.depth).arg(info.nps / 1000).arg(text));
}

// ------------------------------------------------------------------ analysis
void MainWindow::toggleAnalysis(bool on) {
    if (on && tournament_ && tournament_->running()) {
        analyseAction_->setChecked(false);
        setStatusText(tr("Stop the tournament before analysing."));
        return;
    }
    analysisMode_ = on;
    board_->clearArrows();
    if (on) {
        if (whiteEngine_) whiteEngine_->stop();
        if (blackEngine_) blackEngine_->stop();
        pendingEngineSide_ = -1;
        setInteractiveForTurn();
        startAnalysisSearch();
        setStatusText(tr("Analysis mode — engines will not move."));
    } else {
        stopAnalysisSearch();
        analysis_->endSession();
        evalBar_->setEval(0, false, 0);
        evalLabel_->setText("0.00");
        setInteractiveForTurn();
        setStatusText(tr("Analysis off"));
        if (gameInProgress_ && !game_->finished()) maybeStartEngine();
    }
    updateTurnIndicator();
}

void MainWindow::startAnalysisSearch() {
    stopAnalysisSearch();
    const QString id = whiteEngineCombo_->currentData().toString();
    EngineProfile* p = registry_->find(id);
    if (!p) return;
    analyser_ = new EngineWorker(*p, this);
    QString err;
    if (!analyser_->start(&err)) {
        setStatusText(tr("Analysis engine failed: %1").arg(err));
        analyser_ = nullptr;
        return;
    }
    analysis_->setBoardPosition(game_->position(), game_->currentPly());
    analysis_->beginSession(p->name, multiPv_);
    connect(analyser_, &EngineWorker::logLine, this, [this](const QString& t, bool fromEngine) {
        if (fromEngine) analysis_->appendRaw(t);
    });
    connect(analyser_, &EngineWorker::info, this, [this](const EngineInfo& info) {
        analysis_->addInfo(info);
        updateEvalFromInfo(game_->position().stm, info);
        // Use the panel's resolved line: it preserves the Chess960 castling flag,
        // so the arrow points at the king's destination instead of the rook.
        if (info.multipv == 1) {
            const QVector<Move> pv = analysis_->pvAt(0);
            if (!pv.isEmpty()) updateArrowFromPv(pv);
        }
    });
    auto runPtr = std::make_shared<std::function<void()>>();
    *runPtr = [this, runPtr]() {
        if (!analyser_) return;
        if (!analyser_->isReady()) { QTimer::singleShot(60, this, *runPtr); return; }
        sendPosition(analyser_);
        analyser_->setMultiPv(multiPv_);
        analyser_->setOption("UCI_AnalyseMode", true);
        GoParams p2;
        p2.infinite = true;
        analyser_->go(p2);
    };
    (*runPtr)();
}

void MainWindow::refreshAnalysisForPosition() {
    if (!analysisMode_ || !analyser_) return;
    analysis_->clear();
    analysis_->setBoardPosition(game_->position(), game_->currentPly());
    analyser_->stop();
    auto runPtr = std::make_shared<std::function<void()>>();
    auto tries = std::make_shared<int>(0);
    *runPtr = [this, runPtr, tries]() {
        if (!analyser_ || !analysisMode_) return;
        if (!analyser_->isReady()) {
            if (++*tries > 100) return;  // ~5 s, then give up quietly
            QTimer::singleShot(50, this, *runPtr);
            return;
        }
        sendPosition(analyser_);
        GoParams params;
        params.infinite = true;
        analyser_->go(params);
    };
    QTimer::singleShot(60, this, *runPtr);
}

void MainWindow::stopAnalysisSearch() {
    if (analyser_) {
        analyser_->stop();
        analyser_->quitGracefully();
        analyser_->deleteLater();
        analyser_ = nullptr;
    }
    analysis_->clear();
}

void MainWindow::abortHint() {
    if (hinter_) {
        hinter_->stop();
        hinter_->quitGracefully();
        hinter_->deleteLater();
        hinter_ = nullptr;
    }
}



void MainWindow::playEngineMove() {
    if (!gameInProgress_ || game_->finished()) {
        setStatusText(tr("Start or load a game to play an engine move."));
        return;
    }
    // Playing from an earlier position is allowed: the new move becomes the main line
    // and the old continuation is kept as a variation.
    const int stm = game_->position().stm;
    if (pendingEngineSide_ == stm) {
        setStatusText(tr("The engine is already thinking..."));
        return;
    }
    // In analysis mode the top line is already the engine's suggestion.
    if (analysisMode_ && analyser_) {
        const QVector<Move> pv = analysis_->pvAt(0);
        if (!pv.isEmpty() && game_->position().isLegal(pv.first())) {
            const Move m = pv.first();
            const QString san = QString::fromStdString(game_->position().toSan(m));
            if (game_->play(m)) {
                setStatusText(tr("Played engine move: %1").arg(san));
                return;
            }
        }
    }
    // Otherwise ask the engine directly. This also covers positions loaded from
    // FEN/PGN, where both sides are human and no analysis is running.
    if (mover_) {
        setStatusText(tr("The engine is still thinking..."));
        return;
    }
    const QString id = game_->position().stm == WHITE ? whiteEngineCombo_->currentData().toString()
                                                     : blackEngineCombo_->currentData().toString();
    EngineProfile* profile = registry_->find(id);
    if (!profile || !profile->isValid()) {
        setStatusText(tr("No engine available. Pick an engine for this side first."));
        return;
    }
    EngineWorker* worker = new EngineWorker(*profile, this);
    mover_ = worker;
    worker->setLogging(false);
    QString err;
    if (!worker->start(&err)) {
        mover_ = nullptr;
        worker->deleteLater();
        setStatusText(tr("Engine failed to start: %1").arg(err));
        return;
    }
    setStatusText(tr("Engine %1 is thinking...").arg(profile->name));
    const QPointer<EngineWorker> guard(worker);
    connect(worker, &EngineWorker::bestMove, this, [this, guard](const QString& mv, const QString&) {
        if (!guard || mover_ != guard.data()) return;
        if (mv.isEmpty() || mv == "(none)" || mv == "0000") {
            setStatusText(tr("The engine has no move in this position."));
            abortMover();
            return;
        }
        Move m = game_->position().parseUci(mv.toStdString());
        if (m.isNull() || !game_->position().isLegal(m)) {
            setStatusText(tr("The engine move is not legal for this position."));
            abortMover();
            return;
        }
        const QString san = QString::fromStdString(game_->position().toSan(m));
        if (!game_->play(m)) {
            setStatusText(tr("The engine move could not be played."));
            abortMover();
            return;
        }
        setStatusText(tr("Played engine move: %1").arg(san));
        abortMover();
    });
    connect(worker, &EngineWorker::engineDied, this, [this, guard](const QString& reason) {
        if (!guard || mover_ != guard.data()) return;
        setStatusText(tr("Engine move failed: %1").arg(reason));
        abortMover();
    });
    auto runPtr = std::make_shared<std::function<void()>>();
    auto tries = std::make_shared<int>(0);
    *runPtr = [this, guard, runPtr, tries]() {
        if (!guard || mover_ != guard.data()) return;
        if (!guard->isReady()) {
            if (++*tries > 200) {
                setStatusText(tr("The engine did not start in time."));
                abortMover();
                return;
            }
            QTimer::singleShot(50, this, *runPtr);
            return;
        }
        sendPosition(guard.data());
        GoParams params;
        params.movetime = 800;
        guard->go(params);
    };
    (*runPtr)();
    QTimer::singleShot(15000, this, [this, guard]() {
        if (!guard || mover_ != guard.data()) return;
        setStatusText(tr("The engine did not answer in time."));
        abortMover();
    });
}
void MainWindow::showHint() {
    if (!gameInProgress_ || game_->finished()) return;
    if (analysisMode_) {
        const QVector<Move> pv = analysis_->pvAt(0);
        if (!pv.isEmpty()) updateArrowFromPv(pv);
        return;
    }
    abortHint();
    const QString id = game_->position().stm == WHITE ? whiteEngineCombo_->currentData().toString()
                                                      : blackEngineCombo_->currentData().toString();
    EngineProfile* p = registry_->find(id);
    if (!p) return;
    hinter_ = new EngineWorker(*p, this);
    hinter_->setLogging(false);
    QString err;
    if (!hinter_->start(&err)) { hinter_ = nullptr; setStatusText(err); return; }
    connect(hinter_, &EngineWorker::bestMove, this, [this](const QString& mv, const QString&) {
        if (mv.isEmpty()) return;
        Move m = game_->position().parseUci(mv.toStdString());
        if (m.isNull()) return;
        QVector<BoardArrow> arrows;
        BoardArrow a;
        a.from = m.from();
        a.to = m.to();
        a.color = QColor(242, 196, 106, 230);
        arrows.push_back(a);
        board_->setArrows(arrows);
        setStatusText(tr("Hint: %1").arg(game_->position().toSan(m)));
        abortHint();
    });
    auto runPtr = std::make_shared<std::function<void()>>();
    *runPtr = [this, runPtr]() {
        if (!hinter_) return;
        if (!hinter_->isReady()) { QTimer::singleShot(50, this, *runPtr); return; }
        GoParams p2;
        p2.depth = 16;
        p2.movetime = 2500;
        hinter_->go(p2);
    };
    (*runPtr)();
}

void MainWindow::abortMover() {
    if (mover_) {
        mover_->stop();
        mover_->quitGracefully();
        mover_->deleteLater();
        mover_ = nullptr;
    }
}

void MainWindow::updateArrowFromPv(const QVector<Move>& pv) {
    QVector<BoardArrow> arrows;
    int i = 0;
    for (Move m : pv) {
        if (i++ > 4) break;
        BoardArrow a;
        a.from = m.from();
        a.to = m.to();
        const int alpha = std::max(70, 220 - i * 40);
        a.color = i == 1 ? QColor(120, 210, 255, 210) : QColor(120, 210, 255, alpha);
        a.width = i == 1 ? 0 : std::max(2, 14 - i * 2);
        arrows.push_back(a);
    }
    board_->setArrows(arrows);
}

void MainWindow::clearAnalysisArrows() { board_->clearArrows(); }

// ------------------------------------------------------------------ misc
void MainWindow::resignSide(int color) {
    if (!gameInProgress_ || game_->finished()) return;
    game_->resign(color);
}

void MainWindow::offerDraw() {
    if (!gameInProgress_ || game_->finished()) return;
    game_->declareDraw(tr("Draw agreed"));
}

void MainWindow::copyFen() {
    QApplication::clipboard()->setText(game_->fen());
    setStatusText(tr("FEN copied."));
}

void MainWindow::pasteFen() {
    const QString fen = QApplication::clipboard()->text().trimmed();
    if (fen.isEmpty()) { setStatusText(tr("Clipboard is empty.")); return; }
    QString err;
    if (!game_->setFen(fen, &err)) {
        QMessageBox::warning(this, tr("Invalid FEN"), err);
        return;
    }
    stopAll();
    gameInProgress_ = true;
    whiteHuman_ = true;
    blackHuman_ = true;
    whiteEngineId_.clear();
    blackEngineId_.clear();
    board_->setFlipped(game_->position().stm == BLACK);
    evalBar_->setFlipped(board_->flipped());
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();
    setStatusText(tr("Position loaded — you can play from here (both sides)."));
}

void MainWindow::savePgnDialog() {
    PgnDialog dlg(PgnDialog::Mode::Save, this);
    dlg.exec();
    QString path = dlg.filePath();
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Save PGN"), tr("Cannot write %1").arg(path));
        return;
    }
    f.write(game_->pgn().toUtf8());
    currentPgnPath_ = path;
    setStatusText(tr("Saved %1").arg(path));
}

void MainWindow::loadPgnDialog() {
    PgnDialog dlg(PgnDialog::Mode::Load, this);
    if (dlg.exec() != QDialog::Accepted) return;
    QString err;
    if (!game_->loadPgn(dlg.text(), &err)) {
        QMessageBox::warning(this, tr("Load PGN"), err);
        return;
    }
    evalHistory_ = QVector<int>(game_->ply() + 1, 0);
    game_->goToPly(game_->ply());
    stopAll();
    gameInProgress_ = true;
    whiteHuman_ = true;
    blackHuman_ = true;
    whiteEngineId_.clear();
    blackEngineId_.clear();
    evalBar_->setFlipped(board_->flipped());
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();
    currentPgnPath_ = dlg.filePath();
    dbGames_.clear();
    dbGameIndex_ = -1;
    if (!currentPgnPath_.isEmpty() && dlg.selectedGameIndex() >= 0) {
        QString listErr;
        if (arena::PgnBook::listGames(currentPgnPath_, dbGames_, &listErr) && !dbGames_.empty()) {
            dbGameIndex_ = dlg.selectedGameIndex();
            if (dbGameIndex_ >= (int)dbGames_.size()) dbGameIndex_ = (int)dbGames_.size() - 1;
            setStatusText(tr("PGN loaded (game %1/%2) — you can use Next/Prev in Game menu.").arg(dbGameIndex_+1).arg((int)dbGames_.size()));
            refreshDbGamesList();
        } else {
            setStatusText(tr("PGN loaded at final position — you can continue playing (both sides)."));
        }
    } else {
        setStatusText(tr("PGN loaded at final position — you can continue playing (both sides)."));
    }
    refreshDbGamesList();
}

void MainWindow::analyzeGame() {
    if (!game_ || game_->ply() == 0) {
        QMessageBox::information(this, tr("Game analysis"),
                                 tr("Play or load a game before starting the analysis."));
        return;
    }

    // Analyze a frozen snapshot so a live game cannot change while the engine
    // works through the mainline.
    const QString snapshot = game_->pgn();
    const bool clockWasRunning = game_->clockRunning();
    if (clockWasRunning) game_->stopClock();
    GameAnalysisDialog dialog(registry_, snapshot, whiteEngineId_, this);
    dialog.exec();
    if (clockWasRunning && gameInProgress_ && !game_->finished() && !game_->clockRunning())
        game_->startClock(game_->position().stm);
    if (!dialog.applyRequested()) return;

    if (game_->pgn() != snapshot) {
        QMessageBox::warning(this, tr("Game analysis"),
                             tr("The game changed during the analysis, so the annotations were not applied."));
        return;
    }

    const GameAnalysisResult& analysis = dialog.result();
    {
        QSignalBlocker blocker(game_);
        for (const AnalyzedMove& move : analysis.moves) {
            QString existing = game_->commentAt(move.ply);
            const bool hadAnalysis = existing.contains(QStringLiteral("[ArenaGUI]"));
            if (move.nag != 0) game_->setNag(move.ply, move.nag);
            else if (hadAnalysis) game_->setNag(move.ply, 0);

            const int marker = existing.indexOf(QStringLiteral("[ArenaGUI]"));
            if (marker >= 0) existing = existing.left(marker).trimmed();
            if (!move.comment.isEmpty())
                existing = existing.isEmpty() ? move.comment
                                              : existing + QLatin1Char(' ') + move.comment;
            if (hadAnalysis || !move.comment.isEmpty()) game_->setComment(move.ply, existing);
        }
    }
    game_->goToNode(game_->currentNode());
    moveList_->refresh();
    setStatusText(tr("Analysis annotations applied to the current game."));
}

void MainWindow::loadNextDbGame() {
    if (dbGames_.empty() || dbGameIndex_ < 0) return;
    if (dbGameIndex_ + 1 >= (int)dbGames_.size()) {
        setStatusText(tr("No more games in the database."));
        return;
    }
    dbGameIndex_++;
    QString err;
    if (!game_->loadPgn(dbGames_[dbGameIndex_].fullText, &err)) {
        QMessageBox::warning(this, tr("Load PGN"), err);
        return;
    }
    evalHistory_ = QVector<int>(game_->ply() + 1, 0);
    game_->goToPly(game_->ply());
    stopAll();
    gameInProgress_ = true;
    whiteHuman_ = true;
    blackHuman_ = true;
    whiteEngineId_.clear();
    blackEngineId_.clear();
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();
    const auto& g = dbGames_[dbGameIndex_];
    QString info = tr("Game %1/%2").arg(dbGameIndex_+1).arg((int)dbGames_.size());
    if (!g.white.isEmpty() || !g.black.isEmpty()) info += QString(": %1 - %2").arg(g.white.isEmpty()?"?":g.white).arg(g.black.isEmpty()?"?":g.black);
    setStatusText(info);
}

void MainWindow::loadPrevDbGame() {
    if (dbGames_.empty() || dbGameIndex_ <= 0) {
        setStatusText(tr("Already at the first game."));
        return;
    }
    dbGameIndex_--;
    QString err;
    if (!game_->loadPgn(dbGames_[dbGameIndex_].fullText, &err)) {
        QMessageBox::warning(this, tr("Load PGN"), err);
        return;
    }
    evalHistory_ = QVector<int>(game_->ply() + 1, 0);
    game_->goToPly(game_->ply());
    stopAll();
    gameInProgress_ = true;
    whiteHuman_ = true;
    blackHuman_ = true;
    whiteEngineId_.clear();
    blackEngineId_.clear();
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();
    const auto& g = dbGames_[dbGameIndex_];
    QString info = tr("Game %1/%2").arg(dbGameIndex_+1).arg((int)dbGames_.size());
    if (!g.white.isEmpty() || !g.black.isEmpty()) info += QString(": %1 - %2").arg(g.white.isEmpty()?"?":g.white).arg(g.black.isEmpty()?"?":g.black);
    setStatusText(info);
    refreshDbGamesList();
}

void MainWindow::restoreLastPgnDb() {
    if (lastPgnPath_.isEmpty()) return;
    QFileInfo fi(lastPgnPath_);
    if (!fi.exists() || !fi.isFile()) return;
    std::vector<arena::PgnGameInfo> games;
    QString err;
    if (!arena::PgnBook::listGames(lastPgnPath_, games, &err) || games.empty()) return;
    currentPgnPath_ = lastPgnPath_;
    dbGames_ = std::move(games);
    dbGameIndex_ = lastPgnGameIndex_;
    if (dbGameIndex_ < 0 || dbGameIndex_ >= (int)dbGames_.size()) dbGameIndex_ = 0;
    QString loadErr;
    if (!game_->loadPgn(dbGames_[dbGameIndex_].fullText, &loadErr)) {
        dbGames_.clear();
        dbGameIndex_ = -1;
        currentPgnPath_.clear();
        refreshDbGamesList();
        return;
    }
    evalHistory_ = QVector<int>(game_->ply() + 1, 0);
    game_->goToPly(game_->ply());
    gameInProgress_ = true;
    whiteHuman_ = true;
    blackHuman_ = true;
    whiteEngineId_.clear();
    blackEngineId_.clear();
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();
    refreshDbGamesList();
    setStatusText(tr("Restored last database: game %1/%2").arg(dbGameIndex_+1).arg((int)dbGames_.size()));
}

// ---------------------------------------------------------------- crash recovery
QString MainWindow::recoveryFilePath() const {
    if (!recoveryPathOverride_.isEmpty()) return recoveryPathOverride_;
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) dir = QDir::homePath() + "/.arenagui";
    return QDir(dir).filePath("recovery.json");
}

QJsonObject MainWindow::recoverySnapshot() const {
    QJsonObject out;
    out["format"] = 1;
    out["savedAt"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    out["pgn"] = game_->pgn();
    out["white"] = game_->tags().white;
    out["black"] = game_->tags().black;
    out["event"] = game_->tags().event;
    out["ply"] = game_->ply();
    out["currentPly"] = game_->currentPly();
    out["whiteHuman"] = whiteHuman_;
    out["blackHuman"] = blackHuman_;
    out["whiteEngine"] = whiteEngineId_;
    out["blackEngine"] = blackEngineId_;
    out["flipped"] = board_ && board_->flipped();
    out["tcEnabled"] = game_->timeControl().enabled;
    out["baseMs"] = double(game_->timeControl().baseMs);
    out["incMs"] = double(game_->timeControl().incMs);
    out["whiteMs"] = double(game_->remainingMs(WHITE));
    out["blackMs"] = double(game_->remainingMs(BLACK));
    out["clockRunning"] = game_->clockRunning();

    // Child indices from the root to the node on screen. The PGN already keeps
    // the variations, so this is enough to reopen the exact line after a crash.
    QVector<int> indices;
    for (MoveNode* n = game_->currentNode(); n && n->parent; n = n->parent) {
        const auto& siblings = n->parent->children;
        int index = -1;
        for (int i = 0; i < (int)siblings.size(); ++i) {
            if (siblings[i].get() == n) { index = i; break; }
        }
        if (index < 0) break;
        indices.prepend(index);
    }
    QJsonArray path;
    for (int index : indices) path.append(index);
    out["path"] = path;

    QJsonArray whiteClocks, blackClocks;
    for (qint64 ms : game_->mainlineClockMs(WHITE)) whiteClocks.append(double(ms));
    for (qint64 ms : game_->mainlineClockMs(BLACK)) blackClocks.append(double(ms));
    out["mainlineWhiteMs"] = whiteClocks;
    out["mainlineBlackMs"] = blackClocks;
    return out;
}

void MainWindow::saveRecovery() {
    if (restoringRecovery_ || !gameInProgress_ || game_->finished()) return;
    const QString path = recoveryFilePath();
    const QString dir = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dir)) {
        qWarning() << "[recovery] cannot create" << dir;
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "[recovery] cannot open" << path << file.errorString();
        return;
    }
    file.write(QJsonDocument(recoverySnapshot()).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        qWarning() << "[recovery] cannot write" << path << file.errorString();
        return;
    }
    recoveryDirty_ = false;
}

void MainWindow::clearRecovery() {
    const QString path = recoveryFilePath();
    if (!path.isEmpty()) QFile::remove(path);
    recoveryDirty_ = false;
}

bool MainWindow::maybeRestoreRecovery() {
    // Automated runs must never be blocked by a modal prompt or touch the
    // user's real recovery file.
    const QStringList args = QCoreApplication::arguments();
    const QStringList quietFlags = {QStringLiteral("--selftest"), QStringLiteral("--tourtest"),
                                    QStringLiteral("--autoplay"), QStringLiteral("--screenshot"),
                                    QStringLiteral("--updatecheck")};
    for (const QString& flag : quietFlags) {
        if (args.contains(flag)) return false;
    }

    const QString path = recoveryFilePath();
    QFile file(path);
    if (!file.exists()) return false;
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Restore game"),
                             tr("A recovery file was found but could not be read:\n%1").arg(path));
        clearRecovery();
        return true;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    const QJsonObject snapshot = doc.object();
    if (parseError.error != QJsonParseError::NoError || !doc.isObject() ||
        snapshot.value("pgn").toString().trimmed().isEmpty()) {
        QMessageBox::warning(this, tr("Restore game"),
                             tr("The recovery file is damaged and will be removed."));
        clearRecovery();
        return true;
    }

    const QString white = snapshot.value("white").toString(tr("White"));
    const QString black = snapshot.value("black").toString(tr("Black"));
    const int moves = snapshot.value("ply").toInt();
    const QDateTime savedAt = QDateTime::fromString(snapshot.value("savedAt").toString(), Qt::ISODate);
    const QString when = savedAt.isValid() ? savedAt.toLocalTime().toString("dd.MM.yyyy HH:mm:ss")
                                           : tr("unknown time");

    QMessageBox box(this);
    box.setWindowTitle(tr("Restore game"));
    box.setIcon(QMessageBox::Question);
    box.setText(tr("ArenaGUI did not close normally. Restore the unfinished game?"));
    box.setInformativeText(tr("%1 – %2\n%3 moves · saved %4").arg(white, black).arg(moves).arg(when));
    auto* restoreButton = box.addButton(tr("Restore"), QMessageBox::AcceptRole);
    auto* discardButton = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
    box.setDefaultButton(restoreButton);
    box.exec();
    if (box.clickedButton() == discardButton) {
        clearRecovery();
        return true;
    }
    if (box.clickedButton() != restoreButton) {
        // Closing the dialog postpones the decision; leave the file in place.
        return true;
    }

    QString error;
    if (!restoreRecoverySnapshot(snapshot, &error)) {
        QMessageBox::warning(this, tr("Restore game"),
                             tr("The saved game could not be restored:\n%1").arg(error));
        clearRecovery();
    }
    return true;
}

bool MainWindow::restoreRecoverySnapshot(const QJsonObject& snapshot, QString* error) {
    const QString pgn = snapshot.value("pgn").toString();
    if (pgn.trimmed().isEmpty()) {
        if (error) *error = tr("The recovery file does not contain a game.");
        return false;
    }

    restoringRecovery_ = true;
    gameInProgress_ = false;
    stopAll();

    QString loadError;
    if (!game_->loadPgn(pgn, &loadError)) {
        restoringRecovery_ = false;
        if (error) *error = loadError;
        return false;
    }

    whiteHuman_ = snapshot.value("whiteHuman").toBool(true);
    blackHuman_ = snapshot.value("blackHuman").toBool(true);
    whiteEngineId_ = snapshot.value("whiteEngine").toString();
    blackEngineId_ = snapshot.value("blackEngine").toString();

    QStringList missingEngines;
    auto checkEngine = [this, &missingEngines](int side) {
        bool& human = side == WHITE ? whiteHuman_ : blackHuman_;
        QString& id = side == WHITE ? whiteEngineId_ : blackEngineId_;
        if (human) return;
        if (!registry_->find(id)) {
            missingEngines << (id.isEmpty() ? (side == WHITE ? tr("White engine") : tr("Black engine")) : id);
            human = true;
            id.clear();
        }
    };
    checkEngine(WHITE);
    checkEngine(BLACK);

    TimeControl tc;
    tc.enabled = snapshot.value("tcEnabled").toBool(false);
    tc.baseMs = qint64(snapshot.value("baseMs").toDouble(180000));
    tc.incMs = qint64(snapshot.value("incMs").toDouble(0));
    if (tc.baseMs <= 0) tc.baseMs = 180000;
    if (tc.incMs < 0) tc.incMs = 0;
    game_->setTimeControl(tc);

    auto clockArray = [](const QJsonArray& array) {
        QVector<qint64> values;
        values.reserve(array.size());
        for (const QJsonValue& value : array) values.append(qint64(value.toDouble()));
        return values;
    };
    game_->setMainlineClockMs(WHITE, clockArray(snapshot.value("mainlineWhiteMs").toArray()));
    game_->setMainlineClockMs(BLACK, clockArray(snapshot.value("mainlineBlackMs").toArray()));

    MoveNode* target = game_->rootNode();
    bool pathOk = true;
    for (const QJsonValue& value : snapshot.value("path").toArray()) {
        const int index = value.toInt(-1);
        if (!target || index < 0 || index >= (int)target->children.size()) { pathOk = false; break; }
        target = target->children[index].get();
    }
    const int savedPly = std::clamp(snapshot.value("currentPly").toInt(game_->ply()), 0, game_->ply());
    if (pathOk && target) game_->goToNode(target);
    else game_->goToPly(savedPly);

    if (snapshot.contains("whiteMs"))
        game_->setRemaining(WHITE, qint64(snapshot.value("whiteMs").toDouble()));
    if (snapshot.contains("blackMs"))
        game_->setRemaining(BLACK, qint64(snapshot.value("blackMs").toDouble()));

    gameInProgress_ = !game_->finished();
    game_->stopClock();
    if (gameInProgress_ && tc.enabled && snapshot.value("clockRunning").toBool(false) &&
        game_->currentPly() == game_->ply()) {
        game_->startClock(game_->position().stm);
    }

    auto fallbackToHuman = [this](int side) {
        GameTags tags = game_->tags();
        if (side == WHITE) { whiteHuman_ = true; whiteEngineId_.clear(); tags.white = tr("Human"); }
        else { blackHuman_ = true; blackEngineId_.clear(); tags.black = tr("Human"); }
        game_->setTags(tags);
        whiteClock_->setPlayerName(game_->tags().white);
        blackClock_->setPlayerName(game_->tags().black);
    };

    if (gameInProgress_) {
        QString engineError;
        if (!whiteHuman_) {
            whiteEngine_ = createGameEngine(WHITE, &engineError);
            if (!whiteEngine_) {
                missingEngines << (whiteEngineId_.isEmpty() ? tr("White engine") : whiteEngineId_);
                fallbackToHuman(WHITE);
            }
        }
        if (!blackHuman_) {
            blackEngine_ = createGameEngine(BLACK, &engineError);
            if (!blackEngine_) {
                missingEngines << (blackEngineId_.isEmpty() ? tr("Black engine") : blackEngineId_);
                fallbackToHuman(BLACK);
            }
        }
    }

    if (whiteHuman_ && blackHuman_) game_->setMode(GameMode::HumanVsHuman);
    else if (!whiteHuman_ && !blackHuman_) game_->setMode(GameMode::EngineVsEngine);
    else game_->setMode(GameMode::HumanVsEngine);

    const GameTags& tags = game_->tags();
    whiteClock_->setPlayerName(tags.white);
    blackClock_->setPlayerName(tags.black);
    whiteClock_->setTimeMs(game_->remainingMs(WHITE));
    blackClock_->setTimeMs(game_->remainingMs(BLACK));
    whiteClock_->setLowTime(game_->remainingMs(WHITE) < 20000);
    blackClock_->setLowTime(game_->remainingMs(BLACK) < 20000);
    evalHistory_ = QVector<int>(game_->ply() + 1, 0);
    evalBar_->setEval(0, false, 0);
    evalBar_->setFlipped(snapshot.value("flipped").toBool(false));
    evalLabel_->setText("0.00");
    if (engineStats_) engineStats_->clear();
    analysis_->clear();
    board_->clearArrows();
    board_->setFlipped(snapshot.value("flipped").toBool(false));
    boardFromGame();
    setInteractiveForTurn();
    updateTurnIndicator();

    restoringRecovery_ = false;
    recoveryDirty_ = true;
    qInfo() << "[recovery] restored game ply=" << game_->ply()
            << "current=" << game_->currentPly()
            << "clockRunning=" << game_->clockRunning();
    setStatusText(gameInProgress_ ? tr("Game restored after an unexpected exit.")
                                  : tr("Restored game from the recovery file."));
    if (!missingEngines.isEmpty()) {
        QMessageBox::warning(this, tr("Restore game"),
                             tr("These engines are not available: %1\nThe game was restored with human control for those sides.")
                                 .arg(missingEngines.join(", ")));
    }
    if (gameInProgress_) maybeStartEngine();
    return true;
}

void MainWindow::refreshDbGamesList() {
    if (!dbGamesList_) return;
    dbGamesList_->clear();
    const QString filter = dbGamesFilter_ ? dbGamesFilter_->text().trimmed().toLower() : QString();
    for (int i = 0; i < (int)dbGames_.size(); ++i) {
        const auto& g = dbGames_[i];
        if (!filter.isEmpty()) {
            const QString hay = (g.white + " " + g.black + " " + g.event + " " + g.date + " " + g.result + " " + g.round).toLower();
            if (!hay.contains(filter)) continue;
        }
        QString label = QString::number(i + 1) + ". ";
        const QString w = g.white.isEmpty() ? "?" : g.white;
        const QString b = g.black.isEmpty() ? "?" : g.black;
        label += w + " - " + b;
        if (!g.result.isEmpty()) label += "  " + g.result;
        if (!g.date.isEmpty()) label += "  " + g.date;
        auto* item = new QListWidgetItem(label);
        item->setData(Qt::UserRole, i);
        if (i == dbGameIndex_) {
            item->setBackground(QColor(224, 169, 74, 70));
            item->setForeground(QColor("#ffe4b0"));
        }
        dbGamesList_->addItem(item);
    }
}

void MainWindow::beep(int kind) {
    if (!soundEnabled_) return;
    if (kind == 1 && captureSound_) captureSound_->play();
    else if (moveSound_) moveSound_->play();
}

void MainWindow::endControlEngines() {
    stopAllPondering();
    if (whiteEngine_) { whiteEngine_->quitGracefully(); whiteEngine_->deleteLater(); whiteEngine_ = nullptr; }
    if (blackEngine_) { blackEngine_->quitGracefully(); blackEngine_->deleteLater(); blackEngine_ = nullptr; }
    pendingEngineSide_ = -1;
}

void MainWindow::stopEngineMatch() {
    // Sending "stop" alone is not enough: the engine answers with bestmove,
    // that move gets played and maybeStartEngine() immediately hands the turn
    // to the other engine, so an engine match kept running forever.
    pendingEngineSide_ = -1;
    ++goSeq_;  // cancels the pending 45 s fallback-move timer
    ++bookSeq_; // cancels a queued opening-book move
    bookMovePending_ = false;
    stopAllPondering();
    if (whiteEngine_) whiteEngine_->stop();
    if (blackEngine_) blackEngine_->stop();
    // Hand both sides to the user so nothing restarts the engines.
    whiteHuman_ = true;
    blackHuman_ = true;
    if (game_) game_->setMode(GameMode::HumanVsHuman);
    if (game_) game_->stopClock();
    setInteractiveForTurn();
    updateTurnIndicator();
    setStatusText(tr("Engines stopped — you can play on by hand."));
}

void MainWindow::stopAll() {
    if (tournament_ && tournament_->running()) tournament_->stop();
    abortHint();
    abortMover();
    // Any book move queued for the previous game must never reach the new one.
    ++bookSeq_;
    bookMovePending_ = false;
    if (analyseAction_ && analyseAction_->isChecked()) {
        const bool blocked = analyseAction_->blockSignals(true);
        analyseAction_->setChecked(false);
        analyseAction_->blockSignals(blocked);
        analysisMode_ = false;
    }
    stopAnalysisSearch();
    stopAllPondering();
    endControlEngines();
    if (game_) game_->stopClock();
}

// ------------------------------------------------------------------ tournament
void MainWindow::showTournamentPosition(const QString& fen, Move lastMove) {
    if (ignoreMoves_) return;
    Position p;
    if (!p.setFen(fen.toStdString())) return;
    if (animEnabled_ && !lastMove.isNull()) board_->animateMove(lastMove, p.stm == WHITE ? BLACK : WHITE);
    board_->setPosition(p);
    board_->setLastMove(lastMove);
    board_->setCheckSquare(p.inCheck() ? p.king(p.stm) : -1);
    turnLabel_->setText(p.stm == WHITE ? tr("White to move") : tr("Black to move"));
    if (!lastMove.isNull()) beep(lastMove.isCapture() ? 1 : 0);
    moveList_->refresh();
    updateOpeningLabel(tournament_ ? tournament_->currentGame() : nullptr);
    // The captured panel is computed from the position on the board. During a
    // tournament that position belongs to the featured tournament game, not to
    // game_, which stays on the user's previous casual game.
    if (captured_) captured_->setPosition(p);
    if (engineStats_) {
        if (Game* tg = (tournament_ ? tournament_->currentGame() : nullptr))
            engineStats_->setPosition(p, tg->currentPly());
        else
            engineStats_->setPosition(p, -1);
    }
    // Keep the graph in sync with the tournament's own game. The main
    // window's game_ stays on its own position during a tournament, so
    // indexing the history by game_->currentPly() left the marker at the
    // first move forever.
    if (evalGraph_) {
        if (Game* tg = (tournament_ ? tournament_->currentGame() : nullptr)) {
            const int need = tg->ply() + 1;
            if (evalHistory_.isEmpty()) evalHistory_ = {0};
            if (evalHistory_.size() < need) evalHistory_.resize(need, evalHistory_.last());
            else if (evalHistory_.size() > need) evalHistory_.resize(need);
            evalGraph_->setHistory(evalHistory_, tg->currentPly());
        }
    }
}

void MainWindow::startTournament() {
    if (tournament_ && tournament_->running()) { setStatusText(tr("A tournament is already running.")); return; }
    const QString bookInfo = pgnBook_.isEmpty()
        ? QString()
        : tr("%1 games, %2 positions (first %3 plies)")
              .arg(pgnBook_.gameCount()).arg(pgnBook_.entryCount()).arg(PgnBook::bookPlies);
    TournamentDialog dlg(registry_, this, pgnBookPath_, bookInfo);
    if (dlg.exec() != QDialog::Accepted) return;
    TournamentConfig cfg = dlg.config();
    if (cfg.name.trimmed().isEmpty())
        cfg.name = tr("Tournament %1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH-mm"));

    // A save with this name means the tournament was interrupted (or the app
    // was closed) before all games were played.
    TournamentSave saved;
    bool resuming = false;
    QString saveError;
    if (TournamentRunner::loadSavedTournament(cfg.name, &saved, &saveError)) {
        QMessageBox box(this);
        box.setWindowTitle(tr("Tournament"));
        box.setIcon(QMessageBox::Question);
        box.setText(tr("A saved tournament named \"%1\" was found.").arg(saved.config.name));
        box.setInformativeText(tr("%1 of %2 games have been played. Continue from the next unplayed game, or start over from the beginning?")
                                   .arg(saved.gameIndex).arg(saved.pairings.size()));
        auto* resumeButton = box.addButton(tr("Resume"), QMessageBox::AcceptRole);
        auto* restartButton = box.addButton(tr("Start over"), QMessageBox::DestructiveRole);
        box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(resumeButton);
        box.exec();
        // Closing the dialog with X or Escape must not silently wipe the save.
        QAbstractButton* clicked = box.clickedButton();
        if (clicked != resumeButton && clicked != restartButton) return;
        if (clicked == resumeButton) {
            // The dialog value is the current resource setting; the saved
            // tournament value may be stale (for example an older save made
            // with parallel=1). Keep the user's choice when resuming.
            const int requestedParallel = std::clamp(cfg.parallelGames, 1, 32);
            cfg = saved.config;
            cfg.parallelGames = requestedParallel;
            saved.config.parallelGames = requestedParallel;
            resuming = true;
        } else {
            TournamentRunner::deleteSavedTournament(cfg.name);
            // Start over with the same name wipes the automatic PGN too, so the
            // new run does not append duplicate games. A manually chosen PGN is
            // left untouched.
            const QString autoPgn = TournamentRunner::defaultPgnPath(cfg.name);
            if (!cfg.pgnFile.trimmed().isEmpty() &&
                QString::compare(QDir::cleanPath(QFileInfo(cfg.pgnFile).absoluteFilePath()),
                                 QDir::cleanPath(QFileInfo(autoPgn).absoluteFilePath()),
                                 Qt::CaseInsensitive) == 0)
                QFile::remove(cfg.pgnFile);
        }
    } else if (QFile::exists(TournamentRunner::stateFilePath(cfg.name))) {
        const auto answer = QMessageBox::warning(
            this, tr("Tournament"),
            tr("A saved tournament with this name exists but could not be read:\n%1\n\nStarting now will overwrite it. Continue?")
                .arg(saveError),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
        TournamentRunner::deleteSavedTournament(cfg.name);
    }

    // Resolve the opening book. A resumed tournament uses the book recorded in
    // its save, not whatever happens to be selected in the dialog now.
    tournamentBookPath_.clear();
    if (resuming) {
        cfg.pgnBook = nullptr;
        if (!cfg.pgnBookPath.isEmpty()) {
            QString err;
            if (tournamentBook_.loadFile(cfg.pgnBookPath, pgnBookPlies_, &err)) {
                tournamentBookPath_ = cfg.pgnBookPath;
                cfg.pgnBook = &tournamentBook_;
            } else {
                QMessageBox::warning(this, tr("Tournament book"),
                                     tr("The saved opening book could not be loaded:\n%1\n\nThe tournament will continue without it.")
                                         .arg(err.isEmpty() ? cfg.pgnBookPath : err));
                cfg.pgnBookPath.clear();
            }
        }
    } else {
        // The dialog can pick its own PGN book; fall back to the one loaded from the Engine menu.
        const QString chosen = dlg.pgnBookPath();
        if (dlg.pgnBookCleared()) {
            cfg.pgnBook = nullptr;
        } else if (!chosen.isEmpty() && chosen != pgnBookPath_) {
            QString err;
            if (!tournamentBook_.loadFile(chosen, pgnBookPlies_, &err)) {
                tournamentBook_.clear();
                QMessageBox::warning(this, tr("Tournament book"),
                                     err.isEmpty() ? tr("No games could be read from this file.") : err);
                return;
            }
            tournamentBookPath_ = chosen;
            cfg.pgnBook = &tournamentBook_;
        } else if (!pgnBook_.isEmpty()) {
            cfg.pgnBook = &pgnBook_;
        }
        cfg.pgnBookPath = !tournamentBookPath_.isEmpty()
                              ? tournamentBookPath_
                              : (cfg.pgnBook == &pgnBook_ ? pgnBookPath_ : QString());
    }
    cfg.polyglotBook = polyglotBook_.isLoaded() ? &polyglotBook_ : nullptr;
    if (cfg.engineIds.size() < 2) {
        QMessageBox::information(this, tr("Tournament"), tr("Select at least two engines."));
        return;
    }
    if (resuming) {
        QStringList missing;
        for (const QString& id : cfg.engineIds)
            if (!registry_->find(id)) missing << id;
        if (!missing.isEmpty()) {
            QMessageBox::warning(this, tr("Tournament"),
                                 tr("The saved tournament uses engines that are not installed:\n%1\n\nAdd them in Engine Manager and try again.")
                                     .arg(missing.join('\n')));
            return;
        }
    }
    // Every tournament writes a PGN named after itself unless the user picked
    // another file explicitly.
    if (cfg.pgnFile.trimmed().isEmpty())
        cfg.pgnFile = TournamentRunner::defaultPgnPath(cfg.name);
    stopAll();
    if (tournament_) { tournament_->deleteLater(); tournament_ = nullptr; }
    gameInProgress_ = false;
    clearRecovery();
    board_->setInteractive(false);
    tournament_ = new TournamentRunner(cfg, registry_, this);
    connect(tournament_, &TournamentRunner::logMessage, this, [this](const QString& t) {
        if (t.contains("<--")) analysis_->appendRaw(t);
    });
    connect(tournament_, &TournamentRunner::gameStarted, this, [this](int n, const QString& w, const QString& b) {
        const int parallel = tournament_ ? tournament_->activeGameCount() : 1;
        const QString extra = parallel > 1 ? tr(" · %1 in parallel").arg(parallel) : QString();
        setStatusText(tr("Game %1/%2: %3 vs %4%5")
                          .arg(n).arg(tournament_->totalGames()).arg(w, b).arg(extra));
        whiteClock_->setPlayerName(w);
        blackClock_->setPlayerName(b);
        evalBar_->setEval(0, false, 0);
        evalLabel_->setText("0.00");
        if (auto* tg = tournament_->currentGame()) {
            moveList_->setGame(tg);
            moveList_->refresh();
            // Each tournament game gets a fresh evaluation history; otherwise
            // the graph kept the previous game's scores (or the main board's).
            evalHistory_ = QVector<int>(tg->ply() + 1, 0);
            if (evalGraph_) evalGraph_->setHistory(evalHistory_, tg->currentPly());
        }
    });
    connect(tournament_, &TournamentRunner::progress, this, [this](int done, int total) {
        tournamentProgress_->setMaximum(total);
        tournamentProgress_->setValue(done);
    });
    connect(tournament_, &TournamentRunner::standingsChanged, this, &MainWindow::refreshStandings);
    connect(tournament_, &TournamentRunner::gamePositionChanged, this, [this](const QString& fen, Move lastMove) {
        showTournamentPosition(fen, lastMove);
    });
    connect(tournament_, &TournamentRunner::engineSearchStarted, this, [this](int side, const QString& name, const QString& fen) {
        Position p;
        const bool fenOk = p.setFen(fen.toStdString());
        if (fenOk) analysis_->setBoardPosition(p);
        if (Game* tg = (tournament_ ? tournament_->currentGame() : nullptr)) {
            updateAnalysisCastling(tg, tg->currentPly());
            if (fenOk && engineStats_) engineStats_->setPosition(p, tg->currentPly());
        } else if (fenOk && engineStats_) {
            engineStats_->setPosition(p, -1);
        }
        analysis_->beginSession(tr("%1 · %2 to move").arg(name, side == WHITE ? tr("White") : tr("Black")), 1);
    });
    connect(tournament_, &TournamentRunner::engineThinking, this, [this](int side, const QString&, const arena::EngineInfo& info) {
        if (info.multipv == 1) updateEvalFromInfo(side, info);
        // The panel always shows the score from White's point of view, so the number
        // does not flip sign every time the other engine takes over the search.
        EngineInfo view = info;
        if (side == BLACK) {
            if (view.hasMate) view.mate = -view.mate;
            else view.scoreCp = -view.scoreCp;
        }
        analysis_->addInfo(view);
    });
    connect(tournament_, &TournamentRunner::gameFinished, this, [this](int, const QString&, const QString& resultText) {
        if (!resultText.isEmpty()) setStatusText(resultText);
        // Other parallel games may still be running; the featured one will
        // announce itself through gameStarted. Only leave the tournament view
        // when the whole tournament has stopped.
        if (!tournament_ || !tournament_->running()) {
            moveList_->setGame(game_);
            moveList_->refresh();
        }
        analysis_->endSession();
    });
    connect(tournament_, &TournamentRunner::gameClocks, this, [this](qint64 w, qint64 b) {
        updateClocks(WHITE, w);
        updateClocks(BLACK, b);
        whiteClock_->setActive(w < b);
        blackClock_->setActive(b <= w);
    });
    connect(tournament_, &TournamentRunner::finished, this, [this]() {
        setStatusText(tr("Tournament finished."));
        // A stopped tournament also emits finished: keep the real progress
        // instead of pretending every game was played.
        tournamentProgress_->setValue(tournament_ ? tournament_->gameNumber()
                                                  : tournamentProgress_->maximum());
        moveList_->setGame(game_);
        moveList_->refresh();
    });

    // live board follows the tournament game via a light poll timer
    auto* poll = new QTimer(tournament_);
    poll->setInterval(120);
    connect(poll, &QTimer::timeout, this, [this]() {
        if (!tournament_) return;
        // The runner owns the game; mirror it when available through signals
    });
    poll->start();

    if (resuming) {
        tournament_->resumeFromSave(saved);
        refreshStandings();
        tournamentProgress_->setMaximum(saved.pairings.size());
        tournamentProgress_->setValue(saved.gameIndex);
    } else {
        standings_->setRowCount(0);
    }
    tournament_->start();
    moveList_->refresh();
}

void MainWindow::stopTournament() {
    if (tournament_ && tournament_->running()) {
        tournament_->stop();
        // Keep the runner so the statistics dialog still works after stopping;
        // it is replaced when a new tournament starts.
        moveList_->setGame(game_);
        moveList_->refresh();
        setStatusText(tr("Tournament stopped."));
        return;
    }
    if (tournament_) {
        moveList_->setGame(game_);
        moveList_->refresh();
    }
    // The toolbar/menu "Stop" button is often used to stop an engine-vs-engine
    // match as well, not only a tournament.
    if (gameInProgress_ && (!whiteHuman_ || !blackHuman_)) {
        stopEngineMatch();
        return;
    }
    setStatusText(tr("Nothing to stop."));
}

void MainWindow::refreshStandings() {
    if (!tournament_) return;
    const auto& rows = tournament_->standings();
    standings_->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const Standing& s = rows[i];
        auto* name = new QTableWidgetItem(s.name);
        name->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        standings_->setItem(i, 0, name);
        auto centred = [](int v) {
            auto* item = new QTableWidgetItem(QString::number(v));
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };
        auto centredText = [](const QString& text) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            return item;
        };
        QString pts = QString::number(s.score(), 'f', 1);
        if (pts.endsWith(".0")) pts.chop(2);
        standings_->setItem(i, 1, centredText(pts));
        standings_->setItem(i, 2, centred(s.games));
        standings_->setItem(i, 3, centred(s.wins));
        standings_->setItem(i, 4, centred(s.draws));
        standings_->setItem(i, 5, centred(s.losses));
    }
}

void MainWindow::demoPosition() {
    game_->newGame();
    const char* moves = "e4 e5 Nf3 d6 d4 Bg4 dxe5 Bxf3 Qxf3 dxe5 Bc4 Nf6 Qb3 Qe7 Nc3 c6 Bg5";
    GameTags tags = game_->tags();
    tags.white = "Morphy";
    tags.black = "Duke of Brunswick";
    tags.event = "Paris Opera, 1858";
    tags.date = "1858.11.02";
    game_->setTags(tags);
    for (const QString& m : QString(moves).split(' ')) game_->playSan(m);
    whiteHuman_ = true;
    blackHuman_ = true;
    gameInProgress_ = true;
    game_->setMode(GameMode::HumanVsHuman);
    boardFromGame();
    setInteractiveForTurn();
    board_->setThemeId("marble");
    setStatusText(tr("Morphy – Duke of Brunswick, Paris Opera 1858"));
}

} // namespace arena

// ------------------------------------------------------------------ self test
namespace arena {

static void selftestLog(const QString& line) {
    QFile f("selftest.log");
    if (f.open(QIODevice::Append | QIODevice::Text)) f.write((line + QChar(10)).toUtf8());
}

void MainWindow::selfTest() {
    selftestLog("=== selftest start");

    // Two knights on different files and ranks can both reach d2. SAN must
    // include the file for each move; otherwise PGN readers see an ambiguous
    // move and tournament PGNs cannot be loaded back for statistics.
    {
        Position p;
        p.setFen("4k3/8/8/8/8/5N2/8/1N2K3 w - - 0 1");
        selftestLog(QString("san disambiguation b1d2=%1 f3d2=%2")
                        .arg(QString::fromStdString(p.toSan(p.parseUci("b1d2"))),
                             QString::fromStdString(p.toSan(p.parseUci("f3d2")))));
    }

    // Chess960 castling: king b1, rook a1. The castle and the ordinary king
    // step b1-c1 share from/to, so the castling flag must survive every layer.
    {
        Position p;
        p.setFen("4k3/8/8/8/8/8/8/RK6 w A - 0 1");
        const Move castle = p.parseUci("b1a1");
        selftestLog(QString("chess960 castle uci=%1 san=%2")
                        .arg(QString::fromStdString(p.uciMove(castle)),
                             QString::fromStdString(p.toSan(castle))));
        Game g;
        g.newGame("4k3/8/8/8/8/8/8/RK6 w A - 0 1");
        const bool castlePlayed = g.play(g.position().parseUci("b1a1"));
        selftestLog(QString("chess960 play castle=%1 fen=%2 san=%3 last=%4")
                        .arg(castlePlayed ? 1 : 0)
                        .arg(g.fen(), g.movetextSan(), g.lastMoveUci()));
        Game g2;
        g2.newGame("4k3/8/8/8/8/8/8/RK6 w A - 0 1");
        const bool kingPlayed = g2.play(g2.position().parseUci("b1c1"));
        selftestLog(QString("chess960 play king=%1 fen=%2 san=%3 last=%4")
                        .arg(kingPlayed ? 1 : 0)
                        .arg(g2.fen(), g2.movetextSan(), g2.lastMoveUci()));

        // The analysis panel resolves the engine PV before displaying it. That
        // lookup must keep the castling flag, otherwise b1a1 turns into a king
        // move and the SAN/arrow show the wrong thing. Test both an engine-style
        // plain from/to move and an already generated castling move.
        Game g3;
        g3.newGame("4k3/8/8/8/8/8/8/RK6 w A - 0 1");
        analysis_->setBoardPosition(g3.position());
        EngineInfo pvInfo;
        pvInfo.multipv = 1;
        pvInfo.depth = 10;
        pvInfo.pv.push_back(Move::make(makeSquare(1, 0), makeSquare(0, 0)));
        analysis_->addInfo(pvInfo);
        EngineInfo pvInfo2;
        pvInfo2.multipv = 2;
        pvInfo2.depth = 10;
        pvInfo2.pv.push_back(g3.position().parseUci("b1a1"));
        analysis_->addInfo(pvInfo2);
        for (int line = 0; line < 2; ++line) {
            const QVector<Move> pv = analysis_->pvAt(line);
            selftestLog(QString("chess960 pv%1 moves=%2 castle=%3 to=%4")
                            .arg(line + 1)
                            .arg(pv.size())
                            .arg(!pv.isEmpty() && pv.first().isCastle() ? 1 : 0)
                            .arg(pv.isEmpty() ? -1 : pv.first().to()));
        }
        analysis_->clear();
    }

    // Crash recovery round-trip: a game with a comment, a NAG, a side variation
    // and running clocks must come back on the exact node with the same times.
    {
        recoveryPathOverride_ = QDir(QDir::tempPath()).filePath("arenagui-selftest/recovery.json");
        QFile::remove(recoveryPathOverride_);
        whiteHuman_ = true;
        blackHuman_ = true;
        whiteEngineId_.clear();
        blackEngineId_.clear();
        TimeControl rtc;
        rtc.enabled = true;
        rtc.baseMs = 60000;
        rtc.incMs = 1000;
        game_->setTimeControl(rtc);
        game_->newGame();
        game_->playSan("e4");
        game_->playSan("e5");
        game_->playSan("Nf3");
        game_->playSan("Nc6");
        game_->setComment(1, "recovery comment");
        game_->setNag(1, 1);
        game_->goToPly(2);
        game_->playSan("Bc4");
        game_->goToPly(2);
        MoveNode* e5 = game_->rootNode()->children[0]->children[0].get();
        if (e5 && e5->children.size() > 1) game_->goToNode(e5->children[1].get());
        game_->setRemaining(WHITE, 41000);
        game_->setRemaining(BLACK, 52000);
        gameInProgress_ = true;
        recoveryDirty_ = true;
        saveRecovery();
        QFile savedFile(recoveryPathOverride_);
        const bool saved = savedFile.exists();
        QJsonObject snapshot;
        if (savedFile.open(QIODevice::ReadOnly))
            snapshot = QJsonDocument::fromJson(savedFile.readAll()).object();
        game_->newGame();
        gameInProgress_ = false;
        QString restoreError;
        const bool restored = saved && restoreRecoverySnapshot(snapshot, &restoreError);
        const bool variation = restored && game_->currentNode() &&
                               game_->currentNode()->san == "Nf3";
        const bool annotations = restored && game_->commentAt(1) == "recovery comment" &&
                                 game_->nagAt(1) == 1;
        const bool clocks = restored && game_->remainingMs(WHITE) == 41000 &&
                            game_->remainingMs(BLACK) == 52000;
        selftestLog(QString("recovery saved=%1 restored=%2 variation=%3 annotations=%4 clocks=%5 error=%6")
                        .arg(saved).arg(restored).arg(variation).arg(annotations).arg(clocks)
                        .arg(restoreError));
        clearRecovery();
        recoveryPathOverride_.clear();
        gameInProgress_ = false;
        game_->stopClock();
        game_->newGame();
        whiteHuman_ = true;
        blackHuman_ = true;
        boardFromGame();
    }

    // Captured pieces must be computed from the game shown on the board. The
    // tournament drives that board through showTournamentPosition(), so this
    // also guards the parallel-tournament case where game_ is a different game.
    {
        game_->newGame();
        boardFromGame();
        // After 1.e4 d5 2.exd5 Qxd5 3.Nc3 both sides have lost one pawn.
        const QString captureFen =
            "rnb1kbnr/ppp1pppp/8/3q4/8/2N5/PPPP1PPP/R1BQKBNR b KQkq - 1 3";
        showTournamentPosition(captureFen, Move());
        const int whitePawns = captured_ ? captured_->capturedCount(WHITE, PAWN) : -1;
        const int blackPawns = captured_ ? captured_->capturedCount(BLACK, PAWN) : -1;
        const int whiteKnights = captured_ ? captured_->capturedCount(WHITE, KNIGHT) : -1;
        const bool follow = whitePawns == 1 && blackPawns == 1 && whiteKnights == 0;
        selftestLog(QString("captured follow=%1 whitePawns=%2 blackPawns=%3 whiteKnights=%4")
                        .arg(follow).arg(whitePawns).arg(blackPawns).arg(whiteKnights));
        boardFromGame();
    }

    setStatusText("SELFTEST starting");
    ensureBundledEngine();
    const QString id = registry_->engines().isEmpty() ? QString() : registry_->engines().front().id;
    if (id.isEmpty()) { qWarning("selftest: no engine"); QApplication::quit(); return; }
    TimeControl tc;
    tc.enabled = true;
    tc.baseMs = 30000;
    tc.incMs = 100;
    startGame(QString(), true, id, false, tc, QString());

    auto click = [this](int sq) {
        const QPoint c = board_->squareRect(sq).center();
        QMouseEvent press(QEvent::MouseButtonPress, c, board_->mapToGlobal(c), Qt::LeftButton,
                          Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(board_, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, c, board_->mapToGlobal(c), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(board_, &release);
    };

    selftestLog("game started");
    QTimer::singleShot(400, this, [click]() {
        click(makeSquare(4, 1)); // e2
        click(makeSquare(4, 3)); // e4
        selftestLog("clicks sent");
    });

    QTimer::singleShot(3000, this, [this, id, click]() {
        selftestLog(QString("ply after human+engine = %1").arg(game_->ply()));
        selftestLog("fen = " + game_->fen());
        selftestLog("san = " + game_->movetextSan());
        // flip + theme + analysis smoke test
        board_->setFlipped(true);
        board_->setThemeId("walnut");
        selftestLog("toggling analysis on");
        analyseAction_->setChecked(true);
        selftestLog("inner timer armed");
        QTimer::singleShot(2500, this, [this, id, click]() {
            selftestLog("inner timer fired");
            selftestLog(QString("board size %1x%2 a1=%3,%4,%5,%6").arg(board_->width()).arg(board_->height()).arg(board_->squareRect(makeSquare(0,0)).x()).arg(board_->squareRect(makeSquare(0,0)).y()).arg(board_->squareRect(makeSquare(0,0)).width()).arg(board_->squareRect(makeSquare(0,0)).height()));
            const int baseSquare = board_->squareRect(makeSquare(4, 4)).width();
            const QPointF wheelPos(board_->width() / 2.0, board_->height() / 2.0);
            QWheelEvent zoomIn(wheelPos, board_->mapToGlobal(wheelPos.toPoint()), QPoint(0, 0), QPoint(0, 120),
                               Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QApplication::sendEvent(board_, &zoomIn);
            selftestLog(QString("board zoom %1 -> %2").arg(baseSquare).arg(board_->squareRect(makeSquare(4, 4)).width()));
            board_->resetView();
            selftestLog(QString("board zoom reset -> %1").arg(board_->squareRect(makeSquare(4, 4)).width()));
            auto* engineDock = findChild<QDockWidget*>("engineDock");
            auto* moveDock = findChild<QDockWidget*>("moveDock");
            if (engineDock) engineDock->hide();
            if (moveDock) addDockWidget(Qt::LeftDockWidgetArea, moveDock);
            resetPanelLayout(false);
            selftestLog(QString("layout reset state=%1 engineVisible=%2 moveRight=%3 engineW=%4 moveW=%5 activeMoves=%6")
                            .arg(defaultWindowState_.isEmpty() ? 0 : 1)
                            .arg(engineDock && !engineDock->isHidden() ? 1 : 0)
                            .arg(moveDock && dockWidgetArea(moveDock) == Qt::RightDockWidgetArea ? 1 : 0)
                            .arg(engineDock ? engineDock->width() : -1)
                            .arg(moveDock ? moveDock->width() : -1)
                            .arg(moveDock && moveDock->isVisible() ? 1 : 0));
            board_->grab().save("board.png");
            selftestLog(QString("analysis mode=%1 rows=%2").arg(analysisMode_).arg(analysis_->rowCount()));
            analyseAction_->setChecked(false);
            QString* dummy = nullptr;
            Q_UNUSED(dummy);
            // promotion test
            game_->setFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
            whiteHuman_ = true;
            blackHuman_ = false;
            gameInProgress_ = true;
            board_->setInteractive(true);
            board_->setHumanSide(WHITE);
            game_->setMode(GameMode::HumanVsHuman);
            QTimer::singleShot(200, this, [this, click]() {
                click(makeSquare(0, 6));
                click(makeSquare(0, 7));
                QTimer::singleShot(150, this, [this, click]() {
                    click(makeSquare(0, 7));
                    selftestLog("promo fen = " + game_->fen());
                });
            });
            QTimer::singleShot(900, this, [this]() {
                QString err;
                const bool pgnOk = game_->loadPgn(QString::fromLatin1("[Event \"t\"]\n\n1. e4 e5 2. Nf3 Nc6 1-0"), &err);
                selftestLog(QString("pgn load ok=%1 ply=%2 result=%3 err=%4").arg(pgnOk).arg(game_->ply()).arg(game_->resultString(), err));
                // Branch test: rewind to move 2 and play a different move. The new move
                // must become the main line (ply/currentPly stay in sync, engine can move)
                // while the old continuation is kept as a variation.
                game_->newGame();
                game_->playSan("e4");
                game_->playSan("e5");
                game_->playSan("Nf3");
                game_->playSan("Nc6");
                game_->goToPly(2);
                const bool branched = game_->playSan("Nc3");
                selftestLog(QString("branch test played=%1 ply=%2 current=%3 san=%4")
                                .arg(branched).arg(game_->ply()).arg(game_->currentPly())
                                .arg(game_->movetextSan()));
                // Continuing an old variation must bring it back as the main line too,
                // and the other line must stay in the tree as a variation.
                game_->goToPly(2);
                const bool reused = game_->playSan("Nc3");
                int branches = 0;
                if (!game_->rootNode()->children.empty()) {
                    MoveNode* e4 = game_->rootNode()->children[0].get();
                    if (!e4->children.empty()) branches = int(e4->children[0]->children.size());
                }
                selftestLog(QString("branch reuse played=%1 ply=%2 current=%3 variations=%4 san=%5")
                                .arg(reused).arg(game_->ply()).arg(game_->currentPly()).arg(branches)
                                .arg(game_->movetextSan()));
                boardFromGame();
            });
            QTimer::singleShot(1600, this, [this, id]() {
                QFile f("selftest.pgn");
                if (f.open(QIODevice::WriteOnly)) f.write(game_->pgn().toUtf8());
                selftestLog(QString("DONE ply=%1 result=%2").arg(game_->ply()).arg(game_->resultString()));
                const QPixmap pm = grab();
                pm.save("selftest.png");
                // Live branch test: White (human) rewinds in the history and plays a
                // different move. Black is an engine and must answer on the new main
                // line, which is exactly the bug reported from real play.
                TimeControl noTc;
                const int savedBookPlies = pgnBookPlies_;
                pgnBookPlies_ = 0;   // force a real engine search, not the opening book
                startGame(QString(), true, id, false, noTc, QString());
                game_->playSan("e4");
                game_->playSan("e5");
                game_->playSan("Nf3");
                game_->playSan("Nc6");
                game_->goToPly(2);
                const bool branchPlayed = game_->playSan("Nc3");
                selftestLog(QString("live branch start played=%1 ply=%2 current=%3 pending=%4")
                                .arg(branchPlayed).arg(game_->ply()).arg(game_->currentPly()).arg(pendingEngineSide_));
                QTimer::singleShot(6500, this, [this, savedBookPlies]() {
                    selftestLog(QString("live branch engine ply=%1 current=%2 san=%3")
                                    .arg(game_->ply()).arg(game_->currentPly()).arg(game_->movetextSan()));
                    // The "Play engine move" action must also work from a position in
                    // the history, not only from the last move of the game.
                    selftestLog("live engine button: pressing");
                    playEngineMove();
                    QTimer::singleShot(3000, this, [this, savedBookPlies]() {
                        selftestLog(QString("live engine button ply=%1 current=%2 san=%3")
                                        .arg(game_->ply()).arg(game_->currentPly()).arg(game_->movetextSan()));
                        pgnBookPlies_ = savedBookPlies;
                        QApplication::quit();
                    });
                });
            });
        });
    });

    QTimer::singleShot(60000, this, []() {
        qWarning("selftest: timeout");
        QApplication::quit();
    });
}

} // namespace arena

namespace arena {

void MainWindow::autoPlay(int moves) {
    selftestLog("=== autoplay start");
    ensureBundledEngine();
    const QString id = registry_->engines().isEmpty() ? QString() : registry_->engines().front().id;
    if (id.isEmpty()) { QApplication::quit(); return; }
    TimeControl tc;
    tc.enabled = true;
    tc.baseMs = 6000;
    tc.incMs = 60;
    startGame(id, false, id, false, tc, QString());
    connect(game_, &Game::gameEnded, this, [this, moves](GameResult r, const QString& reason) {
        selftestLog(QString("autoplay game over ply=%1 result=%2 reason=%3")
                        .arg(game_->ply()).arg(game_->resultString(), reason));
        QFile f("autoplay.pgn");
        if (f.open(QIODevice::WriteOnly)) f.write(game_->pgn().toUtf8());
        QTimer::singleShot(200, this, []() { QApplication::quit(); });
        Q_UNUSED(moves);
    });
    QTimer::singleShot(120000, this, [this]() {
        selftestLog(QString("autoplay timeout ply=%1").arg(game_->ply()));
        QFile f("autoplay.pgn");
        if (f.open(QIODevice::WriteOnly)) f.write(game_->pgn().toUtf8());
        QApplication::quit();
    });
}


EngineWorker* MainWindow::workerForSide(int side) const {
    return side == WHITE ? whiteEngine_ : blackEngine_;
}

bool MainWindow::isPondering(int side) const {
    return side == WHITE ? ponderingWhite_ : ponderingBlack_;
}

void MainWindow::stopPondering(int side) {
    if (!isPondering(side)) {
        if (side == WHITE) ponderMoveWhite_.clear(); else ponderMoveBlack_.clear();
        return;
    }
    EngineWorker* w = workerForSide(side);
    if (w && w->isSearching()) w->stop();
    if (side == WHITE) { ponderingWhite_ = false; ponderMoveWhite_.clear(); }
    else { ponderingBlack_ = false; ponderMoveBlack_.clear(); }
}

void MainWindow::stopAllPondering() {
    stopPondering(WHITE);
    stopPondering(BLACK);
    ponderMoveWhite_.clear();
    ponderMoveBlack_.clear();
}

void MainWindow::startPondering(int side, const QString& ponderMove) {
    const QString mv = ponderMove.trimmed();
    if (side == WHITE) ponderMoveWhite_.clear(); else ponderMoveBlack_.clear();
    if (mv.isEmpty() || mv == "(none)" || mv == "0000") { qDebug() << "[ponder] start: empty/none move for side" << side; return; }
    if (!gameInProgress_ || analysisMode_ || game_->finished()) { qDebug() << "[ponder] start: game not active"; return; }
    if (game_->currentPly() != game_->ply()) { qDebug() << "[ponder] start: not at tip"; return; }
    // Do not ponder on the side whose turn it is to move now.
    if (game_->position().stm == side) { qDebug() << "[ponder] start: side to move now" << side; return; }
    EngineWorker* w = workerForSide(side);
    if (!w) { qDebug() << "[ponder] start: no worker for side" << side; return; }
    if (!w->isReady()) { qDebug() << "[ponder] start: worker not ready for side" << side; return; }
    if (!w->profile().ponder) { qDebug() << "[ponder] start: ponder disabled in profile for" << w->name(); return; }
    // Avoid starting if this side is already the pending mover.
    if (pendingEngineSide_ == side) { qDebug() << "[ponder] start: pendingEngineSide_ matches" << side; return; }
    // If already pondering (e.g. stale), restart cleanly.
    if (isPondering(side)) stopPondering(side);
    w->setChess960(game_->position().isChess960());
    w->setPosition(QString::fromStdString(game_->position().fen()), mv);
    GoParams p;
    p.ponder = true;
    if (game_->timeControl().enabled) {
        p.wtime = int(std::max<qint64>(1, game_->remainingMs(WHITE)));
        p.btime = int(std::max<qint64>(1, game_->remainingMs(BLACK)));
        p.winc = int(game_->timeControl().incMs);
        p.binc = int(game_->timeControl().incMs);
    } else {
        p.movetime = 4000;   // avoid "infinite": after ponderhit engine must be able to return a move
    }
    w->go(p);
    if (side == WHITE) { ponderingWhite_ = true; ponderMoveWhite_ = mv; }
    else { ponderingBlack_ = true; ponderMoveBlack_ = mv; }
    qDebug() << "[ponder] started for side" << side << "predicted" << mv << "engine" << w->name();
    setStatusText(tr("%1 is pondering...").arg(w->name()));
}

} // namespace arena

#include "panels.h"
#include "theme.h"
#include "piecepainter.h"

#include <QPainter>
#include <QPainterPath>
#include <QHeaderView>
#include <QMenu>
#include <QInputDialog>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QScrollBar>
#include <QTime>
#include <QPolygonF>
#include <QFontMetrics>
#include <QStringList>
#include <QFormLayout>
#include <QPushButton>
#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <algorithm>
#include <functional>

namespace arena {

namespace {
QString formatClock(qint64 ms) {
    if (ms < 0) ms = 0;
    const qint64 totalSec = ms / 1000;
    const qint64 m = totalSec / 60;
    const qint64 s = totalSec % 60;
    if (ms < 20000) {
        const qint64 tenths = (ms % 1000) / 100;
        return QString("%1:%2.%3").arg(m).arg(s, 2, 10, QChar('0')).arg(tenths);
    }
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}
} // namespace

ClockWidget::ClockWidget(QWidget* parent) : QFrame(parent) {
    setObjectName("clock");
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 8, 12, 8);
    lay->setSpacing(2);
    nameLabel_ = new QLabel(tr("Player"), this);
    nameLabel_->setStyleSheet("font-weight:600;color:#9aa7b8;font-size:11px;letter-spacing:1px;");
    timeLabel_ = new QLabel("5:00", this);
    timeLabel_->setStyleSheet("font-size:26px;font-weight:700;font-family:'Consolas','DejaVu Sans Mono',monospace;");
    lay->addWidget(nameLabel_);
    lay->addWidget(timeLabel_);
    setMinimumWidth(150);
}

void ClockWidget::setPlayerName(const QString& name) {
    name_ = name;
    nameLabel_->setText(name.toUpper());
}

void ClockWidget::setTimeMs(qint64 ms) { timeLabel_->setText(formatClock(ms)); }

void ClockWidget::setActive(bool active) {
    active_ = active;
    timeLabel_->setStyleSheet(QString("font-size:26px;font-weight:700;font-family:'Consolas','DejaVu Sans Mono',monospace;color:%1;")
                                  .arg(active ? "#f2c46a" : "#eef2f7"));
    setStyleSheet(active ? "QFrame#clock{background:#232a36;border:1px solid #e0a94a;border-radius:10px;}"
                         : "QFrame#clock{background:#1b2029;border:1px solid #2c333f;border-radius:10px;}");
}

void ClockWidget::setLowTime(bool low) {
    if (low) timeLabel_->setStyleSheet("font-size:26px;font-weight:700;color:#ff6b6b;font-family:'Consolas',monospace;");
    else setActive(active_);
}

EvalBar::EvalBar(QWidget* parent) : QWidget(parent) { setMinimumWidth(28); setMaximumWidth(40); }

QSize EvalBar::sizeHint() const { return QSize(32, 240); }

void EvalBar::setEval(int cp, bool hasMate, int mate) {
    cp_ = cp;
    hasMate_ = hasMate;
    mate_ = mate;
    update();
}

void EvalBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect().adjusted(2, 2, -2, -2);

    // Dark (black's) side as a visible gradient so it stands out from the background.
    p.setPen(Qt::NoPen);
    QLinearGradient bg(r.topLeft(), r.bottomLeft());
    bg.setColorAt(0.0, QColor("#3a4352"));
    bg.setColorAt(1.0, QColor("#232a35"));
    p.setBrush(bg);
    p.drawRect(r);

    // The light fill is White's share, measured from the side White plays on.
    // Flipping the board mirrors the bar; it must not invert the evaluation.
    double whiteShare = 0.5;
    if (hasMate_) {
        whiteShare = mate_ > 0 ? 0.97 : 0.03;
    } else {
        whiteShare = 1.0 / (1.0 + std::exp(-cp_ / 320.0));
        whiteShare = std::clamp(whiteShare, 0.03, 0.97);
    }

    QRectF fill = r;
    fill.setHeight(r.height() * whiteShare);
    if (flipped_) fill.moveTop(r.top());
    else fill.moveBottom(r.bottom());
    QLinearGradient g(fill.topLeft(), fill.bottomLeft());
    g.setColorAt(0.0, QColor("#f5f3ec"));
    g.setColorAt(1.0, QColor("#d6d0c1"));
    p.setBrush(g);
    p.drawRect(fill);

    // Center line and outline for contrast against any background/theme.
    p.setPen(QPen(QColor(255, 255, 255, 55), 1));
    p.drawLine(QPointF(r.left() + 2, r.center().y()), QPointF(r.right() - 2, r.center().y()));
    p.setPen(QPen(QColor(255, 255, 255, 90), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(r);
}

MoveListWidget::MoveListWidget(QWidget* parent) : QTableWidget(parent) {
    setColumnCount(3);
    setHorizontalHeaderLabels({tr("#"), tr("White"), tr("Black")});
    verticalHeader()->setVisible(false);
    horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setShowGrid(false);
    setAlternatingRowColors(true);
    setFont(QFont(font().family(), 11));
    connect(this, &QTableWidget::cellClicked, this, &MoveListWidget::onClicked);
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        if (!game_) return;
        auto* it = itemAt(pos);
        if (!it) return;
        auto node = reinterpret_cast<MoveNode*>(it->data(Qt::UserRole).value<quintptr>());
        if (!node || node == game_->rootNode()) return;
        QMenu menu(this);
        struct N { const char* label; int nag; };
        const N nags[] = {{"!  Good move ($1)",1},{"?  Mistake ($2)",2},{"!! Brilliant ($3)",3},{"?? Blunder ($4)",4},{"!? Interesting ($5)",5},{"?! Dubious ($6)",6}};
        for (const auto& n : nags) {
            QAction* a = menu.addAction(tr(n.label));
            a->setCheckable(true);
            a->setChecked(node->nag == n.nag);
            connect(a, &QAction::triggered, this, [this, node, nag=n.nag]() { game_->setNag(node, nag); refresh(); });
        }
        menu.addSeparator();
        QAction* clear = menu.addAction(tr("Clear annotation"));
        connect(clear, &QAction::triggered, this, [this, node]() { game_->setNag(node, 0); refresh(); });
        menu.addSeparator();
        QAction* editCmt = menu.addAction(tr("Edit comment..."));
        connect(editCmt, &QAction::triggered, this, [this, node]() {
            bool ok = false;
            const QString cur = node->comment;
            const QString txt = QInputDialog::getMultiLineText(this, tr("Move comment"), tr("Comment:"), cur, &ok);
            if (ok) { game_->setComment(node, txt.trimmed()); refresh(); }
        });
        if (!node->comment.isEmpty()) {
            QAction* clearCmt = menu.addAction(tr("Clear comment"));
            connect(clearCmt, &QAction::triggered, this, [this, node]() { game_->setComment(node, QString()); refresh(); });
        }
        if (node->parent) {
            const auto& sibs = node->parent->children;
            auto itNode = std::find_if(sibs.begin(), sibs.end(), [&](const std::unique_ptr<MoveNode>& p){ return p.get() == node; });
            if (itNode != sibs.end() && itNode != sibs.begin()) {
                menu.addSeparator();
                QAction* promote = menu.addAction(tr("Promote variation"));
                connect(promote, &QAction::triggered, this, [this, node]() {
                    if (!node || !node->parent) return;
                    auto& sibs2 = node->parent->children;
                    auto it2 = std::find_if(sibs2.begin(), sibs2.end(), [&](const std::unique_ptr<MoveNode>& p){ return p.get() == node; });
                    if (it2 != sibs2.end() && it2 != sibs2.begin()) {
                        std::rotate(sibs2.begin(), it2, it2 + 1);
                        MoveNode* cur = game_->currentNode();
                        game_->goToNode(cur);
                        refresh();
                    }
                });
                QAction* delVar = menu.addAction(tr("Delete variation"));
                connect(delVar, &QAction::triggered, this, [this, node]() {
                    if (!node || !node->parent) return;
                    MoveNode* cur = game_->currentNode();
                    for (MoveNode* t = cur; t; t = t->parent) { if (t == node) { cur = node->parent; break; } }
                    auto& sibs2 = node->parent->children;
                    auto it2 = std::find_if(sibs2.begin(), sibs2.end(), [&](const std::unique_ptr<MoveNode>& p){ return p.get() == node; });
                    if (it2 != sibs2.end()) sibs2.erase(it2);
                    game_->goToNode(cur);
                    refresh();
                });
            }
        }
        menu.exec(viewport()->mapToGlobal(pos));
    });
}

void MoveListWidget::setGame(Game* game) {
    game_ = game;
    refresh();
}

QTableWidgetItem* MoveListWidget::makeMoveItem(MoveNode* node, bool variation) {
    if (!node) return nullptr;
    auto* item = new QTableWidgetItem(node->san + Game::nagString(node->nag));
    item->setTextAlignment(Qt::AlignCenter);
    item->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(node)));
    if (!node->comment.isEmpty()) item->setToolTip(node->comment);
    if (game_ && game_->currentNode() == node) {
        item->setBackground(QColor(224, 169, 74, 70));
        item->setForeground(QColor("#ffe4b0"));
    } else if (variation) {
        item->setForeground(QColor("#9fb3c8"));
    }
    return item;
}

void MoveListWidget::refresh() {
    const int scroll = verticalScrollBar()->value();
    clearContents();
    setRowCount(0);
    if (!game_ || !game_->rootNode()) return;

    std::function<void(MoveNode*, bool)> renderSeq = [&](MoveNode* start, bool variation) {
        MoveNode* n = start;
        while (n) {
            const int plyIdx = n->ply() - 1;
            const bool whiteMove = (plyIdx % 2 == 0);
            int row = -1; int col = whiteMove ? 1 : 2;
            if (whiteMove) {
                row = rowCount();
                insertRow(row);
                auto* num = new QTableWidgetItem(QString::number(plyIdx / 2 + 1) + ".");
                num->setForeground(variation ? QColor("#6f8aa6") : QColor("#7f8b9c"));
                num->setTextAlignment(Qt::AlignCenter);
                setItem(row, 0, num);
            } else {
                if (rowCount() > 0) {
                    int last = rowCount() - 1;
                    if (item(last, 1) && !item(last, 2)) row = last;
                }
                if (row < 0) {
                    row = rowCount();
                    insertRow(row);
                    auto* num = new QTableWidgetItem(QString::number(plyIdx / 2 + 1) + "...");
                    num->setForeground(variation ? QColor("#6f8aa6") : QColor("#7f8b9c"));
                    num->setTextAlignment(Qt::AlignCenter);
                    setItem(row, 0, num);
                }
            }
            setItem(row, col, makeMoveItem(n, variation));

            if (n->parent) {
                const auto& sibs = n->parent->children;
                auto itN = std::find_if(sibs.begin(), sibs.end(), [&](const std::unique_ptr<MoveNode>& p){ return p.get() == n; });
                if (itN != sibs.end()) {
                    for (auto jt = itN + 1; jt != sibs.end(); ++jt) {
                        renderSeq(jt->get(), true);
                    }
                }
            }
            n = n->children.empty() ? nullptr : n->children[0].get();
        }
    };

    if (!game_->rootNode()->children.empty()) {
        renderSeq(game_->rootNode()->children[0].get(), false);
    }

    if (autoScroll_ && rowCount() > 0) scrollToBottom();
    else verticalScrollBar()->setValue(scroll);
}

void MoveListWidget::onClicked(int row, int col) {
    Q_UNUSED(row);
    auto* item = this->item(row, col);
    if (!item) return;
    auto node = reinterpret_cast<MoveNode*>(item->data(Qt::UserRole).value<quintptr>());
    if (node) emit nodeActivated(node);
}


AnalysisPanel::AnalysisPanel(QWidget* parent) : QWidget(parent) {
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(6, 6, 6, 6);
    lay->setSpacing(4);
    header_ = new QLabel(tr("Analysis idle"), this);
    header_->setStyleSheet("color:#9aa7b8;font-size:11px;");
    footer_ = new QLabel(this);
    footer_->setStyleSheet("color:#6f7b8c;font-size:10px;");
    table_ = new QTableWidget(this);
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({tr("Eval"), tr("Depth"), tr("Best line")});
    table_->horizontalHeaderItem(0)->setTextAlignment(Qt::AlignCenter);
    table_->horizontalHeaderItem(1)->setTextAlignment(Qt::AlignCenter);
    table_->horizontalHeaderItem(2)->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setShowGrid(false);
    table_->setWordWrap(false);
    table_->verticalHeader()->setDefaultSectionSize(26);
    table_->verticalHeader()->setMinimumSectionSize(26);
    raw_ = new QPlainTextEdit(this);
    raw_->setReadOnly(true);
    raw_->setMaximumBlockCount(400);
    raw_->setFont(QFont("Consolas", 9));
    raw_->setMinimumHeight(70);
    raw_->setPlaceholderText(tr("UCI output of the engines is shown here."));
    auto* info = new QFrame(this);
    info->setObjectName(QStringLiteral("analysisPosition"));
    info->setFrameShape(QFrame::NoFrame);
    auto* infoLay = new QFormLayout(info);
    infoLay->setContentsMargins(8, 6, 8, 6);
    infoLay->setVerticalSpacing(2);
    infoLay->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    // Fonts and palettes instead of style sheets: a style sheet would freeze the
    // text colour at construction time, before the UI theme is applied.
    QFont mono("Consolas");
    mono.setStyleHint(QFont::Monospace);
    mono.setPixelSize(12);
    QFont keyFont = mono;
    keyFont.setPixelSize(11);

    auto* infoTitle = new QLabel(tr("POSITION"), info);
    QFont titleFont = keyFont;
    titleFont.setPixelSize(10);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
    infoTitle->setFont(titleFont);
    {
        QPalette tp = infoTitle->palette();
        tp.setColor(QPalette::WindowText, QColor("#7f8b9c"));
        infoTitle->setPalette(tp);
    }
    auto makeValue = [info, mono]() {
        auto* l = new QLabel(QStringLiteral("--"), info);
        l->setFont(mono);
        l->setTextInteractionFlags(Qt::TextSelectableByMouse);
        return l;
    };
    auto makeKey = [info, keyFont](const QString& text) {
        auto* l = new QLabel(text, info);
        l->setFont(keyFont);
        QPalette kp = l->palette();
        kp.setColor(QPalette::WindowText, QColor("#8b99ab"));
        l->setPalette(kp);
        return l;
    };
    turnValue_ = makeValue();
    materialValue_ = makeValue();
    movesValue_ = makeValue();
    castleValue_ = makeValue();
    epValue_ = makeValue();
    phaseValue_ = makeValue();
    fenValue_ = makeValue();
    fenValue_->setWordWrap(true);

    infoLay->addRow(infoTitle);
    infoLay->addRow(makeKey(tr("Turn")), turnValue_);
    infoLay->addRow(makeKey(tr("Material")), materialValue_);
    infoLay->addRow(makeKey(tr("Legal moves")), movesValue_);
    infoLay->addRow(makeKey(tr("Castling")), castleValue_);
    infoLay->addRow(makeKey(tr("En passant")), epValue_);
    infoLay->addRow(makeKey(tr("Phase")), phaseValue_);
    auto* fenRow = new QHBoxLayout();
    fenRow->setContentsMargins(0, 0, 0, 0);
    fenRow->addWidget(fenValue_, 1);
    auto* copyFen = new QPushButton(tr("Copy"), info);
    copyFen->setToolTip(tr("Copy the FEN of this position"));
    // Let the button use its full size hint: a fixed 70 px width clipped the
    // translated label ("Копирай" showed only its middle letters).
    fenRow->addWidget(copyFen);
    infoLay->addRow(makeKey(tr("FEN")), fenRow);
    connect(copyFen, &QPushButton::clicked, this, [this]() {
        if (QClipboard* cb = QApplication::clipboard())
            cb->setText(QString::fromStdString(pos_.fen()));
    });

    lay->addWidget(header_);
    lay->addWidget(table_, 0);
    lay->addWidget(info, 0);
    lay->addWidget(footer_);
    lay->addWidget(raw_, 1);
    fitTableHeight();
    connect(table_, &QTableWidget::cellClicked, this, [this](int row, int) {
        emit pvHovered(pvAt(row));
    });
}

void AnalysisPanel::setPlayedCastling(const QString& white, const QString& black) {
    castlingWhite_ = white;
    castlingBlack_ = black;
    if (!castleValue_) return;
    QStringList parts;
    if (!white.isEmpty()) parts << tr("W %1").arg(white);
    if (!black.isEmpty()) parts << tr("B %1").arg(black);
    // Stays empty until somebody actually castles, then it keeps saying what was played.
    castleValue_->setText(parts.join(" · "));
}

void AnalysisPanel::setBoardPosition(const Position& pos, int ply) {
    pos_ = pos;
    ply_ = ply;
    if (!turnValue_) return;

    int material[2] = {0, 0};
    int heavy[2] = {0, 0}; // non-pawn, non-king material
    int pawns[2] = {0, 0};
    static const int value[7] = {0, 100, 320, 330, 500, 900, 0};
    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            const int p = pos.board[makeSquare(f, r)];
            if (!p) continue;
            const int c = colorOf(p), t = typeOf(p);
            if (c < 0 || c > 1 || t < 1 || t > 6) continue;
            material[c] += value[t];
            if (t == PAWN) ++pawns[c];
            else if (t != KING) heavy[c] += value[t];
        }
    }
    const int diff = material[WHITE] - material[BLACK];

    const bool check = pos.inCheck();
    // The move number lives in the position itself, so it stays right even when the
    // panel is fed a bare FEN (tournament play) without a ply count.
    const int moveNo = std::max(1, pos.fullmove);
    turnValue_->setText(tr("%1 to move · move %2%3")
                            .arg(pos.stm == WHITE ? tr("White") : tr("Black"), QString::number(moveNo),
                                 check ? tr(" · check!") : QString()));
    {
        QPalette tp = turnValue_->palette();
        tp.setColor(QPalette::WindowText,
                    check ? QColor("#e2574c") : palette().color(QPalette::WindowText));
        turnValue_->setPalette(tp);
    }

    materialValue_->setText(QString("%1%2").arg(diff > 0 ? "+" : "").arg(diff / 100.0, 0, 'f', 1));
    {
        QPalette mp = materialValue_->palette();
        mp.setColor(QPalette::WindowText, diff > 0 ? QColor("#3fa96a")
                                         : diff < 0 ? QColor("#e2574c")
                                                    : palette().color(QPalette::WindowText));
        materialValue_->setPalette(mp);
    }

    Position copy = pos;
    movesValue_->setText(QString::number(copy.countLegalMoves()));


    QString ep = tr("none");
    if (pos.ep >= 0) {
        const int f = pos.ep & 7;
        const int r = pos.ep >> 4;
        if (f >= 0 && f < 8 && r >= 0 && r < 8)
            ep = QString(QChar('a' + f)) + QString::number(r + 1);
    }
    epValue_->setText(ep);

    QString phase;
    if (heavy[WHITE] <= 1300 && heavy[BLACK] <= 1300) phase = tr("Endgame");
    else if (moveNo <= 12) phase = tr("Opening");
    else phase = tr("Middlegame");
    phaseValue_->setText(phase);

    fenValue_->setText(QString::fromStdString(pos.fen()));
}

QVector<Move> AnalysisPanel::pvAt(int row) const {
    if (row < 0 || row >= lines_.size()) return {};
    return lines_[row].pv;
}

void AnalysisPanel::beginSession(const QString& engineName, int multiPv) {
    engineName_ = engineName;
    multiPv_ = std::max(1, multiPv);
    lines_.clear();
    table_->setRowCount(0);
    fitTableHeight();
    raw_->clear();
    header_->setText(tr("Analysing with %1 · MultiPV %2").arg(engineName).arg(multiPv_));
}

void AnalysisPanel::endSession() {
    header_->setText(tr("Analysis idle"));
}

void AnalysisPanel::clear() {
    lines_.clear();
    table_->setRowCount(0);
    fitTableHeight();
    footer_->clear();
    raw_->clear();
}

void AnalysisPanel::appendRaw(const QString& text) {
    raw_->appendPlainText(text);
}

void AnalysisPanel::addInfo(const EngineInfo& info) {
    Line l;
    l.multipv = info.multipv;
    l.depth = info.depth;
    l.score = info.scoreCp;
    l.mate = info.hasMate;
    l.pv = info.pv;
    if (info.hasMate) l.score = info.mate;

    Position pos = pos_;
    QVector<Move> resolvedPv;
    l.san.clear();
    for (int k = 0; k < info.pv.size(); ++k) {
        const Move raw = info.pv[k];
        // Generated moves (selftest, book) keep the castle flag: resolve them
        // directly first. Engine worker PVs are plain from/to moves, so fall
        // back to the UCI string, where a Chess960 castle (king-takes-rook)
        // becomes the generated castling move instead of a normal king step.
        Move resolved = pos.resolveMove(raw);
        if (resolved.isNull()) resolved = pos.parseUci(raw.uci());
        if (resolved.isNull() || !pos.isLegal(resolved)) {
            // An illegal first move means this line was computed for a different
            // position (e.g. a ponder search); showing it would only confuse.
            if (k == 0) {
                qDebug() << "[pv] dropped line, first move" << QString::fromStdString(raw.uci())
                         << "illegal in panel position" << QString::fromStdString(pos_.fen());
                return;
            }
            l.san.push_back(QString::fromStdString(raw.uci()));
            break;
        }
        l.san.push_back(QString::fromStdString(pos.toSan(resolved)));
        resolvedPv.push_back(resolved);
        pos.makeMove(resolved);
    }
    l.pv = resolvedPv;

    bool replaced = false;
    for (auto& existing : lines_) {
        if (existing.multipv == l.multipv) { existing = l; replaced = true; break; }
    }
    if (!replaced) lines_.push_back(l);
    std::stable_sort(lines_.begin(), lines_.end(), [](const Line& a, const Line& b) { return a.multipv < b.multipv; });
    rebuildRows();
    footer_->setText(tr("depth %1 · %2 nodes · %3 kn/s")
                         .arg(info.depth)
                         .arg(info.nodes)
                         .arg(info.nps / 1000));
}

void AnalysisPanel::fitTableHeight() {
    const int rows = std::max(3, table_->rowCount());
    int header = table_->horizontalHeader()->sizeHint().height();
    if (header <= 0) header = 26;
    const int h = header + rows * table_->verticalHeader()->defaultSectionSize() +
                  2 * table_->frameWidth() + 2;
    table_->setMaximumHeight(h);
    table_->setMinimumHeight(h);
}

void AnalysisPanel::rebuildRows() {
    table_->setRowCount(lines_.size());
    for (int i = 0; i < lines_.size(); ++i) {
        const Line& l = lines_[i];
        QString score;
        if (l.mate) score = QString("M%1").arg(std::abs(l.score));
        else score = QString("%1%2").arg(l.score > 0 ? "+" : "").arg(l.score / 100.0, 0, 'f', 2);
        auto* s = new QTableWidgetItem(score);
        s->setTextAlignment(Qt::AlignCenter);
        s->setForeground(l.mate ? QColor("#f2c46a") : (l.score > 40 ? QColor("#8fe3b0") : l.score < -40 ? QColor("#ff9b9b") : QColor("#dfe6ef")));
        auto* d = new QTableWidgetItem(QString::number(l.depth));
        d->setTextAlignment(Qt::AlignCenter);
        auto* pv = new QTableWidgetItem(l.san.join(' '));
        pv->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        table_->setItem(i, 0, s);
        table_->setItem(i, 1, d);
        table_->setItem(i, 2, pv);
    }
    fitTableHeight();
}

LogPanel::LogPanel(QWidget* parent) : QWidget(parent) {
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(6, 6, 6, 6);
    view_ = new QPlainTextEdit(this);
    view_->setReadOnly(true);
    view_->setMaximumBlockCount(4000);
    view_->setFont(QFont("Consolas", 9));
    lay->addWidget(view_);
}

void LogPanel::append(const QString& text, const QColor& color) {
    const QString stamp = QTime::currentTime().toString("HH:mm:ss");
    if (color.isValid())
        view_->appendHtml(QString("<span style='color:%1'>[%2] %3</span>")
                              .arg(color.name(), stamp, text.toHtmlEscaped()));
    else
        view_->appendPlainText(QString("[%1] %2").arg(stamp, text));
}

void LogPanel::clear() { view_->clear(); }

// ---------------------------------------------------------------- eval graph
EvalGraphWidget::EvalGraphWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(130);
    setMaximumHeight(200);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize EvalGraphWidget::sizeHint() const { return QSize(180, 160); }

void EvalGraphWidget::setHistory(const QVector<int>& evalsCp, int currentPly) {
    evalsCp_ = evalsCp;
    currentPly_ = currentPly;
    update();
}

void EvalGraphWidget::clear() { evalsCp_.clear(); currentPly_ = 0; update(); }

void EvalGraphWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Rounded card with a soft vertical gradient, so the graph reads as a
    // finished widget instead of a plain dark rectangle.
    const QRectF card = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    constexpr qreal corner = 8.0;
    QLinearGradient cardBg(card.topLeft(), card.bottomLeft());
    cardBg.setColorAt(0.0, QColor("#1d2430"));
    cardBg.setColorAt(0.5, QColor("#151a23"));
    cardBg.setColorAt(1.0, QColor("#10141b"));
    p.setPen(Qt::NoPen);
    p.setBrush(cardBg);
    p.drawRoundedRect(card, corner, corner);

    // Leave a narrow gutter on the right for the scale labels. The widget keeps
    // its previous size; only the internal drawing area changes.
    const QRectF plot = card.adjusted(8.0, 8.0, -27.0, -8.0);
    if (plot.width() < 20.0 || plot.height() < 20.0) {
        p.setPen(QPen(QColor(255, 255, 255, 32), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(card, corner, corner);
        return;
    }

    // Very subtle warm/cool tint: white's half on top, black's below.
    QLinearGradient tint(plot.topLeft(), plot.bottomLeft());
    tint.setColorAt(0.0, QColor(246, 238, 214, 10));
    tint.setColorAt(0.48, QColor(0, 0, 0, 0));
    tint.setColorAt(1.0, QColor(96, 124, 170, 18));
    p.fillRect(plot, tint);

    const double midY = plot.center().y();
    auto yForCp = [&](int cp) -> double {
        const double v = std::clamp(double(cp), -1000.0, 1000.0) / 1000.0;
        return midY - v * (plot.height() / 2.0 - 3.0);
    };

    // Pawn scale with a slightly stronger centre line. The edges of the plot
    // stand for +/-10 pawns; labelling those too would only crowd the corners.
    struct Tick { int cp; const char* text; };
    static const Tick ticks[] = {{500, "+5"}, {0, "0"}, {-500, "-5"}};
    QFont tickFont = p.font();
    tickFont.setPixelSize(9);
    for (const Tick& t : ticks) {
        const double y = yForCp(t.cp);
        p.setPen(QPen(QColor(255, 255, 255, t.cp == 0 ? 52 : 20), 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setFont(tickFont);
        p.setPen(QColor(255, 255, 255, t.cp == 0 ? 110 : 70));
        p.drawText(QRectF(plot.right() + 5.0, y - 6.0, card.right() - plot.right() - 9.0, 12.0),
                   Qt::AlignRight | Qt::AlignVCenter, QString::fromLatin1(t.text));
    }

    const int n = evalsCp_.size();
    const bool noData = n < 2 || std::all_of(evalsCp_.begin(), evalsCp_.end(),
                                             [](int v) { return v == 0; });
    if (noData) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(224, 169, 74, 170));
        p.drawEllipse(QPointF(plot.center().x(), midY), 3.0, 3.0);
        QFont f = p.font();
        f.setPixelSize(9);
        p.setFont(f);
        p.setPen(QColor(255, 255, 255, 90));
        const QString hint = QFontMetrics(f).elidedText(
            tr("waiting for evaluation"), Qt::ElideRight, int(plot.width() - 10.0));
        p.drawText(QRectF(plot.left(), midY - 19.0, plot.width(), 13.0),
                   Qt::AlignHCenter | Qt::AlignVCenter, hint);
        p.setPen(QPen(QColor(255, 255, 255, 32), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(card, corner, corner);
        return;
    }

    QVector<QPointF> pts;
    pts.reserve(n);
    const double dx = plot.width() / double(n - 1);
    for (int i = 0; i < n; ++i)
        pts.push_back(QPointF(plot.left() + dx * i, yForCp(evalsCp_[i])));

    // When the user browses an older move, only the played part is highlighted;
    // the remaining history stays faint.
    int vis = currentPly_;
    if (vis < 0 || vis >= n) vis = n - 1;

    QPainterPath curve;
    curve.moveTo(pts.front());
    for (int i = 1; i <= vis; ++i) curve.lineTo(pts[i]);

    if (vis > 0) {
        QPainterPath area = curve;
        area.lineTo(pts[vis].x(), midY);
        area.lineTo(pts.front().x(), midY);
        area.closeSubpath();

        // Fill above/below the centre line separately, so the area genuinely
        // shows who is better instead of the two fills covering each other.
        p.save();
        p.setClipRect(QRectF(plot.left(), plot.top(), plot.width(), midY - plot.top()));
        QLinearGradient whiteFill(plot.topLeft(), QPointF(plot.left(), midY));
        whiteFill.setColorAt(0.0, QColor(245, 240, 225, 74));
        whiteFill.setColorAt(1.0, QColor(245, 240, 225, 10));
        p.fillPath(area, whiteFill);
        p.restore();

        p.save();
        p.setClipRect(QRectF(plot.left(), midY, plot.width(), plot.bottom() - midY));
        QLinearGradient blackFill(QPointF(plot.left(), midY), plot.bottomLeft());
        blackFill.setColorAt(0.0, QColor(96, 124, 170, 10));
        blackFill.setColorAt(1.0, QColor(96, 124, 170, 70));
        p.fillPath(area, blackFill);
        p.restore();
    }

    p.save();
    p.setClipRect(plot);

    if (vis < n - 1) {
        QPainterPath future;
        future.moveTo(pts.front());
        for (int i = 1; i < n; ++i) future.lineTo(pts[i]);
        QPen dim(QColor(224, 169, 74, 62), 1.4);
        dim.setCapStyle(Qt::RoundCap);
        dim.setJoinStyle(Qt::RoundJoin);
        p.setPen(dim);
        p.setBrush(Qt::NoBrush);
        p.drawPath(future);
    }

    if (vis > 0) {
        QPen glow(QColor(232, 180, 90, 40), 5.0);
        glow.setCapStyle(Qt::RoundCap);
        glow.setJoinStyle(Qt::RoundJoin);
        p.setPen(glow);
        p.setBrush(Qt::NoBrush);
        p.drawPath(curve);

        QLinearGradient lineGrad(plot.topLeft(), plot.topRight());
        lineGrad.setColorAt(0.0, QColor("#c9973f"));
        lineGrad.setColorAt(0.55, QColor("#e8b45a"));
        lineGrad.setColorAt(1.0, QColor("#f6d489"));
        QPen line(QBrush(lineGrad), 1.9);
        line.setCapStyle(Qt::RoundCap);
        line.setJoinStyle(Qt::RoundJoin);
        p.setPen(line);
        p.drawPath(curve);
    }

    // Current move: a faint cursor plus a small warm glow on the point itself.
    const QPointF dot(pts[vis].x(), pts[vis].y());
    p.setPen(QPen(QColor(255, 255, 255, 26), 1, Qt::DashLine));
    p.drawLine(QPointF(dot.x(), plot.top()), QPointF(dot.x(), plot.bottom()));
    QRadialGradient halo(dot, 8.0);
    halo.setColorAt(0.0, QColor(255, 210, 120, 150));
    halo.setColorAt(0.55, QColor(255, 190, 90, 55));
    halo.setColorAt(1.0, QColor(255, 190, 90, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(halo);
    p.drawEllipse(dot, 8.0, 8.0);
    p.setBrush(QColor("#ffd479"));
    p.setPen(QPen(QColor(255, 248, 225, 190), 1));
    p.drawEllipse(dot, 3.2, 3.2);
    p.restore();

    p.setPen(QPen(QColor(255, 255, 255, 34), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(card, corner, corner);
}

// ---------------------------------------------------------------- captured
CapturedPiecesWidget::CapturedPiecesWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(64);
    setMaximumHeight(92);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    whiteCaps_.color = WHITE;
    blackCaps_.color = BLACK;
}

QSize CapturedPiecesWidget::sizeHint() const { return QSize(180, 76); }
QSize CapturedPiecesWidget::minimumSizeHint() const { return QSize(90, 60); }

void CapturedPiecesWidget::setPosition(const Position& pos) {
    int onBoard[2][7] = {{0}};
    // The board is a 128-square mailbox: square = (rank << 4) | file.
    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            const int p = pos.board[makeSquare(f, r)];
            if (!p) continue;
            const int c = colorOf(p);
            const int t = typeOf(p);
            if (c >= 0 && c < 2 && t >= 1 && t <= 6) onBoard[c][t]++;
        }
    }
    const int initial[7] = {0, 8, 2, 2, 2, 1, 1}; // -,P,N,B,R,Q,K
    for (int t = 1; t <= 6; ++t) {
        whiteCaps_.counts[t] = std::max(0, initial[t] - onBoard[BLACK][t]); // captured by white
        blackCaps_.counts[t] = std::max(0, initial[t] - onBoard[WHITE][t]); // captured by black
    }
    update();
}

int CapturedPiecesWidget::capturedCount(int color, int pieceType) const {
    if ((color != WHITE && color != BLACK) || pieceType < PAWN || pieceType > KING) return 0;
    return (color == WHITE ? whiteCaps_ : blackCaps_).counts[pieceType];
}

void CapturedPiecesWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const QRectF r = rect().adjusted(2, 2, -2, -2);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(20, 24, 32, 160));
    p.drawRect(r);

    auto drawRow = [&](const CapRow& row, const QRectF& area) {
        const int order[] = {QUEEN, ROOK, BISHOP, KNIGHT, PAWN};
        const int icon = int(std::min(area.height() - 4.0, 26.0));
        int x = int(area.left()) + 2;
        QFont f = p.font();
        f.setPixelSize(std::max(9, icon - 6));
        p.setFont(f);
        for (int t : order) {
            int n = row.counts[t];
            if (n <= 0) continue;
            const int pieceColor = (row.color == WHITE) ? BLACK : WHITE;
            const QPixmap px = piecePixmap(t, pieceColor, icon, pieceSetId_);
            const int y = int(area.top() + (area.height() - icon) / 2);
            p.drawPixmap(x, y, px);
            if (n > 1) {
                QFont cf = p.font();
                cf.setPixelSize(std::max(7, icon / 2));
                cf.setBold(true);
                p.setFont(cf);
                p.setPen(QColor("#0f141a"));
                const QString txt = QString::number(n);
                const QRect badge(x + icon - cf.pixelSize() - 3, y + icon - cf.pixelSize() - 2,
                                  cf.pixelSize() + 3, cf.pixelSize() + 2);
                p.drawText(badge.adjusted(1, 1, 1, 1), Qt::AlignCenter, txt);
                p.setPen(QColor("#ffe9b0"));
                p.drawText(badge, Qt::AlignCenter, txt);
                p.setFont(f);
            }
            x += icon + 1;
            if (x > area.right() - icon) break;
        }
    };

    const double rowH = r.height() / 2.0;
    drawRow(whiteCaps_, QRectF(r.left(), r.top(), r.width(), rowH));
    drawRow(blackCaps_, QRectF(r.left(), r.top() + rowH, r.width(), rowH));
    p.setPen(QPen(QColor(255, 255, 255, 40), 1));
    p.drawLine(QPointF(r.left(), r.center().y()), QPointF(r.right(), r.center().y()));
    p.setPen(QPen(QColor(255, 255, 255, 60), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(r);
}

// ---------------------------------------------------------------- engine stats
EngineStatsWidget::EngineStatsWidget(QWidget* parent) : QWidget(parent) {
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(6, 6, 6, 6);
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(2);

    auto makeLabel = [this](const QString& text, bool dim) {
        auto* l = new QLabel(text, this);
        l->setStyleSheet(dim ? QStringLiteral("color:#95a3b6;font-size:12px;letter-spacing:1px;")
                             : QStringLiteral("color:#eef2f7;font-size:15px;font-family:'Consolas','DejaVu Sans Mono',monospace;"));
        return l;
    };

    const QStringList names = {tr("EVAL"), tr("MATERIAL"), tr("MOVE"), tr("DEPTH"), tr("NODES"), tr("SPEED")};
    int row = 0;
    for (const QString& n : names) {
        grid->addWidget(makeLabel(n, true), row, 0);
        grid->setRowStretch(row, 1); // spread the rows over the whole panel height
        ++row;
    }
    row = 0;
    eval_ = makeLabel("—", false);
    material_ = makeLabel("—", false);
    move_ = makeLabel("—", false);
    depth_ = makeLabel("—", false);
    nodes_ = makeLabel("—", false);
    speed_ = makeLabel("—", false);
    for (QLabel* l : {eval_, material_, move_, depth_, nodes_, speed_}) {
        l->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        grid->addWidget(l, row++, 1);
    }
    grid->setColumnStretch(1, 1);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    setMinimumHeight(120);
}

void EngineStatsWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = rect().adjusted(2, 2, -2, -2);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(20, 24, 32, 160));
    p.drawRect(r);
    p.setPen(QPen(QColor(255, 255, 255, 60), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(r);
}

void EngineStatsWidget::setEval(int cp, bool hasMate, int mate) {
    if (!eval_) return;
    if (hasMate) {
        eval_->setText(QString("%1M%2").arg(mate > 0 ? "+" : "-").arg(std::abs(mate)));
        eval_->setStyleSheet("color:#f2c46a;font-size:16px;font-weight:700;font-family:'Consolas',monospace;");
    } else {
        eval_->setText(QString("%1%2").arg(cp > 0 ? "+" : "").arg(cp / 100.0, 0, 'f', 2));
        eval_->setStyleSheet(QString("color:%1;font-size:16px;font-weight:700;font-family:'Consolas',monospace;")
                                 .arg(cp > 60 ? "#8fe3b0" : cp < -60 ? "#ff9b9b" : "#eef2f7"));
    }
}

void EngineStatsWidget::setPosition(const Position& pos, int ply) {
    if (material_) {
        int onBoard[2][7] = {{0}};
        for (int r = 0; r < 8; ++r) {
            for (int f = 0; f < 8; ++f) {
                const int p = pos.board[makeSquare(f, r)];
                if (!p) continue;
                const int c = colorOf(p), t = typeOf(p);
                if (c >= 0 && c < 2 && t >= 1 && t <= 6) onBoard[c][t]++;
            }
        }
        static const int value[7] = {0, 100, 320, 330, 500, 900, 0};
        int diff = 0;
        for (int t = 1; t <= 5; ++t) diff += (onBoard[WHITE][t] - onBoard[BLACK][t]) * value[t];
        material_->setText(QString("%1%2").arg(diff > 0 ? "+" : "").arg(diff / 100.0, 0, 'f', 1));
        material_->setStyleSheet(QString("color:%1;font-size:15px;font-family:'Consolas',monospace;")
                                     .arg(diff > 0 ? "#8fe3b0" : diff < 0 ? "#ff9b9b" : "#eef2f7"));
    }
    if (move_) {
        const int moveNo = ply / 2 + 1;
        move_->setText(QString("%1 · %2").arg(moveNo).arg(ply));
    }
}

void EngineStatsWidget::setSearch(int depth, quint64 nodes, quint64 nps) {
    if (depth_) depth_->setText(depth > 0 ? QString::number(depth) : "—");
    auto fmt = [](quint64 v) -> QString {
        if (v >= 1000000ull) return QString("%1M").arg(v / 1000000.0, 0, 'f', 1);
        if (v >= 1000ull) return QString("%1k").arg(v / 1000.0, 0, 'f', 1);
        return QString::number(v);
    };
    if (nodes_) nodes_->setText(nodes ? fmt(nodes) : "—");
    if (speed_) speed_->setText(nps ? fmt(nps) + "/s" : "—");
}

void EngineStatsWidget::clear() {
    for (QLabel* l : {eval_, material_, move_, depth_, nodes_, speed_}) if (l) l->setText("—");
}

} // namespace arena

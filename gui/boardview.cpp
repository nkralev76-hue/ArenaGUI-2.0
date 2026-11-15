#include "boardview.h"
#include "piecepainter.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QKeyEvent>
#include <QApplication>
#include <QLinearGradient>
#include <QtMath>

namespace arena {

BoardView::BoardView(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    anim_.setDuration(220);
    anim_.setEasingCurve(QEasingCurve::OutCubic);
    connect(&anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        animValue_ = v.toReal();
        update();
    });
    connect(&anim_, &QVariantAnimation::finished, this, [this]() {
        animFrom_ = animTo_ = -1;
        update();
    });
    setMinimumSize(320, 320);
    QSizePolicy sp = sizePolicy();
    sp.setHeightForWidth(true);
    sp.setHorizontalPolicy(QSizePolicy::Expanding);
    sp.setVerticalPolicy(QSizePolicy::Expanding);
    setSizePolicy(sp);
}

BoardView::~BoardView() = default;

void BoardView::setPosition(const Position& p) {
    pos_ = p;
    selected_ = -1;
    legalForSelected_.clear();
    if (checkSq_ >= 0 && !pos_.inCheck()) checkSq_ = -1;
    update();
}

void BoardView::setFlipped(bool f) {
    if (flipped_ == f) return;
    flipped_ = f;
    update();
}

void BoardView::setThemeId(const QString& id) {
    themeId_ = id;
    update();
}

void BoardView::setPieceSetId(const QString& id) {
    pieceSetId_ = id;
    pieceCache_.clear();
    update();
}

void BoardView::setInteractive(bool on) {
    interactive_ = on;
    if (!on) { selected_ = -1; legalForSelected_.clear(); }
    update();
}

void BoardView::setHumanSide(int color) {
    humanSide_ = color;
    update();
}

void BoardView::setShowCoordinates(bool on) { showCoords_ = on; update(); }
void BoardView::setShowLegalMoves(bool on) { showLegal_ = on; update(); }
void BoardView::setShowLastMove(bool on) { showLastMove_ = on; update(); }
void BoardView::setBlindfold(bool on) { if (blindfold_ == on) return; blindfold_ = on; update(); }
void BoardView::setPieceSetScale(qreal s) { pieceScale_ = std::clamp<double>(s, 0.6, 1.15); pieceCache_.clear(); update(); }
void BoardView::setBoardOpacity(qreal o) { boardOpacity_ = std::clamp<double>(o, 0.35, 1.0); update(); }

void BoardView::animateMove(Move m, int movedColor) {
    animFrom_ = m.from();
    animTo_ = m.to();
    animColor_ = movedColor;
    animValue_ = 0.0;
    anim_.stop();
    anim_.setStartValue(0.0);
    anim_.setEndValue(1.0);
    anim_.start();
}

void BoardView::setLastMove(Move m) { lastMove_ = m; update(); }
void BoardView::setCheckSquare(int sq) { checkSq_ = sq; update(); }

void BoardView::setArrows(const QVector<BoardArrow>& arrows) { arrows_ = arrows; update(); }
void BoardView::addArrow(const BoardArrow& a) { arrows_.push_back(a); update(); }
void BoardView::clearArrows() { arrows_.clear(); update(); }
void BoardView::clearUserAnnotations() { userArrows_.clear(); userHighlights_.clear(); update(); }
void BoardView::setPremoving(bool on) { Q_UNUSED(on); }

void BoardView::setSearchingLine(const QVector<int>& squares) {
    Q_UNUSED(squares);
}

void BoardView::setSelected(int sq) {
    selected_ = sq;
    refreshLegal();
    emit selectionChanged(selected_);
    update();
}

void BoardView::refreshLegal() {
    legalForSelected_.clear();
    if (selected_ < 0) return;
    MoveList all;
    all.reserve(256);
    Position copy = pos_;
    copy.genMoves(all);
    for (Move m : all) {
        if (m.from() != selected_) continue;
        if (copy.isLegal(m)) legalForSelected_.push_back(m);
    }
}

void BoardView::geometryCalc() {
    const int margin = 4;
    const int avail = std::min(width(), height()) - 2 * margin;
    squareSize_ = std::max(18, avail / 8);
    if (squareSize_ < 24) squareSize_ = std::max(14, avail / 8);
    const int boardPx = squareSize_ * 8;
    const int ox = (width() - boardPx) / 2;
    const int oy = (height() - boardPx) / 2;
    boardOrigin_ = QPoint(ox, oy);
    boardRect_ = QRect(boardOrigin_, QSize(boardPx, boardPx));
}

QRect BoardView::squareRect(int sq) const {
    if (!onBoard(sq)) return QRect();
    int file = fileOf(sq), rank = rankOf(sq);
    if (flipped_) { file = 7 - file; rank = rankOf(sq); }
    const int x = file;
    const int y = flipped_ ? rank : 7 - rank;
    return QRect(boardOrigin_.x() + x * squareSize_, boardOrigin_.y() + y * squareSize_, squareSize_, squareSize_);
}

int BoardView::squareAt(const QPoint& p) const {
    if (!boardRect_.contains(p)) return -1;
    int x = (p.x() - boardOrigin_.x()) / squareSize_;
    int y = (p.y() - boardOrigin_.y()) / squareSize_;
    if (x < 0 || x > 7 || y < 0 || y > 7) return -1;
    if (flipped_) { x = 7 - x; y = 7 - y; }
    return makeSquare(x, 7 - y);
}

bool BoardView::canMovePiece(int sq) const {
    if (!interactive_ || sq < 0) return false;
    const int p = pos_.pieceAt(sq);
    if (!p) return false;
    if (colorOf(p) != pos_.stm) return false;
    if (humanSide_ >= 0 && pos_.stm != humanSide_) return false;
    return true;
}

void BoardView::tryMove(int from, int to) {
    if (from < 0 || to < 0) return;
    if (from == to) return;
    const int p = pos_.pieceAt(from);
    // Chess960: dragging the king onto its own rook means castling.
    if (typeOf(p) == KING && pos_.chess960) {
        MoveList candidates; candidates.reserve(256); pos_.genMoves(candidates);
        for (Move m : candidates) {
            if (!m.isCastle() || m.from() != from || !pos_.isLegal(m)) continue;
            const int sideIdx = (fileOf(m.to()) == 6) ? 1 : 0;
            if (to == m.to() || to == pos_.castleRook[colorOf(p)][sideIdx]) { emit moveRequested(m); return; }
        }
    }
    if (typeOf(p) != PAWN) {
        // In Chess960 also allow king-onto-rook gesture even if matched above only by to;
        // for non-castle moves, emit as usual.
        if (pos_.chess960) {
            // If dropping king on own rook in standard way failed to match, still try castle lookup
            // (handled above). Otherwise normal move.
        }
        emit moveRequested(Move::make(from, to));
        return;
    }
    const int lastRank = colorOf(p) == WHITE ? 7 : 0;
    if (rankOf(to) == lastRank) {
        promoActive_ = true;
        promoFrom_ = from;
        promoTo_ = to;
        promoHover_ = QUEEN;
        selected_ = -1;
        legalForSelected_.clear();
        update();
        return;
    }
    emit moveRequested(Move::make(from, to));
}

void BoardView::choosePromotion(int from, int to) {
    const int x = squareRect(to).x();
    const int y = squareRect(to).y();
    const int size = squareSize_;
    const bool white = pos_.stm == WHITE;
    for (int i = 0; i < 4; ++i) {
        const int type = QUEEN - i;
        const QRect r(x, white ? y - i * size : y + i * size, size, size);
        if (r.contains(mapFromGlobal(QCursor::pos())) || promoHover_ == type) {
            promoHover_ = type;
        }
    }
    Q_UNUSED(from);
}

void BoardView::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    pieceCache_.clear();
    geometryCalc();
}

void BoardView::paintEvent(QPaintEvent*) {
    geometryCalc();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    drawSquares(p);
    drawHighlights(p);
    drawPieces(p);
    drawArrows(p);
    drawCoordinates(p);

    if (promoActive_) drawPromotion(p);
}

void BoardView::drawSquares(QPainter& p) {
    const BoardTheme& theme = boardThemeById(themeId_);
    p.save();
    p.setOpacity(boardOpacity_);
    QPainterPath clip;
    clip.addRoundedRect(boardRect_, 8, 8);
    p.setClipPath(clip);
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        const QRect r = squareRect(sq);
        const bool light = ((fileOf(sq) + rankOf(sq)) & 1) == 1;
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        const QColor base = light ? theme.light : theme.dark;
        g.setColorAt(0.0, base.lighter(104));
        g.setColorAt(1.0, base.darker(104));
        p.fillRect(r, g);
        if (theme.woodGrain) {
            p.setOpacity(boardOpacity_ * 0.16);
            p.setPen(QPen(base.darker(125), 1));
            for (int i = 1; i < 5; ++i) {
                const int y = r.top() + r.height() * i / 5 + ((fileOf(sq) * 7 + i * 3) % 5);
                p.drawLine(r.left() + 2, y, r.right() - 2, y + ((sq & 1) ? 1 : -1));
            }
            p.setOpacity(boardOpacity_);
        }
    }
    p.restore();
}

void BoardView::drawHighlights(QPainter& p) {
    const BoardTheme& theme = boardThemeById(themeId_);
    p.save();
    p.setPen(Qt::NoPen);

    for (auto it = userHighlights_.constBegin(); it != userHighlights_.constEnd(); ++it) {
        if (!onBoard(it.key())) continue;
        p.setBrush(it.value());
        p.drawRect(squareRect(it.key()));
    }

    if (showLastMove_ && !lastMove_.isNull()) {
        p.setBrush(theme.highlight);
        p.drawRect(squareRect(lastMove_.from()));
        p.drawRect(squareRect(lastMove_.to()));
    }
    if (checkSq_ >= 0) {
        QRadialGradient rg(squareRect(checkSq_).center(), squareSize_ * 0.75);
        rg.setColorAt(0.0, theme.check);
        rg.setColorAt(1.0, QColor(theme.check.red(), theme.check.green(), theme.check.blue(), 0));
        p.setBrush(rg);
        p.drawRect(squareRect(checkSq_));
    }
    if (selected_ >= 0) {
        p.setBrush(QColor(255, 196, 64, 90));
        p.drawRect(squareRect(selected_));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 205, 90, 220), 2));
        p.drawRect(squareRect(selected_).adjusted(1, 1, -1, -1));
        p.setPen(Qt::NoPen);
    }
    if (showLegal_ && selected_ >= 0) {
        auto drawTarget = [&](int sq) {
            const QRect r = squareRect(sq);
            const bool occupied = pos_.pieceAt(sq) != 0 || sq == pos_.ep; // ep target visual
            // Also treat en-passant target specially if needed, but sq comes from moves
            if (occupied && !(pos_.chess960 && selected_ >= 0 && typeOf(pos_.pieceAt(selected_)) == KING && pos_.pieceAt(sq) != 0 && colorOf(pos_.pieceAt(sq)) == colorOf(pos_.pieceAt(selected_)) && typeOf(pos_.pieceAt(sq)) == ROOK)) {
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(theme.legalDot, squareSize_ * 0.09));
                p.drawEllipse(QRectF(r).adjusted(r.width() * 0.07, r.height() * 0.07, -r.width() * 0.07, -r.height() * 0.07));
                p.setPen(Qt::NoPen);
            } else {
                p.setBrush(theme.legalDot);
                const qreal d = squareSize_ * 0.26;
                p.drawEllipse(QRectF(r.center().x() - d / 2, r.center().y() - d / 2, d, d));
            }
        };
        for (Move m : legalForSelected_) {
            if (m.flags() == MF_EP) {
                const QRect r = squareRect(m.to());
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(theme.legalDot, squareSize_ * 0.09));
                p.drawEllipse(QRectF(r).adjusted(r.width() * 0.07, r.height() * 0.07, -r.width() * 0.07, -r.height() * 0.07));
                p.setPen(Qt::NoPen);
            } else {
                drawTarget(m.to());
            }
            // Chess960: also show the rook square as a castling target (king-onto-rook).
            if (m.isCastle() && pos_.chess960) {
                const int sideIdx = (fileOf(m.to()) == 6) ? 1 : 0;
                const int rSq = pos_.castleRook[pos_.stm][sideIdx];
                if (rSq >= 0 && rSq != m.to()) drawTarget(rSq);
            }
        }
    }
    p.restore();
}

// Pieces are rasterised once per (set, piece, size). Vector paths cost ~0.7 ms each,
// which dropped the move animation to a few frames on a large board.
QPixmap BoardView::piecePixmap(int piece, qreal sizeMul, int colorOverride) {
    const int px = qMax(8, qRound(squareSize_ * pieceScale_ * sizeMul));
    const qreal dpr = devicePixelRatioF();
    const int color = colorOverride >= 0 ? colorOverride : colorOf(piece);
    const QString key = QStringLiteral("%1|%2|%3|%4|%5")
                            .arg(pieceSetId_).arg(px).arg(typeOf(piece)).arg(color).arg(dpr, 0, 'f', 2);
    auto it = pieceCache_.find(key);
    if (it != pieceCache_.end()) return it.value();
    QPixmap pm(qRound(px * dpr), qRound(px * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter pp(&pm);
    pp.setRenderHint(QPainter::Antialiasing, true);
    pp.setRenderHint(QPainter::TextAntialiasing, true);
    pp.setRenderHint(QPainter::SmoothPixmapTransform, true);
    drawPiece(pp, typeOf(piece), color, QRectF(0, 0, px, px), 1.0, pieceSetId_);
    pp.end();
    pieceCache_.insert(key, pm);
    return pm;
}

static inline void blitPiece(QPainter& p, const QPixmap& img, const QPointF& center) {
    const QSizeF sz = img.deviceIndependentSize();
    p.drawPixmap(QRectF(center.x() - sz.width() / 2, center.y() - sz.height() / 2, sz.width(), sz.height()),
                 img, QRectF(img.rect()));
}

void BoardView::drawPieces(QPainter& p) {
    if (blindfold_) return;
    const int movingSq = animFrom_ >= 0 ? animTo_ : -1;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        const int piece = pos_.pieceAt(sq);
        if (!piece) continue;
        if (sq == movingSq) continue; // the animated copy is painted below
        blitPiece(p, piecePixmap(piece), squareRect(sq).center());
    }

    if (dragFrom_ >= 0 && dragging_) {
        const int piece = pos_.pieceAt(dragFrom_);
        if (piece) {
            const QPixmap img = piecePixmap(piece, 1.06);
            p.save();
            p.setOpacity(0.9);
            blitPiece(p, img, dragPos_);
            p.restore();
        }
    }

    if (animFrom_ >= 0) {
        const int piece = pos_.pieceAt(animTo_);
        if (piece) {
            const QPointF a = squareRect(animFrom_).center();
            const QPointF b = squareRect(animTo_).center();
            blitPiece(p, piecePixmap(piece, 1.0, animColor_), a + (b - a) * animValue_);
        }
    }
}
void BoardView::drawArrows(QPainter& p) {
    auto drawOne = [&](const BoardArrow& a) {
        if (!onBoard(a.from) || !onBoard(a.to)) return;
        const QPointF from = squareRect(a.from).center();
        const QPointF to = squareRect(a.to).center();
        const qreal head = squareSize_ * 0.32;
        QLineF line(from, to);
        if (line.length() < 1) return;
        const qreal len = line.length();
        line.setLength(len - head * 0.85);
        QPen pen(a.color, a.width > 0 ? a.width : std::max(3, squareSize_ / 10), Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.drawLine(line);
        const qreal ang = std::atan2(to.y() - from.y(), to.x() - from.x());
        QPolygonF arrowHead;
        arrowHead << to
                  << to - QPointF(std::cos(ang - 0.42) * head, std::sin(ang - 0.42) * head)
                  << to - QPointF(std::cos(ang + 0.42) * head, std::sin(ang + 0.42) * head);
        p.setPen(Qt::NoPen);
        p.setBrush(a.color);
        p.drawPolygon(arrowHead);
    };
    p.save();
    for (const BoardArrow& a : arrows_) drawOne(a);
    for (const BoardArrow& a : userArrows_) drawOne(a);
    if (rightDrag_ && rightStart_.y() >= 0) {
        const int from = squareAt(rightStart_);
        const int to = squareAt(rightCur_);
        if (onBoard(from) && onBoard(to) && from != to) {
            BoardArrow prev{from, to, QColor(0, 180, 80, 210), 0};
            drawOne(prev);
        }
    }
    p.restore();
}

void BoardView::drawCoordinates(QPainter& p) {
    if (!showCoords_) return;
    const BoardTheme& theme = boardThemeById(themeId_);
    p.save();
    QFont f = font();
    f.setPointSizeF(std::max(6.5, squareSize_ * 0.22));
    f.setBold(true);
    p.setFont(f);
    const int pad = std::max(2, squareSize_ / 14);
    for (int i = 0; i < 8; ++i) {
        const int file = flipped_ ? 7 - i : i;
        const int rank = flipped_ ? i : 7 - i;
        const QRect fileSq(boardOrigin_.x() + i * squareSize_, boardOrigin_.y() + 7 * squareSize_, squareSize_, squareSize_);
        const bool fileLight = ((file + (flipped_ ? 7 : 0)) & 1) == 1;
        p.setPen(fileLight ? theme.dark : theme.light);
        p.drawText(fileSq.adjusted(pad, 0, -pad, -pad), Qt::AlignRight | Qt::AlignBottom, QString(QChar('a' + file)));

        const QRect rankSq(boardOrigin_.x(), boardOrigin_.y() + i * squareSize_, squareSize_, squareSize_);
        const bool rankLight = (((flipped_ ? 7 : 0) + rank) & 1) == 1;
        p.setPen(rankLight ? theme.dark : theme.light);
        p.drawText(rankSq.adjusted(pad, pad, 0, 0), Qt::AlignLeft | Qt::AlignTop, QString::number(rank + 1));
    }
    p.restore();
}

void BoardView::drawPromotion(QPainter& p) {
    if (blindfold_) return;   // pieces are hidden in blindfold; picker would be meaningless
    const bool white = pos_.stm == WHITE;
    const int x = squareRect(promoTo_).x();
    const int y = squareRect(promoTo_).y();
    const int size = squareSize_;
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(10, 12, 16, 170));
    p.drawRect(boardRect_);
    for (int i = 0; i < 4; ++i) {
        const int type = QUEEN - i;
        const QRect r(x, white ? y - i * size : y + i * size, size, size);
        p.setBrush(promoHover_ == type ? QColor(224, 169, 74, 220) : QColor(28, 33, 42, 240));
        p.drawRoundedRect(r.adjusted(2, 2, -2, -2), 6, 6);
        drawPiece(p, type, white ? WHITE : BLACK, QRectF(r).adjusted(6, 6, -6, -6), 1.0, pieceSetId_);
    }
    p.restore();
}

void BoardView::mousePressEvent(QMouseEvent* e) {
    setFocus();
    if (promoActive_) {
        const bool white = pos_.stm == WHITE;
        const int x = squareRect(promoTo_).x();
        const int y = squareRect(promoTo_).y();
        const int size = squareSize_;
        for (int i = 0; i < 4; ++i) {
            const int type = QUEEN - i;
            const QRect r(x, white ? y - i * size : y + i * size, size, size);
            if (r.contains(e->pos())) {
                promoActive_ = false;
                emit moveRequested(Move::make(promoFrom_, promoTo_, type, pos_.pieceAt(promoTo_) ? MF_PROMO_CAPTURE : MF_PROMO));
                update();
                return;
            }
        }
        promoActive_ = false;
        update();
        return;
    }

    const int sq = squareAt(e->pos());
    if (e->button() == Qt::RightButton) {
        rightDrag_ = true;
        rightStart_ = e->pos();
        rightCur_ = e->pos();
        return;
    }
    if (e->button() != Qt::LeftButton) return;
    if (sq < 0) { selected_ = -1; legalForSelected_.clear(); clearUserAnnotations(); return; }

    if (selected_ >= 0 && sq != selected_) {
        bool isLegalTarget = false;
        for (Move m : legalForSelected_) {
            if (m.to() == sq) { isLegalTarget = true; break; }
            if (m.isCastle() && pos_.chess960) {
                const int sideIdx = (fileOf(m.to()) == 6) ? 1 : 0;
                if (pos_.castleRook[pos_.stm][sideIdx] == sq) { isLegalTarget = true; break; }
            }
        }
        if (isLegalTarget) {
            const int from = selected_;
            selected_ = -1;
            legalForSelected_.clear();
            tryMove(from, sq);
            return;
        }
    }

    if (canMovePiece(sq)) {
        if (selected_ == sq) { selected_ = -1; legalForSelected_.clear(); update(); return; }
        setSelected(sq);
        dragging_ = true;
        dragFrom_ = sq;
        dragPos_ = e->pos();
    } else {
        selected_ = -1;
        legalForSelected_.clear();
        update();
    }
}

void BoardView::mouseMoveEvent(QMouseEvent* e) {
    if (promoActive_) {
        const bool white = pos_.stm == WHITE;
        const int x = squareRect(promoTo_).x();
        const int y = squareRect(promoTo_).y();
        const int size = squareSize_;
        int h = -1;
        for (int i = 0; i < 4; ++i) {
            const QRect r(x, white ? y - i * size : y + i * size, size, size);
            if (r.contains(e->pos())) h = QUEEN - i;
        }
        if (h != promoHover_) { promoHover_ = h; update(); }
        return;
    }
    if (rightDrag_) { rightCur_ = e->pos(); update(); return; }
    const int sq = squareAt(e->pos());
    if (sq != hover_) {
        hover_ = sq;
        emit hoverSquare(sq);
        // No repaint here: the board must not react visually while the mouse
        // passes over it. Dragging below still follows the cursor.
    }
    if (dragging_) { dragPos_ = e->pos(); update(); }
}

void BoardView::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::RightButton && rightDrag_) {
        rightDrag_ = false;
        const int from = squareAt(rightStart_);
        const int to = squareAt(e->pos());
        rightStart_ = QPoint(-1, -1);
        if (onBoard(from) && onBoard(to)) {
            if (from == to) {
                if (!userHighlights_.contains(from)) userHighlights_.insert(from, QColor(0, 200, 0, 120));
                else if (userHighlights_[from].green() > 150 && userHighlights_[from].red() < 150) userHighlights_[from] = QColor(220, 0, 0, 120);
                else userHighlights_.remove(from);
            } else {
                BoardArrow a;
                a.from = from;
                a.to = to;
                a.color = QColor(0, 180, 80, 210);
                userArrows_.push_back(a);
                emit arrowDrawn(a);
            }
        } else {
            clearUserAnnotations();
        }
        update();
        return;
    }
    if (e->button() != Qt::LeftButton || !dragging_) { dragging_ = false; return; }
    dragging_ = false;
    const int target = squareAt(e->pos());
    const int from = dragFrom_;
    dragFrom_ = -1;
    if (onBoard(target) && target != from) {
        bool legalTarget = false;
        for (Move m : legalForSelected_) {
            if (m.to() == target) { legalTarget = true; break; }
            if (m.isCastle() && pos_.chess960) {
                const int sideIdx = (fileOf(m.to()) == 6) ? 1 : 0;
                if (pos_.castleRook[pos_.stm][sideIdx] == target) { legalTarget = true; break; }
            }
        }
        if (legalTarget) {
            selected_ = -1;
            legalForSelected_.clear();
            tryMove(from, target);
            return;
        }
    }
    update();
}

void BoardView::leaveEvent(QEvent* e) {
    hover_ = -1;
    update();
    QWidget::leaveEvent(e);
}

void BoardView::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) {
        selected_ = -1;
        legalForSelected_.clear();
        promoActive_ = false;
        clearUserAnnotations();
        update();
        return;
    }
    QWidget::keyPressEvent(e);
}

} // namespace arena

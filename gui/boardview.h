// Interactive chess board widget.
#pragma once

#include "../core/chess.h"
#include "theme.h"

#include <QWidget>
#include <QVariantAnimation>
#include <QVector>
#include <QHash>
#include <QPixmap>

namespace arena {

struct BoardArrow {
    int from = -1;
    int to = -1;
    QColor color = QColor(255, 190, 60, 200);
    int width = 0;
};

class BoardView : public QWidget {
    Q_OBJECT
public:
    explicit BoardView(QWidget* parent = nullptr);
    ~BoardView() override;

    void setPosition(const Position& pos);
    void setFlipped(bool flipped);
    bool flipped() const { return flipped_; }
    void setThemeId(const QString& id);
    QString themeId() const { return themeId_; }
    void setPieceSetId(const QString& id);
    QString pieceSetId() const { return pieceSetId_; }
    void setInteractive(bool on);
    void setHumanSide(int color); // -1 = both
    int humanSide() const { return humanSide_; }
    void setShowCoordinates(bool on);
    void setShowLegalMoves(bool on);
    void setShowLastMove(bool on);
    void setBlindfold(bool on);
    bool blindfold() const { return blindfold_; }
    void setPieceSetScale(qreal s);
    void setBoardScale(int pct);
    int boardScale() const { return boardScale_; }
    void setBoardOpacity(qreal o);
    void resetView();
    qreal zoom() const { return zoom_; }

    void animateMove(Move m, int movedColor);
    void setLastMove(Move m);
    void setCheckSquare(int sq);
    void setArrows(const QVector<BoardArrow>& arrows);
    void addArrow(const BoardArrow& a);
    void clearArrows(); // engine/PV arrows only
    void clearUserAnnotations();
    void setPremoving(bool on);
    void setSearchingLine(const QVector<int>& squares);

    QSize sizeHint() const override { int s = 720 * boardScale_ / 100; return QSize(s, s); }
    bool hasHeightForWidth() const override { return false; }
    int heightForWidth(int w) const override { return w; }
    QRect squareRect(int sq) const;
    int squareAt(const QPoint& p) const;

    void setSelected(int sq);
    int selectedSquare() const { return selected_; }
    void refreshLegal();

signals:
    void moveRequested(arena::Move m);
    void hoverSquare(int sq);
    void selectionChanged(int sq);
    void arrowDrawn(arena::BoardArrow arrow);
    void arrowsCleared();
    void boardContextMenuRequested(const QPoint& globalPos);

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void leaveEvent(QEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    void geometryCalc();
    void drawSquares(QPainter& p);
    void drawCoordinates(QPainter& p);
    void zoomAt(const QPointF& anchor, qreal factor);
    void clampPan();
    void drawHighlights(QPainter& p);
    void drawPieces(QPainter& p);
    QPixmap piecePixmap(int piece, qreal sizeMul = 1.0, int colorOverride = -1);
    void drawArrows(QPainter& p);
    void drawPromotion(QPainter& p);
    void choosePromotion(int from, int to);
    bool canMovePiece(int sq) const;
    void tryMove(int from, int to);

    Position pos_;
    QString themeId_ = "marble";
    QString pieceSetId_ = "classic";
    bool flipped_ = false;
    bool interactive_ = true;
    bool showCoords_ = true;
    bool showLegal_ = true;
    bool showLastMove_ = true;
    bool blindfold_ = false;
    int humanSide_ = -1;
    qreal pieceScale_ = 1.0;
    qreal boardOpacity_ = 1.0;
    int boardScale_ = 100;
    qreal zoom_ = 1.0;
    QPoint pan_;

    int selected_ = -1;
    int hover_ = -1;
    int checkSq_ = -1;
    Move lastMove_;
    MoveList legalForSelected_;

    bool dragging_ = false;
    QPoint dragPos_;
    int dragFrom_ = -1;

    bool panning_ = false;
    QPoint panStart_;
    QPoint panAtDrag_;

    QVariantAnimation anim_;
    int animFrom_ = -1, animTo_ = -1, animColor_ = 0;
    qreal animValue_ = 0.0;

    QVector<BoardArrow> arrows_;      // engine/PV arrows
    QVector<BoardArrow> userArrows_;  // user-drawn arrows
    QHash<int, QColor> userHighlights_; // user-marked squares
    bool rightDrag_ = false;
    QPoint rightStart_;
    QPoint rightCur_;

    // promotion popup
    bool promoActive_ = false;
    int promoFrom_ = -1, promoTo_ = -1;
    int promoHover_ = -1;

    QHash<QString, QPixmap> pieceCache_;
    QRect boardRect_;
    int squareSize_ = 64;
    int coordGutter_ = 0;
    QPoint boardOrigin_;
};

} // namespace arena

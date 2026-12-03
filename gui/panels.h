// Small reusable panels: clocks, move list, analysis lines, log.
#pragma once

#include "game.h"
#include "engineworker.h"
#include "../core/chess.h"

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QTableWidget>
#include <QPlainTextEdit>
#include <QVector>

namespace arena {

class ClockWidget : public QFrame {
    Q_OBJECT
public:
    explicit ClockWidget(QWidget* parent = nullptr);
    void setPlayerName(const QString& name);
    void setTimeMs(qint64 ms);
    void setActive(bool active);
    void setLowTime(bool low);
    QString playerName() const { return name_; }

private:
    QLabel* nameLabel_;
    QLabel* timeLabel_;
    QString name_;
    bool active_ = false;
};

class EvalBar : public QWidget {
    Q_OBJECT
public:
    explicit EvalBar(QWidget* parent = nullptr);
    void setEval(int cp, bool hasMate, int mate);
    void setFlipped(bool f) { flipped_ = f; update(); }
    void setOrientation(Qt::Orientation o) { orientation_ = o; update(); }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent*) override;

private:
    int cp_ = 0;
    int mate_ = 0;
    bool hasMate_ = false;
    bool flipped_ = false;
    Qt::Orientation orientation_ = Qt::Vertical;
};

class MoveListWidget : public QTableWidget {
    Q_OBJECT
public:
    explicit MoveListWidget(QWidget* parent = nullptr);
    void setGame(Game* game);
    void refresh();
    void setAutoScroll(bool on) { autoScroll_ = on; }
signals:
    void nodeActivated(arena::MoveNode* node);

private:
    void onClicked(int row, int col);
    QTableWidgetItem* makeMoveItem(MoveNode* node, bool variation);
    Game* game_ = nullptr;
    bool autoScroll_ = true;
};

class AnalysisPanel : public QWidget {
    Q_OBJECT
public:
    explicit AnalysisPanel(QWidget* parent = nullptr);
    void beginSession(const QString& engineName, int multiPv);
    void endSession();
    void addInfo(const EngineInfo& info);
    void appendRaw(const QString& text);
    void clear();
    void setBoardPosition(const Position& pos, int ply = -1);
    void setPlayedCastling(const QString& white, const QString& black);
    QVector<Move> pvAt(int row) const;
    int rowCount() const { return table_ ? table_->rowCount() : 0; }
signals:
    void pvHovered(const QVector<Move>& pv);

private:
    void rebuildRows();
    void fitTableHeight();
    struct Line {
        int multipv = 1;
        int depth = 0;
        int score = 0;
        bool mate = false;
        QVector<Move> pv;
        QStringList san;
        quint64 nodes = 0;
    };
    QTableWidget* table_;
    QLabel* header_;
    QLabel* footer_;
    QPlainTextEdit* raw_;
    QLabel* turnValue_;
    QLabel* materialValue_;
    QLabel* movesValue_;
    QLabel* castleValue_;
    QLabel* epValue_;
    QLabel* phaseValue_;
    QLabel* fenValue_;
    QString castlingWhite_;
    QString castlingBlack_;
    QVector<Line> lines_;
    Position pos_;
    int ply_ = -1;
    int multiPv_ = 1;
    QString engineName_;
};

class LogPanel : public QWidget {
    Q_OBJECT
public:
    explicit LogPanel(QWidget* parent = nullptr);
    void append(const QString& text, const QColor& color = QColor());
    void clear();
    QPlainTextEdit* view() const { return view_; }

private:
    QPlainTextEdit* view_;
};

class EvalGraphWidget : public QWidget {
    Q_OBJECT
public:
    explicit EvalGraphWidget(QWidget* parent = nullptr);
    void setHistory(const QVector<int>& evalsCp, int currentPly);
    void clear();
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QVector<int> evalsCp_; // signed cp per ply (mate mapped to +/-10000)
    int currentPly_ = 0;
};

class EngineStatsWidget : public QWidget {
    Q_OBJECT
public:
    explicit EngineStatsWidget(QWidget* parent = nullptr);
    void setEval(int cp, bool hasMate, int mate);
    void setPosition(const Position& pos, int ply);
    void setSearch(int depth, quint64 nodes, quint64 nps);
    void clear();

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QLabel* eval_ = nullptr;
    QLabel* material_ = nullptr;
    QLabel* move_ = nullptr;
    QLabel* depth_ = nullptr;
    QLabel* nodes_ = nullptr;
    QLabel* speed_ = nullptr;
};

class CapturedPiecesWidget : public QWidget {
    Q_OBJECT
public:
    explicit CapturedPiecesWidget(QWidget* parent = nullptr);
    void setPosition(const Position& pos);
    // Number of pieces of `pieceType` captured by `color`. Used by the
    // self-test to verify that the panel follows the displayed game.
    int capturedCount(int color, int pieceType) const;
    void setPieceSet(const QString& setId) { pieceSetId_ = setId; update(); }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent*) override;

private:
    struct CapRow { int color = WHITE; QVector<int> counts = QVector<int>(7, 0); };
    CapRow whiteCaps_; // pieces captured by white (black pieces missing)
    CapRow blackCaps_; // pieces captured by black (white pieces missing)
    QString pieceSetId_ = QStringLiteral("classic");
};

} // namespace arena

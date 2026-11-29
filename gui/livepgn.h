// Live PGN viewer: the current tournament game, updated after every move.
#pragma once

#include <QDialog>

class QLabel;
class QPlainTextEdit;

namespace arena {

class TournamentRunner;

class LivePgnDialog : public QDialog {
    Q_OBJECT
public:
    explicit LivePgnDialog(TournamentRunner* runner, QWidget* parent = nullptr);

private:
    void setPgn(const QString& pgn);

    TournamentRunner* runner_ = nullptr;
    QPlainTextEdit* editor_ = nullptr;
    QLabel* status_ = nullptr;
};

} // namespace arena

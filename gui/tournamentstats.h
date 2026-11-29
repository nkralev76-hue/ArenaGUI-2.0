// Tournament statistics: performance/CI/LOS, head-to-head matrix and openings.
#pragma once

#include <QDialog>

namespace arena {

class TournamentRunner;

class TournamentStatsDialog : public QDialog {
    Q_OBJECT
public:
    explicit TournamentStatsDialog(TournamentRunner* runner, QWidget* parent = nullptr);

private:
    TournamentRunner* runner_ = nullptr;
};

} // namespace arena

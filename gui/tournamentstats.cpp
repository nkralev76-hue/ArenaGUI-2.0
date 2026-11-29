#include "tournamentstats.h"
#include "tournament.h"

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QStringList>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QColor>

namespace arena {

namespace {

QTableWidgetItem* centeredItem(const QString& text) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

void setupTable(QTableWidget* table) {
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setWordWrap(false);
}

QString signedNumber(double value) {
    const QString text = QString::number(value, 'f', 0);
    return value > 0.0 ? QStringLiteral("+") + text : text;
}

QWidget* tableTab(QTabWidget* tabs, const QString& title, const QString& hint,
                  QTableWidget* table) {
    auto* page = new QWidget(tabs);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 6, 6, 6);
    auto* label = new QLabel(hint, page);
    label->setWordWrap(true);
    label->setStyleSheet("color:#8d9aab;");
    layout->addWidget(label);
    layout->addWidget(table, 1);
    tabs->addTab(page, title);
    return page;
}

} // namespace

TournamentStatsDialog::TournamentStatsDialog(TournamentRunner* runner, QWidget* parent)
    : QDialog(parent), runner_(runner) {
    setWindowTitle(tr("Tournament statistics"));
    resize(940, 640);

    auto* root = new QVBoxLayout(this);
    auto* tabs = new QTabWidget(this);
    root->addWidget(tabs, 1);

    const auto& standings = runner_->standings();

    // ---------------------------------------------------------- standings tab
    auto* standingsTable = new QTableWidget(tabs);
    standingsTable->setColumnCount(10);
    standingsTable->setHorizontalHeaderLabels({tr("#"), tr("Engine"), tr("G"), tr("W"), tr("D"),
                                               tr("L"), tr("Score"), tr("Perf"), tr("±95%"),
                                               tr("LOS")});
    setupTable(standingsTable);
    standingsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    standingsTable->setRowCount(standings.size());

    for (int i = 0; i < standings.size(); ++i) {
        const Standing& s = standings[i];
        standingsTable->setItem(i, 0, centeredItem(QString::number(i + 1)));

        auto* name = new QTableWidgetItem(s.name);
        name->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        standingsTable->setItem(i, 1, name);
        standingsTable->setItem(i, 2, centeredItem(QString::number(s.games)));
        standingsTable->setItem(i, 3, centeredItem(QString::number(s.wins)));
        standingsTable->setItem(i, 4, centeredItem(QString::number(s.draws)));
        standingsTable->setItem(i, 5, centeredItem(QString::number(s.losses)));
        standingsTable->setItem(i, 6, centeredItem(QString::number(s.percent(), 'f', 1) + "%"));

        auto* perf = centeredItem(s.games ? signedNumber(s.performance()) : QStringLiteral("—"));
        perf->setToolTip(tr("Performance rating relative to the field (0 = 50%). "
                            "Scores of 0%/100% are shown as ±800."));
        standingsTable->setItem(i, 7, perf);

        const double margin = performanceMargin95(s);
        auto* marginItem = centeredItem(margin < 0.0 ? QStringLiteral("—")
                                                     : "±" + QString::number(margin, 'f', 0));
        marginItem->setToolTip(tr("95% confidence interval half-width, in Elo."));
        standingsTable->setItem(i, 8, marginItem);

        if (i == 0) {
            auto* los = centeredItem(QStringLiteral("—"));
            los->setToolTip(tr("Tournament leader."));
            standingsTable->setItem(i, 9, los);
        } else {
            const double los = runner_->losVsLeader(s);
            auto* losItem = centeredItem(QString::number(los * 100.0, 'f', 1) + "%");
            losItem->setToolTip(tr("Probability that %1 is stronger than the leader (%2), "
                                   "estimated from all played games.")
                                    .arg(s.name, standings.front().name));
            standingsTable->setItem(i, 9, losItem);
        }
    }
    tableTab(tabs, tr("Standings"),
             tr("Ranking: points, then wins, then performance. "
                "Perf is relative to the field; ±95% is its confidence interval."),
             standingsTable);

    // ------------------------------------------------------ head-to-head tab
    auto* h2hTable = new QTableWidget(tabs);
    const int count = standings.size();
    h2hTable->setRowCount(count);
    h2hTable->setColumnCount(count);
    QStringList names;
    names.reserve(count);
    for (const Standing& s : standings) names << s.name;
    h2hTable->setHorizontalHeaderLabels(names);
    h2hTable->setVerticalHeaderLabels(names);
    h2hTable->verticalHeader()->setVisible(true);
    h2hTable->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    h2hTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    h2hTable->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    h2hTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    h2hTable->setSelectionMode(QAbstractItemView::NoSelection);
    h2hTable->setAlternatingRowColors(true);

    const QVector<HeadToHead> pairs = runner_->headToHead();
    auto findPair = [&pairs](const QString& a, const QString& b) -> const HeadToHead* {
        for (const HeadToHead& h : pairs) {
            if ((h.aId == a && h.bId == b) || (h.aId == b && h.bId == a)) return &h;
        }
        return nullptr;
    };

    for (int row = 0; row < count; ++row) {
        for (int col = 0; col < count; ++col) {
            if (row == col) {
                auto* item = centeredItem(QStringLiteral("—"));
                item->setBackground(QColor(120, 120, 120, 45));
                h2hTable->setItem(row, col, item);
                continue;
            }
            const HeadToHead* pair = findPair(standings[row].engineId, standings[col].engineId);
            if (!pair || pair->games == 0) {
                h2hTable->setItem(row, col, centeredItem(QStringLiteral("—")));
                continue;
            }

            int wins = 0, draws = 0, losses = 0;
            if (pair->aId == standings[row].engineId) {
                wins = pair->aWins; draws = pair->draws; losses = pair->bWins;
            } else {
                wins = pair->bWins; draws = pair->draws; losses = pair->aWins;
            }
            const int games = wins + draws + losses;
            const double score = games ? (wins + draws * 0.5) / games : 0.0;
            auto* item = centeredItem(QString("%1/%2").arg(score, 0, 'f', 1).arg(games));
            item->setToolTip(tr("%1 vs %2\nScore: %3/%4 (%5%)\n+%6 =%7 −%8\nLOS: %9%")
                                 .arg(standings[row].name, standings[col].name)
                                 .arg(score, 0, 'f', 1)
                                 .arg(games)
                                 .arg(score * 100.0, 0, 'f', 1)
                                 .arg(wins)
                                 .arg(draws)
                                 .arg(losses)
                                 .arg(pair->los() * 100.0, 0, 'f', 1));
            if (score > 0.5) item->setBackground(QColor(64, 145, 88, 80));
            else if (score < 0.5) item->setBackground(QColor(170, 75, 75, 80));
            else item->setBackground(QColor(120, 120, 120, 45));
            h2hTable->setItem(row, col, item);
        }
    }
    tableTab(tabs, tr("Head-to-head"),
             tr("Rows score against columns (score/games). Hover a cell for wins, draws, "
                "losses and the likelihood of superiority."),
             h2hTable);

    // ---------------------------------------------------------- openings tab
    auto* openingsTable = new QTableWidget(tabs);
    openingsTable->setColumnCount(6);
    openingsTable->setHorizontalHeaderLabels({tr("Opening"), tr("Games"), tr("White"),
                                              tr("Draws"), tr("Black"), tr("White score")});
    setupTable(openingsTable);
    openingsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    const QVector<OpeningStat> openings = runner_->openingStats();
    openingsTable->setRowCount(openings.size());
    for (int i = 0; i < openings.size(); ++i) {
        const OpeningStat& s = openings[i];
        auto* name = new QTableWidgetItem(s.name);
        name->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        openingsTable->setItem(i, 0, name);
        openingsTable->setItem(i, 1, centeredItem(QString::number(s.games)));
        openingsTable->setItem(i, 2, centeredItem(QString::number(s.whiteWins)));
        openingsTable->setItem(i, 3, centeredItem(QString::number(s.draws)));
        openingsTable->setItem(i, 4, centeredItem(QString::number(s.blackWins)));
        openingsTable->setItem(i, 5, centeredItem(QString::number(s.whiteScore() * 100.0, 'f', 1) + "%"));
    }
    tableTab(tabs, tr("Openings"),
             tr("Openings are recognised from the built-in ECO table during the first 24 plies. "
                "White score counts a draw as 50%."),
             openingsTable);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    root->addWidget(buttons);
}

} // namespace arena

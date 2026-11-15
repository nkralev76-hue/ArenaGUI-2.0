// Opening book built from the user's own PGN games (repertoire trainer).
#pragma once

#include "../core/chess.h"

#include <QString>

#include <random>
#include <string>
#include <vector>

namespace arena {

struct PgnGameInfo {
    QString white;
    QString black;
    QString result;
    QString date;
    QString event;
    QString round;
    QString fullText; // raw game text including tags
};

class PgnBook {
public:
    // Reads every game of the file and keeps the moves of the first maxPlies plies.
    bool loadFile(const QString& path, int maxPlies = bookPlies, QString* error = nullptr);
    void clear();

    bool isEmpty() const { return entries_.empty(); }
    int gameCount() const { return games_; }
    int entryCount() const { return int(entries_.size()); }
    const QString& fileName() const { return path_; }
    int loadedMaxPlies() const { return maxPlies_; }

    // Weighted random book move for this position; null when the position is unknown.
    Move probe(const Position& pos, std::mt19937& rng) const;

    // List all games in a PGN file (for database browsing)
    static bool listGames(const QString& path, std::vector<PgnGameInfo>& out, QString* error = nullptr);

    static constexpr int bookPlies = 36;

private:
    struct Entry { uint64_t hash; Move move; int count; };
    std::vector<Entry> entries_; // sorted by hash, then move
    QString path_;
    int games_ = 0;
    int maxPlies_ = bookPlies;

    void addGame(const std::string& pgn, int maxPlies);
};
} // namespace arena

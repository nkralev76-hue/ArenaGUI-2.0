#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace arena {

struct PolyglotMove {
    int from = 0;
    int to = 0;
    int promotion = 0; // 0 none, 2=knight,3=bishop,4=rook,5=queen (Polyglot style)
    uint16_t weight = 0;
    uint32_t learn = 0;
    std::string toUci() const;
};

class PolyglotBook {
public:
    PolyglotBook();
    ~PolyglotBook();

    bool loadFile(const std::string& path, std::string* error = nullptr);
    void clear();
    bool isLoaded() const { return !entries_.empty(); }
    size_t entryCount() const { return entries_.size(); }
    std::string filePath() const { return filePath_; }

    std::vector<PolyglotMove> findMovesForFen(const std::string& fen) const;
    std::optional<PolyglotMove> findBestMoveForFen(const std::string& fen) const;

private:
    struct Entry {
        uint64_t key = 0;
        uint16_t move = 0;
        uint16_t weight = 0;
        uint32_t learn = 0;
    };
    static uint64_t zobristPiece_[12][64];
    static uint64_t zobristCastle_[4];
    static uint64_t zobristEp_[8];
    static uint64_t zobristSide_;
    static bool zobristInit_;
    static void initZobrist();

    uint64_t computeHash(const std::string& fen) const;
    static PolyglotMove unpackMove(uint16_t packed);
    const Entry* findFirstEntry(uint64_t key) const;

    std::vector<Entry> entries_;
    std::string filePath_;
};

} // namespace arena

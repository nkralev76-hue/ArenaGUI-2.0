// ArenaGUI chess core - 0x88 board representation, legal move generation.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <algorithm>

namespace arena {

enum Color : int { WHITE = 0, BLACK = 1, NO_COLOR = 2 };
enum PieceType : int { NO_TYPE = 0, PAWN = 1, KNIGHT = 2, BISHOP = 3, ROOK = 4, QUEEN = 5, KING = 6 };

constexpr int makePiece(int c, int t) { return (c << 3) | t; }
constexpr int typeOf(int p) { return p & 7; }
constexpr int colorOf(int p) { return p >> 3; }

// Square helpers on the 0x88 mailbox.
constexpr bool onBoard(int sq) { return (sq & 0x88) == 0; }
constexpr int rankOf(int sq) { return sq >> 4; }
constexpr int fileOf(int sq) { return sq & 7; }
constexpr int makeSquare(int file, int rank) { return (rank << 4) | file; }
constexpr int flipSquare(int sq) { return sq ^ 0x70; }
inline std::string squareName(int sq) {
    if (!onBoard(sq)) return "--";
    std::string s;
    s += char('a' + fileOf(sq));
    s += char('1' + rankOf(sq));
    return s;
}
inline int parseSquare(const std::string& s) {
    if (s.size() < 2) return -1;
    int f = s[0] - 'a', r = s[1] - '1';
    if (f < 0 || f > 7 || r < 0 || r > 7) return -1;
    return makeSquare(f, r);
}

enum CastlingRights : uint8_t {
    CR_WK = 1, CR_WQ = 2, CR_BK = 4, CR_BQ = 8,
    CR_ALL = 15
};

enum MoveFlag : uint8_t {
    MF_NONE = 0, MF_DOUBLE = 1, MF_CASTLE = 2, MF_CAPTURE = 3,
    MF_EP = 4, MF_PROMO = 5, MF_PROMO_CAPTURE = 6
};

struct Move {
    uint32_t data = 0;
    int16_t order = 0;
    constexpr Move() = default;
    constexpr explicit Move(uint32_t d) : data(d) {}

    static constexpr Move make(int from, int to, int promo = 0, MoveFlag f = MF_NONE) {
        return Move(uint32_t(from) | (uint32_t(to) << 7) | (uint32_t(promo) << 14) | (uint32_t(f) << 17));
    }
    constexpr int from() const { return int(data & 0x7f); }
    constexpr int to() const { return int((data >> 7) & 0x7f); }
    constexpr int promo() const { return int((data >> 14) & 7); }
    constexpr MoveFlag flags() const { return MoveFlag((data >> 17) & 7); }
    constexpr bool isNull() const { return data == 0; }
    constexpr bool isCapture() const { return flags() >= MF_CAPTURE; }
    constexpr bool isCastle() const { return flags() == MF_CASTLE; }
    constexpr bool isPromo() const { return flags() >= MF_PROMO; }
    constexpr bool operator==(const Move& o) const { return data == o.data; }
    constexpr bool operator!=(const Move& o) const { return data != o.data; }
    std::string uci() const {
        std::string s = squareName(from()) + squareName(to());
        if (isPromo()) s += "  nbrq"[promo()];
        return s;
    }
};

using MoveList = std::vector<Move>;

// Zobrist keys.
namespace zob {
extern uint64_t pieces[2][8][128];
extern uint64_t castling[16];
extern uint64_t epFile[8];
extern uint64_t side;
void init();
}

constexpr int MAX_PLY = 128;
constexpr int START_FEN_INDEX = 0;

struct UndoInfo {
    int8_t captured;
    uint8_t castling;
    int8_t ep;
    int halfmove;
    uint64_t hash;
};

class Position {
public:
    alignas(64) int8_t board[128];
    int8_t stm = WHITE;
    uint8_t castling = 0;
    int8_t ep = -1;
    int halfmove = 0;
    int fullmove = 1;
    int8_t kingSq[2] = {-1, -1};
    uint64_t hash = 0;
    std::vector<uint64_t> history;   // hashes of earlier positions (for repetition)
    std::vector<UndoInfo> undo;

    // Chess960: rook starting squares for each castling right [color][side],
    // side 0 = queenside (CR_*Q), side 1 = kingside (CR_*K). -1 if not available.
    bool chess960 = false;
    int8_t castleRook[2][2] = {{-1, -1}, {-1, -1}};

    Position() { clear(); }
    void clear();
    void setStartPos();
    void setChess960StartPos(int index);
    bool setFen(const std::string& fen);
    // UCI string for a move; in Chess960 castling is encoded as king-captures-rook.
    std::string uciMove(Move m) const;
    std::string fen() const;

    bool isChess960() const { return chess960; }
    void setChess960(bool v) { chess960 = v; }

    int pieceAt(int sq) const { return board[sq]; }
    int king(int c) const { return kingSq[c]; }

    bool attacked(int sq, int by) const;
    bool inCheck() const { return attacked(kingSq[stm], stm ^ 1); }

    void genMoves(MoveList& out) const;
    void genCaptures(MoveList& out) const;
    void genQuiet(MoveList& out) const;
    bool isLegal(Move m) const;
    bool anyLegalMove() const;

    void makeMove(Move m);
    void unmakeMove(Move m);
    void makeNull();
    void unmakeNull();

    bool isRepetition(int count = 2) const;
    bool isInsufficientMaterial() const;
    bool isDraw() const;
    int countLegalMoves();

    uint64_t computeHash() const;
    std::string toSan(Move m) const;
    Move parseSan(const std::string& san) const;
    Move parseUci(const std::string& uci) const;
    // Maps a move to the exact generated move in this position. Unlike a plain
    // from/to comparison this keeps the castling flag, which is essential in
    // Chess960 positions where a king step and castling can share from/to.
    Move resolveMove(Move m) const;
    std::string toAscii() const;

private:
    void regenKings();
    void addPiece(int sq, int piece) { board[sq] = int8_t(piece); hash ^= zob::pieces[colorOf(piece)][typeOf(piece)][sq]; }
    void removePiece(int sq) { int p = board[sq]; hash ^= zob::pieces[colorOf(p)][typeOf(p)][sq]; board[sq] = 0; }
    void movePiece(int from, int to) { int p = board[from]; hash ^= zob::pieces[colorOf(p)][typeOf(p)][from] ^ zob::pieces[colorOf(p)][typeOf(p)][to]; board[to] = board[from]; board[from] = 0; }
    void pushUndo(int8_t captured);
    void popUndo();
    void updateCastleHash(uint8_t before);
};

inline bool sameMove(Move a, Move b) { return a.data == b.data; }

// ---- Static attack tables ----
struct Tables {
    int knightOffs[8];
    int kingOffs[8];
    Tables() {
        const int k[8] = {33, 31, 18, 14, -33, -31, -18, -14};
        std::copy(k, k + 8, knightOffs);
        const int g[8] = {1, -1, 16, -16, 15, 17, -15, -17};
        std::copy(g, g + 8, kingOffs);
    }
};
extern const Tables tbl;

constexpr int MAX_MOVES = 256;

} // namespace arena

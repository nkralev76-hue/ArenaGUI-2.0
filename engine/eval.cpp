#include "eval.h"

#include <algorithm>
#include <cstdlib>

namespace arena {
namespace eval {

namespace {

const int MaterialMG[7] = {0, 82, 337, 365, 477, 1025, 0};
const int MaterialEG[7] = {0, 94, 281, 297, 512, 936, 0};

// Tables are written from rank 8 to rank 1.
const int PawnMG[64] = {
     0,   0,   0,   0,   0,   0,   0,   0,
    98, 134,  61,  95,  68, 126,  34, -11,
    -6,   7,  26,  31,  65,  56,  25, -20,
   -14,  13,   6,  21,  23,  12,  17, -23,
   -27,  -2,  -5,  12,  17,   6,  10, -25,
   -26,  -4,  -4, -10,   3,   3,  33, -12,
   -35,  -1, -20, -23, -15,  24,  38, -22,
     0,   0,   0,   0,   0,   0,   0,   0};
const int PawnEG[64] = {
     0,   0,   0,   0,   0,   0,   0,   0,
   178, 173, 158, 134, 147, 132, 165, 187,
    94, 100,  85,  67,  56,  53,  82,  84,
    32,  24,  13,   5,  -2,   4,  17,  17,
    13,   9,  -3,  -7,  -7,  -8,   3,  -1,
     4,   7,  -6,   1,   0,  -5,  -1,  -8,
    13,   8,   8,  10,  13,   0,   2,  -7,
     0,   0,   0,   0,   0,   0,   0,   0};
const int KnightMG[64] = {
  -167, -89, -34, -49,  61, -97, -15, -107,
   -73, -41,  72,  36,  23,  62,   7,  -17,
   -47,  60,  37,  65,  84, 129,  73,   44,
    -9,  17,  19,  53,  37,  69,  18,   22,
   -13,   4,  16,  13,  28,  19,  21,   -8,
   -23,  -9,  12,  10,  19,  17,  25,  -16,
   -29, -53, -12,  -3,  -1,  18, -14,  -19,
  -105, -21, -58, -33, -17, -28, -19,  -23};
const int KnightEG[64] = {
   -58, -38, -13, -28, -31, -27, -63, -99,
   -25,  -8, -25,  -2,  -9, -25, -24, -52,
   -24, -20,  10,   9,  -1,  -9, -19, -41,
   -17,   3,  22,  22,  22,  11,   8, -18,
   -18,  -6,  16,  25,  16,  17,   4, -18,
   -23,  -3,  -1,  15,  10,  -3, -20, -22,
   -42, -20, -10,  -5,  -2, -20, -23, -44,
   -29, -51, -23, -15, -22, -18, -50, -64};
const int BishopMG[64] = {
   -29,   4, -82, -37, -25, -42,   7,  -8,
   -26,  16, -18, -13,  30,  59,  18, -47,
   -16,  37,  43,  40,  35,  50,  37,  -2,
    -4,   5,  19,  50,  37,  37,   7,  -2,
    -6,  13,  13,  26,  34,  12,  10,   4,
     0,  15,  15,  15,  14,  27,  18,  10,
     4,  15,  16,   0,   7,  21,  33,   1,
   -33,  -3, -14, -21, -13, -12, -39, -21};
const int BishopEG[64] = {
   -14, -21, -11,  -8,  -7,  -9, -17, -24,
    -8,  -4,   7,  21,  16,   9,  -6, -14,
     2,  10,   9,  15,  15,  15,  10,   3,
    -3,   9,  15,  20,  20,  18,  12,   4,
    -6,   3,  13,  19,  19,  13,   5,  -4,
    -9,   3,  10,  14,  14,  11,   3,  -7,
   -16,  -6,   3,   8,   8,   2,  -6, -15,
   -25, -14, -11,  -7,  -8, -14, -19, -29};
const int RookMG[64] = {
    32,  42,  32,  51,  63,   9,  31,  43,
    27,  32,  58,  62,  80,  67,  26,  44,
    -5,  19,  26,  36,  17,  45,  61,  16,
   -24, -11,   7,  26,  24,  35,  -8, -20,
   -36, -26, -12,  -1,   9,  -7,   6, -23,
   -45, -25, -16, -17,   3,   0,  -5, -33,
   -44, -16, -20,  -9,  -1,  11,  -6, -36,
   -19, -13,   1,  17,  16,   7, -37, -26};
const int RookEG[64] = {
    13,  10,  18,  15,  12,  12,   8,   5,
    11,  13,  13,  11,  -3,   3,   8,   3,
     7,   7,   7,   5,   4,  -3,  -5,  -3,
     4,   3,  13,   1,   2,   1,  -1,   2,
     3,   5,   8,   4,  -5,  -6,  -8, -11,
    -4,   0,  -5,  -1,  -7, -12,  -8, -16,
    -6,  -6,   0,   2,  -9,  -9, -11,  -3,
    -9,   2,   3,  -1,  -5, -13,   4, -20};
const int QueenMG[64] = {
   -28,   0,  29,  12,  59,  44,  43,  45,
   -24, -39,  -5,   1, -16,  57,  28,  54,
   -13, -17,   7,   8,  29,  56,  47,  57,
   -27, -27, -16, -16,  -1,  17,  -2,   1,
    -9, -26,  -9, -10,  -2,  -4,   3,  -3,
   -14,   2, -11,  -2,  -5,   2,  14,   5,
   -35,  -8,  11,   2,   8,  15,  -3,   1,
    -1, -18,  -9,  10, -15, -25, -31, -50};
const int QueenEG[64] = {
    -9,  22,  22,  27,  27,  19,  10,  20,
   -17,  20,  32,  41,  58,  25,  30,   0,
   -20,   6,   9,  49,  47,  35,  19,   9,
     3,  22,  24,  45,  57,  40,  57,  36,
   -18,  28,  19,  47,  31,  34,  39,  23,
   -16, -27,  15,   6,   9,  17,  10,   5,
   -22, -23, -30, -16, -16, -23, -36, -32,
   -33, -28, -22, -43,  -5, -32, -20, -41};
const int KingMG[64] = {
   -65,  23,  16, -15, -56, -34,   2,  13,
    29,  -1, -20,  -7,  -8,  -4, -38, -29,
    -9,  24,   2, -16, -20,   6,  22, -22,
   -17, -20, -12, -27, -30, -25, -14, -36,
   -49,  -1, -27, -39, -46, -44, -33, -51,
   -14, -14, -22, -46, -44, -30, -15, -27,
     1,   7,  -8, -64, -43, -16,   9,   8,
   -15,  36,  12, -54,   8, -28,  24,  14};
const int KingEG[64] = {
   -74, -35, -18, -18, -11,  15,   4, -17,
   -12,  17,  14,  17,  17,  38,  23,  11,
    10,  17,  23,  15,  20,  45,  44,  13,
    -8,  22,  24,  27,  26,  33,  26,   3,
   -18,  -4,  21,  24,  27,  23,   9, -11,
   -19,  -3,  11,  21,  23,  16,   7,  -9,
   -27, -11,   4,  13,  14,   4,  -5, -17,
   -53, -34, -21, -11, -28, -14, -24, -43};

// Mobility bonuses per piece and phase (peak values).
const int MobilityMG[7] = {0, 0, 4, 4, 3, 1, 0};
const int MobilityEG[7] = {0, 0, 3, 4, 4, 2, 0};

const int PassedMG[8] = {0, 6, 10, 18, 32, 58, 95, 0};
const int PassedEG[8] = {0, 10, 16, 28, 48, 82, 125, 0};

const int BishopPairMG = 28;
const int BishopPairEG = 48;
const int RookOpenMG = 24;
const int RookSemiMG = 11;
const int ShieldMG[4] = {0, 880, 1170, 1450}; // not used directly

struct Tables {
    int mg[2][8][128]{};
    int eg[2][8][128]{};
};

Tables T;

int idx(int sq) { return (7 - rankOf(sq)) * 8 + fileOf(sq); }

void fill(const int* table, int type) {
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        T.mg[WHITE][type][sq] = table[idx(sq)];
        T.eg[WHITE][type][sq] = table[idx(sq)];
        T.mg[BLACK][type][sq] = table[idx(flipSquare(sq))];
        T.eg[BLACK][type][sq] = table[idx(flipSquare(sq))];
    }
}

} // namespace

void init() {
    fill(PawnMG, PAWN); fill(PawnEG, PAWN);
    // store mg/eg separately
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        T.mg[WHITE][PAWN][sq] = PawnMG[idx(sq)];
        T.eg[WHITE][PAWN][sq] = PawnEG[idx(sq)];
        T.mg[BLACK][PAWN][sq] = PawnMG[idx(flipSquare(sq))];
        T.eg[BLACK][PAWN][sq] = PawnEG[idx(flipSquare(sq))];
        T.mg[WHITE][KNIGHT][sq] = KnightMG[idx(sq)];
        T.eg[WHITE][KNIGHT][sq] = KnightEG[idx(sq)];
        T.mg[BLACK][KNIGHT][sq] = KnightMG[idx(flipSquare(sq))];
        T.eg[BLACK][KNIGHT][sq] = KnightEG[idx(flipSquare(sq))];
        T.mg[WHITE][BISHOP][sq] = BishopMG[idx(sq)];
        T.eg[WHITE][BISHOP][sq] = BishopEG[idx(sq)];
        T.mg[BLACK][BISHOP][sq] = BishopMG[idx(flipSquare(sq))];
        T.eg[BLACK][BISHOP][sq] = BishopEG[idx(flipSquare(sq))];
        T.mg[WHITE][ROOK][sq] = RookMG[idx(sq)];
        T.eg[WHITE][ROOK][sq] = RookEG[idx(sq)];
        T.mg[BLACK][ROOK][sq] = RookMG[idx(flipSquare(sq))];
        T.eg[BLACK][ROOK][sq] = RookEG[idx(flipSquare(sq))];
        T.mg[WHITE][QUEEN][sq] = QueenMG[idx(sq)];
        T.eg[WHITE][QUEEN][sq] = QueenEG[idx(sq)];
        T.mg[BLACK][QUEEN][sq] = QueenMG[idx(flipSquare(sq))];
        T.eg[BLACK][QUEEN][sq] = QueenEG[idx(flipSquare(sq))];
        T.mg[WHITE][KING][sq] = KingMG[idx(sq)];
        T.eg[WHITE][KING][sq] = KingEG[idx(sq)];
        T.mg[BLACK][KING][sq] = KingMG[idx(flipSquare(sq))];
        T.eg[BLACK][KING][sq] = KingEG[idx(flipSquare(sq))];
    }
}

namespace {

int mobilityArea(const Position& pos, int color) {
    // Rough mobility: count legal-ish destinations of each piece.
    int score = 0;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = pos.board[sq];
        if (!p || colorOf(p) != color) continue;
        const int t = typeOf(p);
        if (t == PAWN || t == KING) continue;
        static const int diag[4] = {15, 17, -15, -17};
        static const int orth[4] = {1, -1, 16, -16};
        int count = 0;
        if (t != ROOK) {
            for (int d : diag) {
                for (int to = sq + d; onBoard(to); to += d) {
                    int q = pos.board[to];
                    if (!q) { ++count; continue; }
                    if (colorOf(q) != color) { ++count; }
                    break;
                }
            }
        }
        if (t != BISHOP) {
            for (int d : orth) {
                for (int to = sq + d; onBoard(to); to += d) {
                    int q = pos.board[to];
                    if (!q) { ++count; continue; }
                    if (colorOf(q) != color) { ++count; }
                    break;
                }
            }
        }
        if (t == KNIGHT) {
            for (int d : tbl.knightOffs) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                if (!pos.board[to] || colorOf(pos.board[to]) != color) ++count;
            }
        }
        score += MobilityMG[t] * count;
    }
    return score;
}

} // namespace

int evaluate(const Position& pos) {
    int mg = 0, eg = 0, phase = 0;
    int bishops[2] = {0, 0};
    int pawnFiles[2][8] = {{0}};

    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        const int p = pos.board[sq];
        if (!p) continue;
        const int c = colorOf(p);
        const int t = typeOf(p);
        const int sign = c == WHITE ? 1 : -1;
        phase += (t == KNIGHT || t == BISHOP) ? 1 : (t == ROOK ? 2 : (t == QUEEN ? 4 : 0));
        mg += sign * (MaterialMG[t] + T.mg[c][t][sq]);
        eg += sign * (MaterialEG[t] + T.eg[c][t][sq]);
        if (t == BISHOP) ++bishops[c];
        if (t == PAWN) ++pawnFiles[c][fileOf(sq)];
    }
    phase = std::min(phase, 24);

    int mgPos = 0, egPos = 0;

    // Bishop pair
    if (bishops[WHITE] >= 2) { mgPos += BishopPairMG; egPos += BishopPairEG; }
    if (bishops[BLACK] >= 2) { mgPos -= BishopPairMG; egPos -= BishopPairEG; }

    // Mobility
    mgPos += mobilityArea(pos, WHITE) / 4;
    mgPos -= mobilityArea(pos, BLACK) / 4;
    egPos += mobilityArea(pos, WHITE) / 3;
    egPos -= mobilityArea(pos, BLACK) / 3;

    // Pawn structure and passed pawns
    for (int f = 0; f < 8; ++f) {
        for (int c = 0; c < 2; ++c) {
            const int n = pawnFiles[c][f];
            if (!n) continue;
            const int sign = c == WHITE ? 1 : -1;
            if (n > 1) { mgPos -= sign * 12 * (n - 1); egPos -= sign * 20 * (n - 1); }
            const bool left = f > 0 && pawnFiles[c][f - 1];
            const bool right = f < 7 && pawnFiles[c][f + 1];
            if (!left && !right) { mgPos -= sign * 16; egPos -= sign * 14; }
        }
    }

    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        const int p = pos.board[sq];
        if (typeOf(p) != PAWN) continue;
        const int c = colorOf(p);
        const int f = fileOf(sq), r = rankOf(sq);
        bool passed = true;
        for (int df = -1; df <= 1 && passed; ++df) {
            const int nf = f + df;
            if (nf < 0 || nf > 7) continue;
            for (int nr = r + 1; nr <= 7 && passed; ++nr) {
                if (c == WHITE) { if (pos.board[makeSquare(nf, nr)] == makePiece(BLACK, PAWN)) passed = false; }
                else if (pos.board[makeSquare(nf, nr)] == makePiece(WHITE, PAWN)) passed = false;
            }
        }
        if (!passed) continue;
        const int rel = c == WHITE ? r : 7 - r;
        const int own = c == WHITE ? pawnFiles[WHITE][f] : pawnFiles[BLACK][f];
        const int sign = c == WHITE ? 1 : -1;
        mgPos += sign * PassedMG[rel] / std::max(1, own);
        egPos += sign * PassedEG[rel] / std::max(1, own);
    }

    // Rooks on open files
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        const int p = pos.board[sq];
        if (typeOf(p) != ROOK) continue;
        const int c = colorOf(p);
        const int f = fileOf(sq);
        const int sign = c == WHITE ? 1 : -1;
        if (!pawnFiles[c][f] && !pawnFiles[c ^ 1][f]) mgPos += sign * RookOpenMG;
        else if (!pawnFiles[c][f]) mgPos += sign * RookSemiMG;
    }

    // King shelter (midgame only)
    for (int c = 0; c < 2; ++c) {
        const int ksq = pos.king(c);
        if (ksq < 0) continue;
        const int sign = c == WHITE ? 1 : -1;
        const int r = rankOf(ksq) + (c == WHITE ? 1 : -1);
        int shield = 0;
        for (int df = -1; df <= 1; ++df) {
            const int nf = fileOf(ksq) + df;
            if (nf < 0 || nf > 7 || r < 0 || r > 7) continue;
            const int q = pos.board[makeSquare(nf, r)];
            if (q == makePiece(c, PAWN)) shield += 12;
            else if (!q) shield -= 8;
        }
        mgPos += sign * shield;
    }

    int score = (mg * phase + eg * (24 - phase)) / 24 + mgPos * phase / 24 + egPos * (24 - phase) / 24;
    score += 10; // tempo for white-ish scaling; applied for side below
    return pos.stm == WHITE ? score : -score;
}

} // namespace eval
} // namespace arena

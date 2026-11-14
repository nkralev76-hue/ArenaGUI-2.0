#include "chess.h"

#include <cctype>
#include <sstream>
#include <random>

namespace arena {

const Tables tbl;

namespace zob {
uint64_t pieces[2][8][128];
uint64_t castling[16];
uint64_t epFile[8];
uint64_t side;

static uint64_t splitmix(uint64_t& x) {
    uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void init() {
    uint64_t seed = 0x1234567890ABCDEFULL;
    for (int c = 0; c < 2; ++c)
        for (int t = 0; t < 8; ++t)
            for (int s = 0; s < 128; ++s) pieces[c][t][s] = splitmix(seed);
    for (int i = 0; i < 16; ++i) castling[i] = splitmix(seed);
    for (int i = 0; i < 8; ++i) epFile[i] = splitmix(seed);
    side = splitmix(seed);
}
} // namespace zob

void Position::clear() {
    std::memset(board, 0, sizeof(board));
    stm = WHITE;
    castling = 0;
    ep = -1;
    halfmove = 0;
    fullmove = 1;
    kingSq[0] = kingSq[1] = -1;
    hash = 0;
    history.clear();
    undo.clear();
}

void Position::setStartPos() {
    setFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

bool Position::setFen(const std::string& fen) {
    clear();
    std::istringstream ss(fen);
    std::string boardPart, sidePart, castlePart, epPart;
    int half = 0, full = 1;
    if (!(ss >> boardPart)) return false;
    ss >> sidePart;
    ss >> castlePart;
    ss >> epPart;
    if (!(ss >> half)) half = 0;
    if (!(ss >> full)) full = 1;

    int r = 7, f = 0;
    for (char ch : boardPart) {
        if (ch == '/') { --r; f = 0; continue; }
        if (std::isdigit(static_cast<unsigned char>(ch))) { f += ch - '0'; continue; }
        if (r < 0 || f > 7) return false;
        int color = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
        int type = NO_TYPE;
        switch (std::tolower(static_cast<unsigned char>(ch))) {
        case 'p': type = PAWN; break;
        case 'n': type = KNIGHT; break;
        case 'b': type = BISHOP; break;
        case 'r': type = ROOK; break;
        case 'q': type = QUEEN; break;
        case 'k': type = KING; break;
        default: return false;
        }
        int sq = makeSquare(f, r);
        addPiece(sq, makePiece(color, type));
        if (type == KING) kingSq[color] = int8_t(sq);
        ++f;
    }
    if (kingSq[WHITE] < 0 || kingSq[BLACK] < 0) return false;

    stm = (!sidePart.empty() && sidePart[0] == 'b') ? BLACK : WHITE;
    if (stm == BLACK) hash ^= zob::side;

    for (char ch : castlePart) {
        switch (ch) {
        case 'K': castling |= CR_WK; break;
        case 'Q': castling |= CR_WQ; break;
        case 'k': castling |= CR_BK; break;
        case 'q': castling |= CR_BQ; break;
        default: break;
        }
    }
    hash ^= zob::castling[castling];

    if (epPart.size() >= 2 && epPart[0] != '-') {
        int epsq = parseSquare(epPart);
        if (epsq < 0) return false;
        ep = int8_t(epsq);
        hash ^= zob::epFile[fileOf(ep)];
    }
    halfmove = std::max(0, half);
    fullmove = std::max(1, full);
    return true;
}

std::string Position::fen() const {
    std::string out;
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            int p = board[makeSquare(f, r)];
            if (!p) { ++empty; continue; }
            if (empty) { out += char('0' + empty); empty = 0; }
            char ch = '?';
            switch (typeOf(p)) {
            case PAWN: ch = 'p'; break;
            case KNIGHT: ch = 'n'; break;
            case BISHOP: ch = 'b'; break;
            case ROOK: ch = 'r'; break;
            case QUEEN: ch = 'q'; break;
            case KING: ch = 'k'; break;
            default: break;
            }
            if (colorOf(p) == WHITE) ch = char(std::toupper(ch));
            out += ch;
        }
        if (empty) out += char('0' + empty);
        if (r) out += '/';
    }
    out += ' ';
    out += (stm == WHITE ? 'w' : 'b');
    out += ' ';
    if (castling) {
        if (castling & CR_WK) out += 'K';
        if (castling & CR_WQ) out += 'Q';
        if (castling & CR_BK) out += 'k';
        if (castling & CR_BQ) out += 'q';
    } else out += '-';
    out += ' ';
    out += ep >= 0 ? squareName(ep) : "-";
    out += ' ' + std::to_string(halfmove) + ' ' + std::to_string(fullmove);
    return out;
}

std::string Position::toAscii() const {
    std::string out;
    static const char* letters = ".PNBRQKpnbrqk";
    for (int r = 7; r >= 0; --r) {
        out += std::to_string(r + 1) + " ";
        for (int f = 0; f < 8; ++f) {
            int p = board[makeSquare(f, r)];
            out += letters[p];
            out += ' ';
        }
        out += '\n';
    }
    out += "  a b c d e f g h\n";
    return out;
}

void Position::regenKings() {
    kingSq[0] = kingSq[1] = -1;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        if (typeOf(p) == KING) kingSq[colorOf(p)] = int8_t(sq);
    }
}

bool Position::attacked(int sq, int by) const {
    // Pawns
    if (by == WHITE) {
        int s = sq - 17;
        if (onBoard(s) && board[s] == makePiece(WHITE, PAWN)) return true;
        s = sq - 15;
        if (onBoard(s) && board[s] == makePiece(WHITE, PAWN)) return true;
    } else {
        int s = sq + 17;
        if (onBoard(s) && board[s] == makePiece(BLACK, PAWN)) return true;
        s = sq + 15;
        if (onBoard(s) && board[s] == makePiece(BLACK, PAWN)) return true;
    }
    // Knights
    for (int d : tbl.knightOffs) {
        int s = sq + d;
        if (onBoard(s) && board[s] == makePiece(by, KNIGHT)) return true;
    }
    // King
    for (int d : tbl.kingOffs) {
        int s = sq + d;
        if (onBoard(s) && board[s] == makePiece(by, KING)) return true;
    }
    // Bishops / queens
    static const int diag[4] = {15, 17, -15, -17};
    for (int d : diag) {
        for (int s = sq + d; onBoard(s); s += d) {
            int p = board[s];
            if (!p) continue;
            if (colorOf(p) == by && (typeOf(p) == BISHOP || typeOf(p) == QUEEN)) return true;
            break;
        }
    }
    // Rooks / queens
    static const int orth[4] = {1, -1, 16, -16};
    for (int d : orth) {
        for (int s = sq + d; onBoard(s); s += d) {
            int p = board[s];
            if (!p) continue;
            if (colorOf(p) == by && (typeOf(p) == ROOK || typeOf(p) == QUEEN)) return true;
            break;
        }
    }
    return false;
}

void Position::genMoves(MoveList& out) const {
    const int us = stm;
    const int them = us ^ 1;
    const int up = us == WHITE ? 16 : -16;
    const int startRank = us == WHITE ? 1 : 6;
    const int promoRank = us == WHITE ? 6 : 1;

    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        if (!p || colorOf(p) != us) continue;
        switch (typeOf(p)) {
        case PAWN: {
            int one = sq + up;
            if (onBoard(one) && !board[one]) {
                if (rankOf(sq) == promoRank) {
                    for (int pr = KNIGHT; pr <= QUEEN; ++pr) out.push_back(Move::make(sq, one, pr, MF_PROMO));
                } else {
                    out.push_back(Move::make(sq, one));
                    int two = sq + 2 * up;
                    if (rankOf(sq) == startRank && !board[two]) out.push_back(Move::make(sq, two, 0, MF_DOUBLE));
                }
            }
            for (int d : {up - 1, up + 1}) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                int target = board[to];
                if (target && colorOf(target) == them) {
                    if (rankOf(sq) == promoRank) {
                        for (int pr = KNIGHT; pr <= QUEEN; ++pr) out.push_back(Move::make(sq, to, pr, MF_PROMO_CAPTURE));
                    } else out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
                } else if (to == ep && !target) {
                    out.push_back(Move::make(sq, to, 0, MF_EP));
                }
            }
            break;
        }
        case KNIGHT: {
            for (int d : tbl.knightOffs) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                int target = board[to];
                if (!target) out.push_back(Move::make(sq, to));
                else if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
            }
            break;
        }
        case BISHOP:
        case ROOK:
        case QUEEN: {
            static const int diag[4] = {15, 17, -15, -17};
            static const int orth[4] = {1, -1, 16, -16};
            int t = typeOf(p);
            for (int i = 0; i < (t == BISHOP ? 4 : 4); ++i) {
                if (t != ROOK) {
                    for (int to = sq + diag[i]; onBoard(to); to += diag[i]) {
                        int target = board[to];
                        if (!target) { out.push_back(Move::make(sq, to)); continue; }
                        if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
                        break;
                    }
                }
                if (t != BISHOP) {
                    for (int to = sq + orth[i]; onBoard(to); to += orth[i]) {
                        int target = board[to];
                        if (!target) { out.push_back(Move::make(sq, to)); continue; }
                        if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
                        break;
                    }
                }
            }
            break;
        }
        case KING: {
            for (int d : tbl.kingOffs) {
                int to = sq + d;
                if (!onBoard(to)) continue;
                int target = board[to];
                if (!target) out.push_back(Move::make(sq, to));
                else if (colorOf(target) == them) out.push_back(Move::make(sq, to, 0, MF_CAPTURE));
            }
            if (us == WHITE && sq == makeSquare(4, 0)) {
                if ((castling & CR_WK) && !board[makeSquare(5, 0)] && !board[makeSquare(6, 0)] &&
                    !attacked(makeSquare(4, 0), them) && !attacked(makeSquare(5, 0), them) && !attacked(makeSquare(6, 0), them))
                    out.push_back(Move::make(makeSquare(4, 0), makeSquare(6, 0), 0, MF_CASTLE));
                if ((castling & CR_WQ) && !board[makeSquare(3, 0)] && !board[makeSquare(2, 0)] && !board[makeSquare(1, 0)] &&
                    !attacked(makeSquare(4, 0), them) && !attacked(makeSquare(3, 0), them) && !attacked(makeSquare(2, 0), them))
                    out.push_back(Move::make(makeSquare(4, 0), makeSquare(2, 0), 0, MF_CASTLE));
            } else if (us == BLACK && sq == makeSquare(4, 7)) {
                if ((castling & CR_BK) && !board[makeSquare(5, 7)] && !board[makeSquare(6, 7)] &&
                    !attacked(makeSquare(4, 7), them) && !attacked(makeSquare(5, 7), them) && !attacked(makeSquare(6, 7), them))
                    out.push_back(Move::make(makeSquare(4, 7), makeSquare(6, 7), 0, MF_CASTLE));
                if ((castling & CR_BQ) && !board[makeSquare(3, 7)] && !board[makeSquare(2, 7)] && !board[makeSquare(1, 7)] &&
                    !attacked(makeSquare(4, 7), them) && !attacked(makeSquare(3, 7), them) && !attacked(makeSquare(2, 7), them))
                    out.push_back(Move::make(makeSquare(4, 7), makeSquare(2, 7), 0, MF_CASTLE));
            }
            break;
        }
        default: break;
        }
    }
}

void Position::genCaptures(MoveList& out) const {
    MoveList all;
    all.reserve(MAX_MOVES);
    genMoves(all);
    for (Move m : all) {
        if (m.isCapture() || m.isPromo()) out.push_back(m);
    }
}

void Position::genQuiet(MoveList& out) const {
    MoveList all;
    all.reserve(MAX_MOVES);
    genMoves(all);
    for (Move m : all) {
        if (!m.isCapture() && !m.isPromo()) out.push_back(m);
    }
}

void Position::pushUndo(int8_t captured) {
    UndoInfo u;
    u.captured = captured;
    u.castling = castling;
    u.ep = ep;
    u.halfmove = halfmove;
    u.hash = hash;
    undo.push_back(u);
}

void Position::popUndo() {
    const UndoInfo& u = undo.back();
    castling = u.castling;
    ep = u.ep;
    halfmove = u.halfmove;
    hash = u.hash;
    undo.pop_back();
}

void Position::updateCastleHash(uint8_t before) {
    if (before != castling) hash ^= zob::castling[before] ^ zob::castling[castling];
}

void Position::makeMove(Move m) {
    const int from = m.from(), to = m.to();
    const int p = board[from];
    const int us = colorOf(p);
    const int them = us ^ 1;
    const int captured = board[to];

    pushUndo(int8_t(captured));
    history.push_back(hash);

    if (ep >= 0) hash ^= zob::epFile[fileOf(ep)];
    const uint8_t oldCastling = castling;

    if (m.flags() == MF_EP) {
        int capSq = to + (us == WHITE ? -16 : 16);
        removePiece(capSq);
    } else if (captured) {
        hash ^= zob::pieces[colorOf(captured)][typeOf(captured)][to];
        board[to] = 0;
    }

    movePiece(from, to);

    if (m.isPromo()) {
        int promo = m.promo();
        hash ^= zob::pieces[us][PAWN][to];
        board[to] = int8_t(makePiece(us, promo));
        hash ^= zob::pieces[us][promo][to];
    }

    if (m.isCastle()) {
        int rFrom, rTo;
        if (to == makeSquare(6, us == WHITE ? 0 : 7)) { rFrom = makeSquare(7, us == WHITE ? 0 : 7); rTo = makeSquare(5, us == WHITE ? 0 : 7); }
        else { rFrom = makeSquare(0, us == WHITE ? 0 : 7); rTo = makeSquare(3, us == WHITE ? 0 : 7); }
        movePiece(rFrom, rTo);
    }

    if (typeOf(p) == KING) {
        kingSq[us] = int8_t(to);
        castling &= us == WHITE ? uint8_t(~(CR_WK | CR_WQ)) : uint8_t(~(CR_BK | CR_BQ));
    }
    // rook moves / captures on corners
    auto clearOn = [&](int sq, uint8_t mask) {
        if (from == sq || to == sq) castling &= uint8_t(~mask);
    };
    clearOn(makeSquare(0, 0), CR_WQ);
    clearOn(makeSquare(7, 0), CR_WK);
    clearOn(makeSquare(0, 7), CR_BQ);
    clearOn(makeSquare(7, 7), CR_BK);
    updateCastleHash(oldCastling);

    halfmove = (typeOf(p) == PAWN || captured) ? 0 : halfmove + 1;
    ep = -1;
    if (typeOf(p) == PAWN && m.flags() == MF_DOUBLE) {
        int candidate = from + (us == WHITE ? 16 : -16);
        bool capturable = false;
        for (int d : {-17, -15, 17, 15}) {
            int s = candidate + d;
            if (onBoard(s) && board[s] == makePiece(them, PAWN)) { capturable = true; break; }
        }
        if (capturable) { ep = int8_t(candidate); hash ^= zob::epFile[fileOf(ep)]; }
    }
    if (us == BLACK) ++fullmove;
    stm = them;
    hash ^= zob::side;
}

void Position::unmakeMove(Move m) {
    const int from = m.from(), to = m.to();
    stm ^= 1;
    const int us = stm;
    const int them = us ^ 1;
    if (us == BLACK) --fullmove;

    if (typeOf(board[to]) == KING || m.isCastle()) kingSq[us] = int8_t(from);
    if (m.isPromo()) {
        hash ^= zob::pieces[us][m.promo()][to];
        board[to] = int8_t(makePiece(us, PAWN));
        hash ^= zob::pieces[us][PAWN][to];
    }
    movePiece(to, from);

    if (m.isCastle()) {
        int rFrom, rTo;
        if (to == makeSquare(6, us == WHITE ? 0 : 7)) { rFrom = makeSquare(7, us == WHITE ? 0 : 7); rTo = makeSquare(5, us == WHITE ? 0 : 7); }
        else { rFrom = makeSquare(0, us == WHITE ? 0 : 7); rTo = makeSquare(3, us == WHITE ? 0 : 7); }
        movePiece(rTo, rFrom);
    }

    const int8_t captured = undo.back().captured;
    if (m.flags() == MF_EP) {
        int capSq = to + (us == WHITE ? -16 : 16);
        addPiece(capSq, makePiece(them, PAWN));
    } else if (captured) {
        addPiece(to, captured);
    }
    popUndo();
    if (!history.empty()) history.pop_back();
}

void Position::makeNull() {
    pushUndo(0);
    history.push_back(hash);
    if (ep >= 0) hash ^= zob::epFile[fileOf(ep)];
    ep = -1;
    halfmove = 0;
    stm ^= 1;
    hash ^= zob::side;
}

void Position::unmakeNull() {
    stm ^= 1;
    popUndo();
    if (!history.empty()) history.pop_back();
}

bool Position::isLegal(Move m) const {
    Position& self = const_cast<Position&>(*this);
    const int us = stm;
    self.makeMove(m);
    bool ok = !attacked(kingSq[us], us ^ 1);
    self.unmakeMove(m);
    return ok;
}

bool Position::anyLegalMove() const {
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    for (Move m : moves) if (isLegal(m)) return true;
    return false;
}

int Position::countLegalMoves() {
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    int n = 0;
    for (Move m : moves) if (isLegal(m)) ++n;
    return n;
}

bool Position::isRepetition(int count) const {
    int seen = 0;
    const size_t n = history.size();
    for (size_t i = n; i-- > 0;) {
        if (history[i] == hash) {
            ++seen;
            if (seen >= count) return true;
            if (n - i > 100) break;
        }
    }
    return false;
}

bool Position::isInsufficientMaterial() const {
    int knights[2] = {0, 0}, bishops[2] = {0, 0};
    int bishopsLight = 0, bishopsDark = 0;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        switch (typeOf(p)) {
        case PAWN: case ROOK: case QUEEN: return false;
        case KNIGHT: ++knights[colorOf(p)]; break;
        case BISHOP:
            ++bishops[colorOf(p)];
            if ((fileOf(sq) + rankOf(sq)) & 1) ++bishopsLight; else ++bishopsDark;
            break;
        default: break;
        }
    }
    if (knights[0] + knights[1] == 0) {
        if (bishops[0] + bishops[1] == 0) return true;
        if (bishops[0] + bishops[1] == 1) return true;
        if (bishopsLight == 0 || bishopsDark == 0) return true;
    }
    if (bishops[0] + bishops[1] == 0 && knights[0] + knights[1] == 1) return true;
    return false;
}

bool Position::isDraw() const {
    if (halfmove >= 100) return true;
    if (isInsufficientMaterial()) return true;
    if (isRepetition(2)) return true;
    return false;
}

uint64_t Position::computeHash() const {
    uint64_t h = 0;
    for (int sq = 0; sq < 128; ++sq) {
        if (!onBoard(sq)) continue;
        int p = board[sq];
        if (p) h ^= zob::pieces[colorOf(p)][typeOf(p)][sq];
    }
    h ^= zob::castling[castling];
    if (ep >= 0) h ^= zob::epFile[fileOf(ep)];
    if (stm == BLACK) h ^= zob::side;
    return h;
}

std::string Position::toSan(Move m) const {
    if (m.isCastle()) return m.to() > m.from() ? "O-O" : "O-O-O";
    const int p = board[m.from()];
    const int t = typeOf(p);
    std::string san;

    if (t != PAWN) {
        san += " PNBRQK"[t];
        // disambiguation
        MoveList all;
        all.reserve(MAX_MOVES);
        genMoves(all);
        std::vector<Move> sameFile, sameRank, ambiguous;
        for (Move other : all) {
            if (other.from() == m.from() || other.to() != m.to()) continue;
            if (typeOf(board[other.from()]) != t) continue;
            if (!isLegal(other)) continue;
            ambiguous.push_back(other);
            if (fileOf(other.from()) == fileOf(m.from())) sameFile.push_back(other);
            if (rankOf(other.from()) == rankOf(m.from())) sameRank.push_back(other);
        }
        if (!ambiguous.empty()) {
            bool needFile = true, needRank = true;
            if (!sameFile.empty() && !sameRank.empty()) {
                bool fileUnique = true;
                for (Move other : sameFile) if (rankOf(other.from()) != rankOf(m.from())) fileUnique = false;
                if (fileUnique) needRank = false;
                else {
                    bool rankUnique = true;
                    for (Move other : sameRank) if (fileOf(other.from()) != fileOf(m.from())) rankUnique = false;
                    if (rankUnique) needFile = false;
                }
            } else if (!sameFile.empty()) needFile = false;
            else if (!sameRank.empty()) needRank = false;
            else { needFile = false; needRank = false; }
            if (needFile) san += char('a' + fileOf(m.from()));
            if (needRank) san += char('1' + rankOf(m.from()));
        }
    }

    if (m.isCapture()) {
        if (t == PAWN) san += char('a' + fileOf(m.from()));
        san += 'x';
    }
    san += squareName(m.to());
    if (m.isPromo()) { san += '='; san += " PNBRQK"[m.promo()]; }

    // check / mate suffix
    Position copy = *this;
    copy.makeMove(m);
    if (copy.inCheck()) {
        if (!copy.anyLegalMove()) san += '#';
        else san += '+';
    }
    return san;
}

Move Position::parseUci(const std::string& uci) const {
    if (uci.size() < 4) return Move();
    int from = parseSquare(uci.substr(0, 2));
    int to = parseSquare(uci.substr(2, 2));
    if (from < 0 || to < 0) return Move();
    int promo = 0;
    if (uci.size() > 4) {
        switch (std::tolower(static_cast<unsigned char>(uci[4]))) {
        case 'n': promo = KNIGHT; break;
        case 'b': promo = BISHOP; break;
        case 'r': promo = ROOK; break;
        case 'q': promo = QUEEN; break;
        default: break;
        }
    }
    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    for (Move m : moves) {
        if (m.from() == from && m.to() == to && (promo == 0 || m.promo() == promo)) {
            if (promo == 0 && m.isPromo()) continue;
            return m;
        }
    }
    return Move();
}

Move Position::parseSan(const std::string& input) const {
    std::string san;
    for (char ch : input) if (ch != '!' && ch != '?') san += ch;
    while (!san.empty() && (san.back() == '+' || san.back() == '#')) san.pop_back();
    const std::string rank = stm == WHITE ? "1" : "8";
    if (san == "0-0" || san == "O-O" || san == "oo") return parseUci("e" + rank + "g" + rank);
    if (san == "0-0-0" || san == "O-O-O") return parseUci("e" + rank + "c" + rank);

    MoveList moves;
    moves.reserve(MAX_MOVES);
    genMoves(moves);
    int promo = 0;
    size_t eq = san.find('=');
    if (eq != std::string::npos && eq + 1 < san.size()) {
        switch (std::tolower(static_cast<unsigned char>(san[eq + 1]))) {
        case 'n': promo = KNIGHT; break;
        case 'b': promo = BISHOP; break;
        case 'r': promo = ROOK; break;
        case 'q': promo = QUEEN; break;
        default: break;
        }
        san = san.substr(0, eq);
    }
    std::string target = san.size() >= 2 ? san.substr(san.size() - 2) : san;
    int to = parseSquare(target);
    if (to < 0) return Move();
    std::string prefix = san.substr(0, san.size() - 2);

    int pieceType = PAWN;
    if (!prefix.empty() && std::isupper(static_cast<unsigned char>(prefix[0]))) {
        char c = prefix[0];
        switch (c) {
        case 'N': pieceType = KNIGHT; prefix.erase(0, 1); break;
        case 'B': pieceType = BISHOP; prefix.erase(0, 1); break;
        case 'R': pieceType = ROOK; prefix.erase(0, 1); break;
        case 'Q': pieceType = QUEEN; prefix.erase(0, 1); break;
        case 'K': pieceType = KING; prefix.erase(0, 1); break;
        default: break;
        }
    }
    prefix.erase(std::remove(prefix.begin(), prefix.end(), 'x'), prefix.end());
    int fromFile = -1, fromRank = -1;
    for (char c : prefix) {
        if (c >= 'a' && c <= 'h') fromFile = c - 'a';
        else if (c >= '1' && c <= '8') fromRank = c - '1';
    }
    for (Move m : moves) {
        if (m.to() != to) continue;
        if (typeOf(board[m.from()]) != pieceType) continue;
        if (m.isPromo() && promo && m.promo() != promo) continue;
        if (fromFile >= 0 && fileOf(m.from()) != fromFile) continue;
        if (fromRank >= 0 && rankOf(m.from()) != fromRank) continue;
        if (!isLegal(m)) continue;
        return m;
    }
    return Move();
}

} // namespace arena

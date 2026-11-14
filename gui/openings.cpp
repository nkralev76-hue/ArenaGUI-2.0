#include "openings.h"

#include <algorithm>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace arena {
namespace openings {

namespace {

struct Line { const char* eco; const char* name; const char* san; };

const Line kLines[] = {
    {"B00", "King's Pawn Opening", "e4"},
    {"C20", "King's Pawn Game", "e4 e5"},
    {"C40", "King's Knight Opening", "e4 e5 Nf3"},
    {"C41", "Philidor Defence", "e4 e5 Nf3 d6"},
    {"C42", "Petrov Defence", "e4 e5 Nf3 Nf6"},
    {"C44", "King's Pawn Game", "e4 e5 Nf3 Nc6"},
    {"C44", "Scotch Game", "e4 e5 Nf3 Nc6 d4"},
    {"C45", "Scotch Game", "e4 e5 Nf3 Nc6 d4 exd4 Nxd4"},
    {"C44", "Ponziani Opening", "e4 e5 Nf3 Nc6 c3"},
    {"C46", "Four Knights Game", "e4 e5 Nf3 Nc6 Nc3 Nf6"},
    {"C47", "Four Knights: Scotch", "e4 e5 Nf3 Nc6 Nc3 Nf6 d4"},
    {"C50", "Italian Game", "e4 e5 Nf3 Nc6 Bc4"},
    {"C50", "Italian Game: Giuoco Piano", "e4 e5 Nf3 Nc6 Bc4 Bc5"},
    {"C53", "Italian Game: Classical", "e4 e5 Nf3 Nc6 Bc4 Bc5 c3"},
    {"C54", "Italian Game: Classical", "e4 e5 Nf3 Nc6 Bc4 Bc5 c3 Nf6"},
    {"C55", "Two Knights Defence", "e4 e5 Nf3 Nc6 Bc4 Nf6"},
    {"C57", "Two Knights: Fried Liver", "e4 e5 Nf3 Nc6 Bc4 Nf6 Ng5 d5 exd5 Nxd5"},
    {"C60", "Ruy Lopez", "e4 e5 Nf3 Nc6 Bb5"},
    {"C63", "Ruy Lopez: Schliemann", "e4 e5 Nf3 Nc6 Bb5 f5"},
    {"C65", "Ruy Lopez: Berlin Defence", "e4 e5 Nf3 Nc6 Bb5 Nf6"},
    {"C68", "Ruy Lopez: Exchange", "e4 e5 Nf3 Nc6 Bb5 a6 Bxc6"},
    {"C70", "Ruy Lopez: Morphy Defence", "e4 e5 Nf3 Nc6 Bb5 a6"},
    {"C70", "Ruy Lopez: Morphy Defence", "e4 e5 Nf3 Nc6 Bb5 a6 Ba4"},
    {"C78", "Ruy Lopez: Closed", "e4 e5 Nf3 Nc6 Bb5 a6 Ba4 Nf6 O-O"},
    {"C84", "Ruy Lopez: Closed", "e4 e5 Nf3 Nc6 Bb5 a6 Ba4 Nf6 O-O Be7"},
    {"C89", "Ruy Lopez: Marshall Attack", "e4 e5 Nf3 Nc6 Bb5 a6 Ba4 Nf6 O-O Be7 Re1 b5 Bb3 O-O c3 d5"},
    {"C30", "King's Gambit", "e4 e5 f4"},
    {"C33", "King's Gambit Accepted", "e4 e5 f4 exf4"},
    {"C23", "Bishop's Opening", "e4 e5 Bc4"},
    {"C25", "Vienna Game", "e4 e5 Nc3"},
    {"C21", "Centre Game", "e4 e5 d4"},
    {"B00", "Nimzowitsch Defence", "e4 Nc6"},
    {"B01", "Scandinavian Defence", "e4 d5"},
    {"B01", "Scandinavian: Queen takes", "e4 d5 exd5 Qxd5"},
    {"B02", "Alekhine Defence", "e4 Nf6"},
    {"B06", "Modern Defence", "e4 g6"},
    {"B07", "Pirc Defence", "e4 d6"},
    {"B07", "Pirc: Classical", "e4 d6 d4 Nf6 Nc3 g6"},
    {"B10", "Caro-Kann Defence", "e4 c6"},
    {"B12", "Caro-Kann: Advance", "e4 c6 d4 d5 e5"},
    {"B13", "Caro-Kann: Exchange", "e4 c6 d4 d5 exd5"},
    {"B18", "Caro-Kann: Classical", "e4 c6 d4 d5 Nc3 dxe4 Nxe4 Bf5"},
    {"B20", "Sicilian Defence", "e4 c5"},
    {"B22", "Sicilian: Alapin", "e4 c5 c3"},
    {"B23", "Sicilian: Closed", "e4 c5 Nc3"},
    {"B27", "Sicilian Defence", "e4 c5 Nf3"},
    {"B30", "Sicilian: Old Sicilian", "e4 c5 Nf3 Nc6"},
    {"B31", "Sicilian: Rossolimo", "e4 c5 Nf3 Nc6 Bb5"},
    {"B33", "Sicilian: Sveshnikov", "e4 c5 Nf3 Nc6 d4 cxd4 Nxd4 Nf6 Nc3 e5"},
    {"B40", "Sicilian Defence", "e4 c5 Nf3 e6"},
    {"B44", "Sicilian: Taimanov", "e4 c5 Nf3 e6 d4 cxd4 Nxd4 Nc6"},
    {"B32", "Sicilian: Open", "e4 c5 Nf3 Nc6 d4"},
    {"B50", "Sicilian Defence", "e4 c5 Nf3 d6"},
    {"B54", "Sicilian: Open", "e4 c5 Nf3 d6 d4 cxd4 Nxd4"},
    {"B56", "Sicilian: Open", "e4 c5 Nf3 Nc6 d4 cxd4 Nxd4"},
    {"B56", "Sicilian: Classical", "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3"},
    {"B70", "Sicilian: Dragon", "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 g6"},
    {"B80", "Sicilian: Scheveningen", "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 e6"},
    {"B90", "Sicilian: Najdorf", "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 a6"},
    {"C00", "French Defence", "e4 e6"},
    {"C00", "French Defence", "e4 e6 d4 d5"},
    {"C01", "French: Exchange", "e4 e6 d4 d5 exd5"},
    {"C02", "French: Advance", "e4 e6 d4 d5 e5"},
    {"C03", "French: Tarrasch", "e4 e6 d4 d5 Nd2"},
    {"C10", "French Defence", "e4 e6 d4 d5 Nc3"},
    {"C11", "French: Classical", "e4 e6 d4 d5 Nc3 Nf6"},
    {"C15", "French: Winawer", "e4 e6 d4 d5 Nc3 Bb4"},
    {"A40", "Queen's Pawn Opening", "d4"},
    {"A45", "Indian Defence", "d4 Nf6"},
    {"A45", "Trompowsky Attack", "d4 Nf6 Bg5"},
    {"A46", "Indian Defence", "d4 Nf6 Nf3"},
    {"A50", "Indian Defence", "d4 Nf6 c4"},
    {"A52", "Budapest Gambit", "d4 Nf6 c4 e5"},
    {"A57", "Benko Gambit", "d4 Nf6 c4 c5 d5 b5"},
    {"A60", "Benoni Defence", "d4 Nf6 c4 c5 d5 e6"},
    {"A80", "Dutch Defence", "d4 f5"},
    {"D00", "Queen's Pawn Game", "d4 d5"},
    {"D00", "London System", "d4 d5 Bf4"},
    {"D02", "London System", "d4 d5 Nf3 Nf6 Bf4"},
    {"D06", "Queen's Gambit", "d4 d5 c4"},
    {"D10", "Slav Defence", "d4 d5 c4 c6"},
    {"D15", "Slav Defence", "d4 d5 c4 c6 Nf3 Nf6"},
    {"D20", "Queen's Gambit Accepted", "d4 d5 c4 dxc4"},
    {"D30", "Queen's Gambit Declined", "d4 d5 c4 e6"},
    {"D35", "QGD: Exchange", "d4 d5 c4 e6 Nc3 Nf6 cxd5"},
    {"D37", "QGD", "d4 d5 c4 e6 Nc3 Nf6 Nf3"},
    {"D43", "Semi-Slav Defence", "d4 d5 c4 e6 Nc3 Nf6 Nf3 c6"},
    {"D70", "Grunfeld Defence", "d4 Nf6 c4 g6 Nc3 d5"},
    {"D85", "Grunfeld: Exchange", "d4 Nf6 c4 g6 Nc3 d5 cxd5 Nxd5 e4"},
    {"E15", "Queen's Indian Defence", "d4 Nf6 c4 e6 Nf3 b6"},
    {"E11", "Bogo-Indian Defence", "d4 Nf6 c4 e6 Nf3 Bb4"},
    {"E00", "Catalan Opening", "d4 Nf6 c4 e6 Nf3 d5 g3"},
    {"E20", "Nimzo-Indian Defence", "d4 Nf6 c4 e6 Nc3 Bb4"},
    {"E60", "King's Indian Defence", "d4 Nf6 c4 g6"},
    {"E70", "King's Indian Defence", "d4 Nf6 c4 g6 Nc3 Bg7 e4"},
    {"E90", "King's Indian Defence", "d4 Nf6 c4 g6 Nc3 Bg7 e4 d6 Nf3"},
    {"A10", "English Opening", "c4"},
    {"A15", "English Opening", "c4 Nf6"},
    {"A20", "English Opening", "c4 e5"},
    {"A30", "English: Symmetrical", "c4 c5"},
    {"A04", "Reti Opening", "Nf3"},
    {"A05", "Reti Opening", "Nf3 Nf6"},
    {"A01", "Nimzo-Larsen Attack", "b3"},
    {"A02", "Bird's Opening", "f4"},
    {"A00", "Grob Opening", "g4"},
    {"A00", "Anderssen's Opening", "a3"},
    {"A00", "Saragossa Opening", "c3"},
    {"A00", "Mieses Opening", "d3"},
    {"A00", "Van 't Kruijs Opening", "e3"},
    {"A00", "Barnes Opening", "f3"},
    {"A00", "Benko Opening", "g3"},
    {"A00", "Clemenz Opening", "h3"},
    {"A00", "Ware Opening", "a4"},
    {"A00", "Polish (Sokolsky) Opening", "b4"},
    {"A00", "Desprez Opening", "h4"},
    {"A00", "Dunst Opening", "Nc3"},
    {"A00", "Amar Opening", "Na3"},
    {"A00", "Amar Opening", "Nh3"},
    {"A40", "Queen's Pawn Opening", "d4 e6"},
    {"A40", "Queen's Pawn Opening", "d4 d6"},
    {"A40", "Queen's Pawn Opening", "d4 g6"},
    {"A40", "Queen's Pawn Opening", "d4 b6"},
    {"A40", "Queen's Pawn Opening", "d4 e5"},
    {"A40", "Queen's Pawn Opening", "d4 Nc6"},
    {"A43", "Old Benoni", "d4 c5"},
    {"A10", "English Opening", "c4 e6"},
    {"A10", "English Opening", "c4 g6"},
    {"A11", "English: Caro-Kann", "c4 c6"},
    {"A06", "Reti Opening", "Nf3 d5"},
    {"A04", "Reti Opening", "Nf3 c5"},
    {"A04", "Reti Opening", "Nf3 g6"},
    {"A04", "Reti Opening", "Nf3 f5"},
    {"B00", "Owen Defence", "e4 b6"},
    {"B00", "Fred Defence", "e4 f5"},
    {"B12", "Caro-Kann Defence", "e4 c6 d4 d5"},
    {"C50", "Italian Game: Giuoco Pianissimo", "e4 e5 Nf3 Nc6 Bc4 Bc5 d3"},
    {"C58", "Two Knights: Polerio", "e4 e5 Nf3 Nc6 Bc4 Nf6 Ng5 d5 exd5 Na5"},
    {"C45", "Scotch Game", "e4 e5 Nf3 Nc6 d4 exd4 Nxd4 Nf6"},
    {"C45", "Scotch: Classical", "e4 e5 Nf3 Nc6 d4 exd4 Nxd4 Nf6 Nc3 Bb4"},
    {"C45", "Scotch: Mieses", "e4 e5 Nf3 Nc6 d4 exd4 Nxd4 Nf6 Nxc6"},
    {"C43", "Petrov: Steinitz", "e4 e5 Nf3 Nf6 Nxe5"},
    {"C42", "Petrov: Classical", "e4 e5 Nf3 Nf6 Nxe5 d6 Nf3 Nxe4"},
    {"C29", "Vienna: Vienna Gambit", "e4 e5 Nc3 Nf6 f4"},
    {"C25", "Vienna: Falkbeer", "e4 e5 Nc3 Nc6"},
    {"C30", "King's Gambit: Bishop's", "e4 e5 f4 exf4 Bc4"},
    {"C33", "King's Gambit: Kieseritzky", "e4 e5 f4 exf4 Nf3 g5"},
    {"C67", "Ruy Lopez: Berlin, Open", "e4 e5 Nf3 Nc6 Bb5 Nf6 O-O Nxe4"},
    {"C62", "Ruy Lopez: Steinitz", "e4 e5 Nf3 Nc6 Bb5 d6"},
    {"C84", "Ruy Lopez: Closed, Morphy", "e4 e5 Nf3 Nc6 Bb5 a6 Ba4 Nf6 O-O Be7 Re1 b5 Bb3 d6"},
    {"B21", "Sicilian: Smith-Morra", "e4 c5 d4 cxd4 c3"},
    {"B23", "Sicilian: Grand Prix", "e4 c5 Nc3 Nc6 f4"},
    {"B35", "Sicilian: Accelerated Dragon", "e4 c5 Nf3 Nc6 d4 cxd4 Nxd4 g6"},
    {"B42", "Sicilian: Kan", "e4 c5 Nf3 e6 d4 cxd4 Nxd4 a6"},
    {"B51", "Sicilian: Moscow", "e4 c5 Nf3 d6 Bb5"},
    {"B78", "Sicilian: Dragon, Yugoslav", "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 g6 Be3 Bg7 f3 O-O Qd2"},
    {"B90", "Sicilian: Najdorf, English Attack", "e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 a6 Be3 e5 Nb3"},
    {"C10", "French: Rubinstein", "e4 e6 d4 d5 Nc3 dxe4"},
    {"B14", "Caro-Kann: Panov", "e4 c6 d4 d5 exd5 cxd5 c4"},
    {"B11", "Caro-Kann: Two Knights", "e4 c6 Nc3 d5 Nf3"},
    {"B12", "Caro-Kann: Fantasy", "e4 c6 d4 d5 f3"},
    {"B04", "Alekhine: Modern", "e4 Nf6 e5 Nd5 d4 d6"},
    {"E80", "King's Indian: Samisch", "d4 Nf6 c4 g6 Nc3 Bg7 e4 d6 f3"},
    {"E76", "King's Indian: Four Pawns", "d4 Nf6 c4 g6 Nc3 Bg7 e4 d6 f4"},
    {"E60", "King's Indian: Fianchetto", "d4 Nf6 c4 g6 Nf3 Bg7 g3"},
    {"E92", "King's Indian: Classical", "d4 Nf6 c4 g6 Nc3 Bg7 e4 d6 Nf3 e5"},
    {"E21", "Nimzo-Indian: Three Knights", "d4 Nf6 c4 e6 Nc3 Bb4 Nf3"},
    {"E32", "Nimzo-Indian: Classical", "d4 Nf6 c4 e6 Nc3 Bb4 Qc2"},
    {"D21", "Queen's Gambit Accepted", "d4 d5 c4 dxc4 Nf3 Nf6 e3"},
    {"D04", "Colle System", "d4 d5 Nf3 Nf6 e3"},
    {"A84", "Dutch: Stonewall", "d4 f5 c4 e6 Nc3 d5"},
    {"A87", "Dutch: Leningrad", "d4 f5 c4 Nf6 g3 g6"},
    {"A29", "English: Four Knights", "c4 e5 Nc3 Nc6 Nf3 Nf6"},
};

int pliesOf(const char* line) {
    std::istringstream ss(line);
    std::string token;
    int n = 0;
    while (ss >> token) ++n;
    return n;
}

struct Db {
    std::unordered_map<uint64_t, QString> names;

    Db() {
        std::vector<const Line*> sorted;
        sorted.reserve(sizeof(kLines) / sizeof(kLines[0]));
        for (const Line& l : kLines) sorted.push_back(&l);
        // Shallow lines first so the shortest name covering a position wins.
        std::stable_sort(sorted.begin(), sorted.end(), [](const Line* a, const Line* b) {
            return pliesOf(a->san) < pliesOf(b->san);
        });
        for (const Line* l : sorted) add(*l, true);   // named endpoints win
        for (const Line* l : sorted) add(*l, false);  // then fill the gaps
    }

    void add(const Line& l, bool endpointsOnly) {
        std::istringstream ss(l.san);
        std::vector<std::string> tokens;
        std::string token;
        while (ss >> token) tokens.push_back(token);

        Position pos;
        pos.setStartPos();
        const QString label = QString::fromUtf8(l.eco) + " " + QString::fromUtf8(l.name);
        for (size_t i = 0; i < tokens.size(); ++i) {
            const Move m = pos.parseSan(tokens[i]);
            if (m.isNull()) return;
            pos.makeMove(m);
            if (endpointsOnly && i + 1 < tokens.size()) continue;
            names.emplace(pos.hash, label);
        }
    }
};

} // namespace

QString nameFor(const Position& pos) {
    static const Db db;
    const auto it = db.names.find(pos.hash);
    return it == db.names.end() ? QString() : it->second;
}

} // namespace openings
} // namespace arena

// ArenaEngine - UCI chess engine.
#include "../core/chess.h"
#include "../engine/book.h"
#include "../engine/eval.h"
#include "../engine/search.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <thread>

using namespace arena;

namespace {

struct Engine {
    Position pos;
    Search search;
    Book book;
    std::mt19937 rng{std::random_device{}()};
    std::thread worker;
    std::atomic<bool> searching{false};
    bool useBook = true;
    bool analyseMode = false;
    bool chess960 = false;
    int moveOverhead = 20;

    ~Engine() { if (worker.joinable()) worker.join(); }
};

std::unique_ptr<Engine> engine;

void printLine(const std::string& s) {
    std::cout << s << std::endl;
}

std::string scoreToUci(const SearchLine& line) {
    std::ostringstream ss;
    ss << " multipv " << line.multipv << " score ";
    if (line.mate) {
        int plies = eval::MATE - std::abs(line.score);
        int moves = (plies + 1) / 2;
        if (line.score < 0) moves = -moves;
        ss << "mate " << moves;
    } else {
        ss << "cp " << line.score;
    }
    return ss.str();
}

void sendInfo(const SearchInfo& info, const Position& root) {
    std::ostringstream ss;
    ss << "info depth " << info.depth << " seldepth " << info.seldepth << " time " << info.timeMs
       << " nodes " << info.nodes;
    int64_t nps = info.timeMs > 0 ? int64_t(info.nodes) * 1000 / info.timeMs : 0;
    ss << " nps " << nps << " hashfull " << info.hashfull;
    for (const SearchLine& line : info.lines) {
        std::ostringstream lineSs;
        lineSs << ss.str() << scoreToUci(line) << " pv";
        Position copy = root;
        for (Move m : line.pv) {
            // Keep the castling flag: in Chess960 a king step and castling can
            // share the same from/to, and parseUci would lose the difference.
            Move legal = copy.resolveMove(m);
            if (legal.isNull()) break;
            lineSs << ' ' << copy.uciMove(legal);
            copy.makeMove(legal);
        }
        printLine(lineSs.str());
    }
}

void joinWorker() {
    if (engine && engine->worker.joinable()) engine->worker.join();
    if (engine) engine->searching = false;
}

// In UCI_Chess960 mode every position is treated as a 960 position, even the
// standard setup (index 518), so castling is always reported as king-takes-rook.
void applyChess960Mode() {
    if (engine && engine->chess960) engine->pos.setChess960(true);
}

void cmdUci() {
    printLine("id name ArenaEngine 2.0");
    printLine("id author ArenaGUI Project");
    printLine("option name Hash type spin default 64 min 1 max 2048");
    printLine("option name Threads type spin default 1 min 1 max 64");
    printLine("option name MultiPV type spin default 1 min 1 max 10");
    printLine("option name Skill Level type spin default 20 min 0 max 20");
    printLine("option name OwnBook type check default true");
    printLine("option name Contempt type spin default 15 min -100 max 100");
    printLine("option name Move Overhead type spin default 20 min 0 max 5000");
    printLine("option name UCI_AnalyseMode type check default false");
    printLine("option name UCI_Chess960 type check default false");
    printLine("uciok");
}

void cmdSetOption(std::istringstream& is) {
    std::string token, name, value;
    is >> token; // "name"
    while (is >> token && token != "value") name += (name.empty() ? "" : " ") + token;
    while (is >> token) value += (value.empty() ? "" : " ") + token;
    if (name == "Hash") engine->search.setHash(size_t(std::max(1, atoi(value.c_str()))));
    else if (name == "MultiPV") engine->search.setMultipv(atoi(value.c_str()));
    else if (name == "Skill Level") engine->search.setSkill(atoi(value.c_str()));
    else if (name == "OwnBook") engine->useBook = value == "true";
    else if (name == "Contempt") engine->search.setContempt(atoi(value.c_str()));
    else if (name == "Move Overhead") engine->moveOverhead = atoi(value.c_str());
    else if (name == "UCI_AnalyseMode") engine->analyseMode = value == "true";
    else if (name == "UCI_Chess960") {
        engine->chess960 = value == "true";
        applyChess960Mode();
    }
}

void cmdPosition(std::istringstream& is) {
    std::string token, fen;
    is >> token;
    if (token == "startpos") {
        engine->pos.setStartPos();
        is >> token;
    } else if (token == "fen") {
        while (is >> token && token != "moves") fen += token + " ";
        engine->pos.setFen(fen);
    } else return;
    applyChess960Mode();
    while (is >> token) {
        if (token == "moves") continue;
        Move m = engine->pos.parseUci(token);
        if (m.isNull()) break;
        engine->pos.makeMove(m);
    }
}

void cmdGo(std::istringstream& is) {
    joinWorker();
    SearchLimits limits;
    std::string token;
    while (is >> token) {
        if (token == "wtime") is >> limits.wtime;
        else if (token == "btime") is >> limits.btime;
        else if (token == "winc") is >> limits.winc;
        else if (token == "binc") is >> limits.binc;
        else if (token == "movestogo") is >> limits.movestogo;
        else if (token == "depth") is >> limits.depth;
        else if (token == "nodes") is >> limits.nodes;
        else if (token == "movetime") is >> limits.movetime;
        else if (token == "infinite") limits.infinite = true;
        else if (token == "ponder") limits.infinite = true;
        else if (token == "searchmoves") {
            while (is >> token) {
                Move m = engine->pos.parseUci(token);
                if (!m.isNull()) limits.searchMoves.push_back(m);
            }
        }
    }
    if (limits.wtime > 0) limits.wtime = std::max(1, limits.wtime - engine->moveOverhead);
    if (limits.btime > 0) limits.btime = std::max(1, limits.btime - engine->moveOverhead);

    // Opening book
    if (engine->useBook && !limits.infinite && limits.searchMoves.empty() && engine->pos.halfmove < 16 && !engine->analyseMode) {
        if (engine->pos.fullmove <= 10) {
            Move m = engine->book.probe(engine->pos, engine->rng);
            if (!m.isNull()) {
                const std::string uci = engine->pos.uciMove(m);
                printLine("info string book move " + uci);
                printLine("bestmove " + uci);
                return;
            }
        }
    }

    engine->searching = true;
    Position snapshot = engine->pos;
    engine->worker = std::thread([snapshot, limits]() mutable {
        Move best = engine->search.search(snapshot, limits, [&snapshot](const SearchInfo& info) {
            sendInfo(info, snapshot);
        });
        // Use the root position's UCI encoding: in Chess960 castling is
        // king-takes-rook, which is not the internal from/to of the move.
        if (!best.isNull()) printLine("bestmove " + snapshot.uciMove(best));
        else printLine("bestmove 0000");
        engine->searching = false;
    });
}

void cmdPerft(std::istringstream& is) {
    int depth = 1;
    is >> depth;
    auto t0 = std::chrono::steady_clock::now();
    uint64_t n = Search::perft(engine->pos, depth);
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    printLine("info string perft " + std::to_string(depth) + " nodes " + std::to_string(n) + " time " +
              std::to_string(int(ms)) + "ms");
    printLine("nodes " + std::to_string(n));
}

} // namespace

int main() {
    zob::init();
    eval::init();
    engine = std::make_unique<Engine>();
    engine->pos.setStartPos();

    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream is(line);
        std::string cmd;
        is >> cmd;
        if (cmd.empty()) continue;
        if (cmd == "uci") cmdUci();
        else if (cmd == "isready") printLine("readyok");
        else if (cmd == "ucinewgame") {
            engine->search.clear();
            engine->pos.setStartPos();
            applyChess960Mode();
        } else if (cmd == "setoption") cmdSetOption(is);
        else if (cmd == "position") cmdPosition(is);
        else if (cmd == "go") cmdGo(is);
        else if (cmd == "stop") engine->search.stop();
        else if (cmd == "quit" || cmd == "exit") {
            engine->search.stop();
            joinWorker();
            break;
        } else if (cmd == "ponderhit") engine->search.stop();
        else if (cmd == "d" || cmd == "print") printLine(engine->pos.toAscii() + engine->pos.fen());
        else if (cmd == "perft") cmdPerft(is);
        else if (cmd == "eval") printLine("info string eval " + std::to_string(eval::evaluate(engine->pos)));
    }
    return 0;
}

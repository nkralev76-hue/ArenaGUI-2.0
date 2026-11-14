#include "../core/chess.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace arena;

int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: pgncheck file.pgn\n"); return 2; }
    std::ifstream in(argv[1]);
    if (!in) { printf("cannot open %s\n", argv[1]); return 2; }
    std::stringstream buf;
    buf << in.rdbuf();
    std::string text = buf.str();

    size_t pos = text.rfind(']');
    std::string body = pos == std::string::npos ? text : text.substr(pos + 1);
    std::istringstream ss(body);
    std::string token;
    Position pos_;
    pos_.setStartPos();
    int plies = 0;
    int failures = 0;
    while (ss >> token) {
        if (token.empty()) continue;
        if (token == "1-0" || token == "0-1" || token == "1/2-1/2" || token == "*") continue;
        // strip move numbers like "12." or "12..."
        while (!token.empty() && (isdigit(static_cast<unsigned char>(token[0])) || token[0] == '.')) token.erase(0, 1);
        if (token.empty()) continue;
        Move m = pos_.parseSan(token);
        if (m.isNull()) {
            printf("ILLEGAL %s at ply %d (fen %s)\n", token.c_str(), plies, pos_.fen().c_str());
            ++failures;
            break;
        }
        pos_.makeMove(m);
        ++plies;
    }
    printf("plies %d failures %d\n", plies, failures);
    return failures ? 1 : 0;
}

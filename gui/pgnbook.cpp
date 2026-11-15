#include "pgnbook.h"

#include <QFile>

#include <algorithm>
#include <cctype>
#include <sstream>

namespace arena {

namespace {

// Drops {comments}, (variations) and ; rest-of-line comments.
std::string stripComments(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    int brace = 0, paren = 0;
    bool lineComment = false;
    for (const char c : raw) {
        if (lineComment) {
            if (c == '\n') { lineComment = false; out.push_back(' '); }
            continue;
        }
        if (brace > 0) { if (c == '}') --brace; continue; }
        if (paren > 0) { if (c == ')') --paren; continue; }
        if (c == '{') { ++brace; out.push_back(' '); continue; }
        if (c == '(') { ++paren; out.push_back(' '); continue; }
        if (c == ';') { lineComment = true; out.push_back(' '); continue; }
        if (c == '}') { continue; }
        out.push_back(c);
    }
    return out;
}

// Splits a multi-game PGN into one string per game.
std::vector<std::string> splitGames(const std::string& text) {
    std::vector<std::string> games;
    std::string cur;
    bool inMoves = false;
    std::istringstream ss(text);
    std::string line;
    while (std::getline(ss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t first = line.find_first_not_of(" \t");
        const bool isTag = first != std::string::npos && line[first] == '[';
        if (isTag && inMoves) {
            games.push_back(cur);
            cur.clear();
            inMoves = false;
        }
        if (!isTag && first != std::string::npos) inMoves = true;
        cur += line;
        cur.push_back('\n');
    }
    if (cur.find_first_not_of(" \t\r\n") != std::string::npos) games.push_back(cur);
    return games;
}

bool isResultToken(const std::string& t) {
    return t == "1-0" || t == "0-1" || t == "1/2-1/2" || t == "*";
}

QString tagValueStr(const std::string& game, const std::string& key) {
    const std::string tag = "[" + key + " \"";
    auto pos = game.find(tag);
    if (pos == std::string::npos) return QString();
    pos += tag.size();
    auto end = game.find('"', pos);
    if (end == std::string::npos) return QString();
    return QString::fromUtf8(game.substr(pos, end - pos).c_str());
}

// "12.e4" / "12...c5" / "12." -> "e4" / "c5" / ""
std::string stripMoveNumber(std::string t) {
    size_t i = 0;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) ++i;
    if (i == 0) return t;
    size_t j = i;
    while (j < t.size() && t[j] == '.') ++j;
    if (j == i) return t;
    return t.substr(j);
}

std::string trimAnnotations(std::string t) {
    while (!t.empty() && (t.back() == '!' || t.back() == '?')) t.pop_back();
    while (!t.empty() && (t.front() == '!' || t.front() == '?')) t.erase(t.begin());
    return t;
}

std::string startFenFromTags(const std::string& game) {
    static const std::string key = "[FEN \"";
    const size_t at = game.find(key);
    if (at == std::string::npos) return std::string();
    const size_t begin = at + key.size();
    const size_t end = game.find('"', begin);
    if (end == std::string::npos) return std::string();
    return game.substr(begin, end - begin);
}

} // namespace

void PgnBook::clear() {
    entries_.clear();
    path_.clear();
    games_ = 0;
}

void PgnBook::addGame(const std::string& pgn, int maxPlies) {
    Position pos;
    const std::string fen = startFenFromTags(pgn);
    if (fen.empty()) pos.setStartPos();
    else if (!pos.setFen(fen)) return;

    const std::string body = stripComments(pgn);
    size_t start = 0;
    const size_t tagEnd = body.rfind(']');
    if (tagEnd != std::string::npos) start = tagEnd + 1;

    std::istringstream ss(body.substr(start));
    std::string token;
    int ply = 0;
    bool played = false;
    while (ply < maxPlies && (ss >> token)) {
        if (isResultToken(token)) continue;
        token = stripMoveNumber(token);
        if (token.empty()) continue;
        if (token[0] == '$') continue;
        token = trimAnnotations(token);
        if (token.empty()) continue;
        const Move m = pos.parseSan(token);
        if (m.isNull() || !pos.isLegal(m)) break;
        entries_.push_back({pos.hash, m, 1});
        played = true;
        pos.makeMove(m);
        ++ply;
    }
    if (played) ++games_;
}

bool PgnBook::loadFile(const QString& path, int maxPlies, QString* error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = QObject::tr("Cannot open %1").arg(path);
        return false;
    }
    QByteArray data = f.readAll();
    f.close();
    if (data.startsWith(QByteArray::fromHex("EFBBBF"))) data.remove(0, 3); // UTF-8 BOM

    entries_.clear();
    games_ = 0;
    path_ = path;
    maxPlies_ = maxPlies;
    const std::string text = data.toStdString();
    for (const std::string& game : splitGames(text)) addGame(game, maxPlies);

    std::sort(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) {
        if (a.hash != b.hash) return a.hash < b.hash;
        return a.move.data < b.move.data;
    });
    size_t out = 0;
    for (size_t i = 0; i < entries_.size(); ++i) {
        if (out > 0 && entries_[out - 1].hash == entries_[i].hash &&
            entries_[out - 1].move == entries_[i].move) {
            entries_[out - 1].count += entries_[i].count;
        } else {
            entries_[out++] = entries_[i];
        }
    }
    entries_.resize(out);
    return !entries_.empty();
}

Move PgnBook::probe(const Position& pos, std::mt19937& rng) const {
    if (entries_.empty()) return Move();
    const Entry needle{pos.hash, Move(), 0};
    auto range = std::equal_range(entries_.begin(), entries_.end(), needle,
                                  [](const Entry& a, const Entry& b) { return a.hash < b.hash; });
    if (range.first == range.second) return Move();
    int total = 0;
    for (auto it = range.first; it != range.second; ++it) total += it->count;
    if (total <= 0) return range.first->move;
    int pick = int(rng() % static_cast<unsigned>(total));
    for (auto it = range.first; it != range.second; ++it) {
        pick -= it->count;
        if (pick < 0) return it->move;
    }
    return range.first->move;
}

bool PgnBook::listGames(const QString& path, std::vector<PgnGameInfo>& out, QString* error) {
    out.clear();
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = QObject::tr("Cannot open %1").arg(path);
        return false;
    }
    QByteArray data = f.readAll();
    f.close();
    if (data.startsWith(QByteArray::fromHex("EFBBBF"))) data.remove(0, 3);
    const std::string text = data.toStdString();
    auto games = splitGames(text);
    for (const auto& g : games) {
        PgnGameInfo info;
        info.white = tagValueStr(g, "White");
        info.black = tagValueStr(g, "Black");
        info.result = tagValueStr(g, "Result");
        info.date = tagValueStr(g, "Date");
        info.event = tagValueStr(g, "Event");
        info.round = tagValueStr(g, "Round");
        info.fullText = QString::fromUtf8(g.c_str());
        if (info.white.isEmpty() && info.black.isEmpty() && info.result.isEmpty() && info.event.isEmpty()) {
            // try to see if it has any move content
        }
        out.push_back(info);
    }
    if (out.empty() && error) *error = QObject::tr("No games found in file");
    return !out.empty();
}

} // namespace arena

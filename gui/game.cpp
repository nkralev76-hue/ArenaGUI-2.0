#include "game.h"

#include <QRegularExpression>
#include <algorithm>
#include <functional>

namespace arena {

Game::Game(QObject* parent) : QObject(parent) {
    tick_.setInterval(100);
    connect(&tick_, &QTimer::timeout, this, &Game::tickClock);
    root_ = std::make_unique<MoveNode>();
    current_ = root_.get();
    pos_.setStartPos();
    startPos_.setStartPos();
    startFen_ = QString::fromStdString(pos_.fen());
    tags_.date = QDate::currentDate().toString("yyyy.MM.dd");
}

QString Game::nagString(int nag) {
    switch (nag) {
    case 1: return "!";
    case 2: return "?";
    case 3: return "!!";
    case 4: return "??";
    case 5: return "!?";
    case 6: return "?!";
    default: return QString();
    }
}

int Game::currentPly() const {
    if (!current_) return 0;
    int d = 0;
    for (const MoveNode* n = current_; n && n->parent; n = n->parent) ++d;
    return d;
}

bool Game::isAtTip() const {
    if (mainline_.isEmpty()) return current_ == root_.get();
    return current_ == mainline_.last() && current_->children.empty();
}

MoveNode* Game::nodeAtMainlinePly(int ply) const {
    if (ply <= 0 || ply > mainline_.size()) return nullptr;
    return mainline_[ply - 1];
}

QString Game::sanAt(int i) const {
    MoveNode* n = nodeAtMainlinePly(i + 1);
    return n ? n->san : QString();
}

Move Game::moveAt(int i) const {
    MoveNode* n = nodeAtMainlinePly(i + 1);
    return n ? n->move : Move();
}

int Game::nagAt(int ply) const {
    MoveNode* n = nodeAtMainlinePly(ply + 1);
    return n ? n->nag : 0;
}

void Game::setNag(int ply, int nag) {
    MoveNode* n = nodeAtMainlinePly(ply + 1);
    if (!n) return;
    n->nag = nag;
    emit positionChanged();
}

QString Game::commentAt(int ply) const {
    MoveNode* n = nodeAtMainlinePly(ply + 1);
    return n ? n->comment : QString();
}

void Game::setComment(int ply, const QString& comment) {
    MoveNode* n = nodeAtMainlinePly(ply + 1);
    if (!n) return;
    n->comment = comment;
    emit positionChanged();
}

QString Game::uciMoveOf(int i) const {
    Position p = startPos_;
    for (int k = 0; k <= i; ++k) {
        MoveNode* n = nodeAtMainlinePly(k + 1);
        if (!n) return QString();
        if (k == i) return QString::fromStdString(p.uciMove(n->move));
        p.makeMove(n->move);
    }
    return QString();
}

void Game::rebuildMainlineCache() {
    mainline_.clear();
    MoveNode* n = root_.get();
    while (n && !n->children.empty()) {
        n = n->children[0].get();
        mainline_.push_back(n);
    }
}

void Game::promoteToMainline(MoveNode* node) {
    // Walk up from `node` and make it the first child at every level, so the path
    // from the root through it becomes the main line. The line that was main until
    // now stays in the tree as a variation.
    while (node && node->parent) {
        auto& siblings = node->parent->children;
        if (!siblings.empty() && siblings.front().get() != node) {
            auto it = std::find_if(siblings.begin(), siblings.end(),
                                   [node](const std::unique_ptr<MoveNode>& n) { return n.get() == node; });
            if (it != siblings.end()) std::rotate(siblings.begin(), it, it + 1);
        }
        node = node->parent;
    }
    rebuildMainlineCache();
}

void Game::rebuildToNode(MoveNode* node) {
    pos_ = startPos_;
    QVector<MoveNode*> path;
    for (MoveNode* n = node; n && n != root_.get(); n = n->parent) path.push_back(n);
    std::reverse(path.begin(), path.end());
    for (MoveNode* n : path) pos_.makeMove(n->move);
    current_ = node ? node : root_.get();
    if (current_ != root_.get()) {
        wMs_ = current_->wMsAfter;
        bMs_ = current_->bMsAfter;
    } else {
        wMs_ = tc_.baseMs;
        bMs_ = tc_.baseMs;
    }
    emit clockChanged(WHITE, wMs_);
    emit clockChanged(BLACK, bMs_);
}

void Game::newGame(const QString& startFen, const GameTags& tags, int chess960Index) {
    stopClock();
    chess960StartIndex_ = chess960Index;
    if (chess960Index >= 0) {
        pos_.setChess960StartPos(chess960Index);
    } else {
        pos_.setFen(startFen.isEmpty() ? std::string("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") : startFen.toStdString());
    }
    startPos_ = pos_;
    startFen_ = QString::fromStdString(pos_.fen());
    root_ = std::make_unique<MoveNode>();
    current_ = root_.get();
    mainline_.clear();
    result_ = GameResult::InProgress;
    endReason_.clear();
    tags_ = tags;
    if (tags_.date.isEmpty()) tags_.date = QDate::currentDate().toString("yyyy.MM.dd");
    wMs_ = bMs_ = tc_.baseMs;
    clockColor_ = -1;
    emit positionChanged();
}

void Game::setTimeControl(const TimeControl& tc) {
    tc_ = tc;
    wMs_ = bMs_ = tc.baseMs;
    emit clockChanged(WHITE, wMs_);
    emit clockChanged(BLACK, bMs_);
}

void Game::setRemaining(int color, qint64 ms) {
    if (color == WHITE) wMs_ = ms; else bMs_ = ms;
    emit clockChanged(color, ms);
}

bool Game::isLegal(Move m) const {
    return !pos_.resolveMove(m).isNull();
}

QString Game::uciMoveList() const {
    // Replay the line so each move can be encoded against the position in which
    // it was played. In Chess960 this turns castling into king-takes-rook.
    Position p = startPos_;
    QStringList list;
    list.reserve(mainline_.size());
    for (MoveNode* n : mainline_) {
        list << QString::fromStdString(p.uciMove(n->move));
        p.makeMove(n->move);
    }
    return list.join(' ');
}

QVector<qint64> Game::mainlineClockMs(int color) const {
    QVector<qint64> out;
    out.reserve(mainline_.size());
    for (const MoveNode* n : mainline_)
        out.append(color == WHITE ? n->wMsAfter : n->bMsAfter);
    return out;
}

void Game::setMainlineClockMs(int color, const QVector<qint64>& values) {
    const int count = std::min<int>(mainline_.size(), values.size());
    for (int i = 0; i < count; ++i) {
        if (color == WHITE) mainline_[i]->wMsAfter = values[i];
        else mainline_[i]->bMsAfter = values[i];
    }
}

bool Game::play(Move m, bool asVariation) {
    if (finished()) return false;
    // resolveMove keeps the castling flag. In Chess960 a king step and castling
    // can share from/to, so comparing only from/to would silently turn a castle
    // into a normal king move (or the other way around).
    m = pos_.resolveMove(m);
    if (m.isNull()) return false;

    // If this move already exists as a child, traverse to it.
    for (auto& child : current_->children) {
        if (child->move.from() == m.from() && child->move.to() == m.to() &&
            child->move.promo() == m.promo() && child->move.isCastle() == m.isCastle()) {
            lastMoveUci_ = QString::fromStdString(pos_.uciMove(child->move));
            stopClock();
            // Continuing an existing line (for example an old variation the user
            // rewound to) makes it the main line again.
            if (!asVariation) promoteToMainline(child.get());
            rebuildToNode(child.get());
            emit moved(current_->ply(), m, child->san);
            emit positionChanged();
            afterMove();
            return true;
        }
    }

    const QString san = QString::fromStdString(pos_.toSan(m));
    lastMoveUci_ = QString::fromStdString(pos_.uciMove(m));
    const int movingColor = pos_.stm;
    pos_.makeMove(m);

    auto node = std::make_unique<MoveNode>();
    node->move = m;
    node->san = san;
    node->parent = current_;
    if (tc_.enabled) {
        qint64& ms = movingColor == WHITE ? wMs_ : bMs_;
        ms = std::max<qint64>(0, ms + tc_.incMs);
        emit clockChanged(movingColor, ms);
    }
    node->wMsAfter = wMs_;
    node->bMsAfter = bMs_;
    MoveNode* raw = node.get();
    current_->children.push_back(std::move(node));
    current_ = raw;
    if (!asVariation) {
        // The user went back in the history and played a different move: the new move
        // becomes the main line and the old continuation is kept as a variation.
        // Appending it instead made it an invisible sibling, so mainline_ (and with it
        // ply(), the PGN and the engine) kept following the old line.
        promoteToMainline(raw);
    } else {
        rebuildMainlineCache();
    }

    emit moved(current_->ply(), m, san);
    emit positionChanged();
    afterMove();
    return true;
}

bool Game::playUci(const QString& uci, bool asVariation) {
    Move m = pos_.parseUci(uci.toStdString());
    return play(m, asVariation);
}

bool Game::playSan(const QString& san, bool asVariation) {
    Move m = pos_.parseSan(san.toStdString());
    return play(m, asVariation);
}

bool Game::playLan(const QString& lan) { return playUci(lan); }

void Game::afterMove() {
    if (checkGameEnd()) return;
    if (tc_.enabled && !finished()) startClock(pos_.stm);
}

bool Game::checkGameEnd() {
    if (pos_.isInsufficientMaterial()) { finish(GameResult::Draw, tr("Insufficient material")); return true; }
    if (pos_.halfmove >= 100) { finish(GameResult::Draw, tr("Fifty-move rule")); return true; }
    if (pos_.isRepetition(3)) { finish(GameResult::Draw, tr("Threefold repetition")); return true; }
    if (!pos_.anyLegalMove()) {
        if (pos_.inCheck()) finish(pos_.stm == WHITE ? GameResult::BlackWin : GameResult::WhiteWin, tr("Checkmate"));
        else finish(GameResult::Draw, tr("Stalemate"));
        return true;
    }
    return false;
}

void Game::finish(GameResult r, const QString& reason) {
    stopClock();
    result_ = r;
    endReason_ = reason;
    emit gameEnded(r, reason);
}

void Game::resign(int color) {
    if (finished()) return;
    finish(color == WHITE ? GameResult::BlackWin : GameResult::WhiteWin, tr("%1 resigned").arg(color == WHITE ? tr("White") : tr("Black")));
}

void Game::declareDraw(const QString& reason) {
    if (finished()) return;
    finish(GameResult::Draw, reason);
}

void Game::forceResult(GameResult r, const QString& reason) {
    if (finished()) return;
    finish(r, reason);
}

void Game::abortGame(const QString& reason) {
    if (finished()) return;
    finish(GameResult::Draw, reason);
}


void Game::goToNode(MoveNode* node) {
    if (finished()) {
        rebuildToNode(node ? node : root_.get());
        emit positionChanged();
        return;
    }
    stopClock();
    rebuildToNode(node ? node : root_.get());
    emit positionChanged();
    if (!finished() && tc_.enabled) startClock(pos_.stm);
}

void Game::setNag(MoveNode* node, int nag) {
    if (!node || node == root_.get()) return;
    node->nag = nag;
    emit positionChanged();
}

void Game::setComment(MoveNode* node, const QString& comment) {
    if (!node || node == root_.get()) return;
    node->comment = comment;
    emit positionChanged();
}

void Game::goToPly(int ply) {
    if (finished()) {
        if (ply <= 0) rebuildToNode(root_.get()); else rebuildToNode(nodeAtMainlinePly(ply));
        emit positionChanged();
        return;
    }
    stopClock();
    if (ply <= 0) rebuildToNode(root_.get()); else rebuildToNode(nodeAtMainlinePly(ply));
    emit positionChanged();
    if (isAtTip() && !finished() && tc_.enabled) startClock(pos_.stm);
}

void Game::goForward() {
    if (!current_ || current_->children.empty()) return;
    stopClock();
    rebuildToNode(current_->children[0].get());
    emit positionChanged();
    if (isAtTip() && !finished() && tc_.enabled) startClock(pos_.stm);
}

void Game::goBack() {
    if (!current_ || current_ == root_.get()) return;
    stopClock();
    rebuildToNode(current_->parent);
    emit positionChanged();
    if (isAtTip() && !finished() && tc_.enabled) startClock(pos_.stm);
}

void Game::undo() {
    if (mainline_.isEmpty()) return;
    if (finished()) {
        result_ = GameResult::InProgress;
        endReason_.clear();
        MoveNode* last = mainline_.last();
        MoveNode* parent = last->parent;
        if (parent && !parent->children.empty() && parent->children[0].get() == last) {
            parent->children.erase(parent->children.begin());
        }
        rebuildMainlineCache();
        rebuildToNode(mainline_.isEmpty() ? root_.get() : mainline_.last());
        emit positionChanged();
        if (tc_.enabled) startClock(pos_.stm);
        return;
    }
    stopClock();
    MoveNode* last = mainline_.last();
    MoveNode* parent = last->parent;
    if (parent && !parent->children.empty() && parent->children[0].get() == last) {
        parent->children.erase(parent->children.begin());
    }
    rebuildMainlineCache();
    rebuildToNode(mainline_.isEmpty() ? root_.get() : mainline_.last());
    emit positionChanged();
    if (tc_.enabled && !finished()) startClock(pos_.stm);
}

void Game::startClock(int color) {
    clockColor_ = color;
    if (!tick_.isActive()) tick_.start();
}

void Game::stopClock() {
    clockColor_ = -1;
    tick_.stop();
}

void Game::tickClock() {
    if (clockColor_ < 0 || finished() || !tc_.enabled) { tick_.stop(); return; }
    qint64& ms = clockColor_ == WHITE ? wMs_ : bMs_;
    ms = std::max<qint64>(0, ms - tick_.interval());
    emit clockChanged(clockColor_, ms);
    if (ms == 0) {
        const int flagged = clockColor_;
        tick_.stop();
        clockColor_ = -1;
        emit flagFell(flagged);
    }
}

bool Game::setFen(const QString& fen, QString* error) {
    Position p;
    if (!p.setFen(fen.toStdString())) {
        if (error) *error = tr("Invalid FEN string.");
        return false;
    }
    stopClock();
    pos_ = p;
    startPos_ = p;
    startFen_ = QString::fromStdString(p.fen());
    root_ = std::make_unique<MoveNode>();
    current_ = root_.get();
    mainline_.clear();
    result_ = GameResult::InProgress;
    endReason_.clear();
    emit positionChanged();
    emit clockChanged(WHITE, wMs_);
    emit clockChanged(BLACK, bMs_);
    return true;
}

QString Game::resultString() const {
    switch (result_) {
    case GameResult::WhiteWin: return "1-0";
    case GameResult::BlackWin: return "0-1";
    case GameResult::Draw: return "1/2-1/2";
    default: return "*";
    }
}

QString Game::resultToPgn(GameResult r) {
    switch (r) {
    case GameResult::WhiteWin: return "1-0";
    case GameResult::BlackWin: return "0-1";
    case GameResult::Draw: return "1/2-1/2";
    default: return "*";
    }
}

QString Game::movetextSan(int startPly, int endPly) const {
    if (endPly < 0) endPly = int(mainline_.size());
    startPly = std::clamp(startPly, 0, int(mainline_.size()));
    endPly = std::clamp(endPly, startPly, int(mainline_.size()));
    QString out;
    for (int i = startPly; i < endPly; ++i) {
        if (i % 2 == 0) out += QString::number(i / 2 + 1) + ". ";
        out += mainline_[i]->san + nagString(mainline_[i]->nag);
        out += ' ';
    }
    return out.trimmed();
}
QString Game::pgn() const {
    QString out;
    out += QString("[Event \"%1\"]\n").arg(tags_.event);
    out += QString("[Site \"%1\"]\n").arg(tags_.site);
    out += QString("[Date \"%1\"]\n").arg(tags_.date);
    out += QString("[Round \"%1\"]\n").arg(tags_.round);
    out += QString("[White \"%1\"]\n").arg(tags_.white);
    out += QString("[Black \"%1\"]\n").arg(tags_.black);
    if (!tags_.whiteElo.isEmpty()) out += QString("[WhiteElo \"%1\"]\n").arg(tags_.whiteElo);
    if (!tags_.blackElo.isEmpty()) out += QString("[BlackElo \"%1\"]\n").arg(tags_.blackElo);
    const Position sp = startPos_;
    if (sp.chess960) out += QString("[Variant \"Chess960\"]\n");
    if (sp.fen() != "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" || sp.chess960)
        out += QString("[FEN \"%1\"]\n[SetUp \"1\"]\n").arg(startFen_);
    if (result_ != GameResult::InProgress) out += QString("[Termination \"%1\"]\n").arg(endReason_);
    out += QString("[Result \"%1\"]\n\n").arg(resultString());
    QString body;
    std::function<void(const MoveNode*, bool)> emitSeq = [&](const MoveNode* start, bool forceNum) {
        const MoveNode* n = start; bool fn = forceNum;
        while (n) {
            const int plyIdx = n->ply() - 1; const bool whiteMove = (plyIdx % 2 == 0);
            if (whiteMove) body += QString::number(plyIdx / 2 + 1) + ". ";
            else if (fn) body += QString::number(plyIdx / 2 + 1) + "... ";
            body += n->san + nagString(n->nag);
            if (!n->comment.isEmpty()) { QString c = n->comment; c.replace('}', ')'); body += " {" + c + "}"; }
            bool forceAfter = !n->comment.isEmpty();
            // Emit alternative variations (siblings after this node in parent's child list).
            if (n->parent) {
                const auto& sibs = n->parent->children;
                auto it = std::find_if(sibs.begin(), sibs.end(), [&](const std::unique_ptr<MoveNode>& p){ return p.get() == n; });
                if (it != sibs.end()) {
                    for (auto jt = it + 1; jt != sibs.end(); ++jt) {
                        body += " (";
                        emitSeq(jt->get(), true);
                        body += ")";
                        forceAfter = true;
                    }
                }
            }
            if (!n->children.empty()) { body += " "; n = n->children[0].get(); fn = forceAfter; } else n = nullptr;
        }
    };
    if (!root_->children.empty()) emitSeq(root_->children[0].get(), false);
    QString wrapped; int lineLen = 0;
    const QStringList toks = body.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    for (const QString& tk : toks) {
        if (lineLen + tk.size() > 78 && lineLen > 0) { wrapped += '\n'; lineLen = 0; }
        if (lineLen) { wrapped += ' '; ++lineLen; }
        wrapped += tk; lineLen += tk.size();
    }
    if (!wrapped.isEmpty()) wrapped += ' ';
    wrapped += resultString(); out += wrapped; return out;
}

bool Game::loadPgn(const QString& text, QString* error) {
    GameTags tags; QRegularExpression tagRe(R"re(\[([A-Za-z0-9_]+)\s+"([^"]*)"\])re");
    auto itTag = tagRe.globalMatch(text); QString fen; QString variant;
    while (itTag.hasNext()) {
        auto m = itTag.next(); const QString key = m.captured(1), value = m.captured(2);
        if (key == "White") tags.white = value; else if (key == "Black") tags.black = value;
        else if (key == "Event") tags.event = value; else if (key == "Site") tags.site = value;
        else if (key == "Round") tags.round = value; else if (key == "Date") tags.date = value;
        else if (key == "FEN") fen = value; else if (key == "Variant") variant = value;
        else if (key == "WhiteElo") tags.whiteElo = value; else if (key == "BlackElo") tags.blackElo = value;
    }
    GameResult loadedResult = GameResult::InProgress;
    { const QString trimmed = text.trimmed();
      if (trimmed.endsWith("1-0")) loadedResult = GameResult::WhiteWin;
      else if (trimmed.endsWith("0-1")) loadedResult = GameResult::BlackWin;
      else if (trimmed.endsWith("1/2-1/2")) loadedResult = GameResult::Draw; }
    int bodyStart = text.lastIndexOf(']');
    QString body = bodyStart >= 0 ? text.mid(bodyStart + 1) : text;

    QStringList pgnComments;
    { QRegularExpression cmtRe(R"(\{([^}]*)\})"); QString outStr; int last = 0; auto it = cmtRe.globalMatch(body);
      while (it.hasNext()) { auto m = it.next(); outStr += body.mid(last, m.capturedStart() - last);
        outStr += QString(" __CMT%1__ ").arg(pgnComments.size()); pgnComments << m.captured(1).trimmed(); last = m.capturedEnd(); }
      outStr += body.mid(last); body = outStr; }
    { QRegularExpression lcRe(R"(;([^\n\r]*))"); QString outStr; int last = 0; auto it = lcRe.globalMatch(body);
      while (it.hasNext()) { auto m = it.next(); outStr += body.mid(last, m.capturedStart() - last);
        outStr += QString(" __CMT%1__ ").arg(pgnComments.size()); pgnComments << m.captured(1).trimmed(); last = m.capturedEnd(); }
      outStr += body.mid(last); body = outStr; }

    body.replace('(', " ( ").replace(')', " ) ");
    body.replace(QRegularExpression(R"(\d+\.(\.\.)?)"), " ");
    body.replace(QRegularExpression(R"((1-0|0-1|1/2-1/2|\*))"), " ");
    QStringList tokens = body.split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);

    if (fen.isEmpty()) fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    newGame(fen, tags);
    if (variant.compare("Chess960", Qt::CaseInsensitive) == 0 || variant.compare("Fischerandom", Qt::CaseInsensitive) == 0) { pos_.chess960 = true; startPos_.chess960 = true; }
    setTimeControl(TimeControl{});

    QVector<MoveNode*> ravStack;
    auto nagFromDollar = [](const QString& t) -> int {
        if (t == "$1") return 1; if (t == "$2") return 2; if (t == "$3") return 3;
        if (t == "$4") return 4; if (t == "$5") return 5; if (t == "$6") return 6; return 0;
    };
    auto stripNag = [](QString s, int& nag) -> QString {
        nag = 0;
        if (s.endsWith("!!")) { nag = 3; s.chop(2); }
        else if (s.endsWith("??")) { nag = 4; s.chop(2); }
        else if (s.endsWith("!?")) { nag = 5; s.chop(2); }
        else if (s.endsWith("?!")) { nag = 6; s.chop(2); }
        else if (s.endsWith('!')) { nag = 1; s.chop(1); }
        else if (s.endsWith('?')) { nag = 2; s.chop(1); }
        return s;
    };

    for (const QString& token : tokens) {
        if (token == "(") {
            MoveNode* returnNode = current_;
            MoveNode* branchPoint = (current_ && current_->parent) ? current_->parent : root_.get();
            ravStack.push_back(returnNode);
            rebuildToNode(branchPoint);
            continue;
        }
        if (token == ")") {
            if (!ravStack.isEmpty()) {
                MoveNode* returnNode = ravStack.back();
                ravStack.pop_back();
                rebuildToNode(returnNode ? returnNode : root_.get());
            }
            continue;
        }
        if (token.startsWith("__CMT") && token.endsWith("__")) {
            bool okIdx = false; int idx = token.mid(5, token.size() - 7).toInt(&okIdx);
            if (okIdx && idx >= 0 && idx < pgnComments.size() && current_ && current_ != root_.get())
                current_->comment = pgnComments[idx];
            continue;
        }
        if (token.startsWith('$')) {
            int tn = nagFromDollar(token);
            if (tn && current_ && current_ != root_.get()) current_->nag = tn;
            continue;
        }
        int nag = 0; QString san = stripNag(token, nag);
        if (san.isEmpty()) continue;
        if (!playSan(san, true)) { if (error) *error = tr("Could not parse move \"%1\".").arg(token); return false; }
        if (nag && current_ && current_ != root_.get()) current_->nag = nag;
    }
    rebuildToNode(mainline_.isEmpty() ? root_.get() : mainline_.last());
    if (loadedResult != GameResult::InProgress) finish(loadedResult, tr("Result from PGN"));
    return true;
}

void Game::clearHistoryKeepPosition() {
    startPos_ = pos_; startFen_ = QString::fromStdString(pos_.fen());
    root_ = std::make_unique<MoveNode>(); current_ = root_.get(); mainline_.clear();
}

} // namespace arena

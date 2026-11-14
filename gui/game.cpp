#include "game.h"

#include <QRegularExpression>
#include <algorithm>

namespace arena {

Game::Game(QObject* parent) : QObject(parent) {
    tick_.setInterval(100);
    connect(&tick_, &QTimer::timeout, this, &Game::tickClock);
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

void Game::setNag(int ply, int nag) {
    if (ply < 0 || ply >= nags_.size()) return;
    nags_[ply] = nag;
    emit positionChanged();
}

void Game::setComment(int ply, const QString& comment) {
    if (ply < 0 || ply >= comments_.size()) return;
    comments_[ply] = comment;
    emit positionChanged();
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
    moves_.clear();
    sans_.clear();
    wClockAfter_.clear();
    bClockAfter_.clear();
    nags_.clear();
    comments_.clear();
    currentPly_ = 0;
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
    if (m.isNull()) return false;
    Position copy = pos_;
    MoveList list;
    list.reserve(256);
    copy.genMoves(list);
    for (Move legal : list) {
        if (legal.from() == m.from() && legal.to() == m.to() && legal.promo() == m.promo()) {
            Position check = copy;
            return check.isLegal(legal);
        }
    }
    return false;
}

QString Game::uciMoveList() const {
    QStringList list;
    list.reserve(moves_.size());
    for (Move m : moves_) list << QString::fromStdString(m.uci());
    return list.join(' ');
}

bool Game::play(Move m) {
    if (finished() || !isAtTip()) return false;
    MoveList candidates;
    candidates.reserve(256);
    pos_.genMoves(candidates);
    Move canonical;
    for (Move legal : candidates) {
        if (legal.from() == m.from() && legal.to() == m.to() &&
            (m.promo() == 0 || legal.promo() == m.promo())) {
            canonical = legal;
            break;
        }
    }
    if (canonical.isNull() || !pos_.isLegal(canonical)) return false;
    m = canonical;
    const QString san = QString::fromStdString(pos_.toSan(m));
    const int movingColor = pos_.stm;
    pos_.makeMove(m);
    moves_.push_back(m);
    sans_.push_back(san);
    nags_.push_back(0);
    comments_.push_back(QString());
    currentPly_ = moves_.size();

    if (tc_.enabled) {
        qint64& ms = movingColor == WHITE ? wMs_ : bMs_;
        ms = std::max<qint64>(0, ms + tc_.incMs);
        emit clockChanged(movingColor, ms);
    }
    wClockAfter_.push_back(wMs_);
    bClockAfter_.push_back(bMs_);

    emit moved(currentPly_, m, san);
    emit positionChanged();
    afterMove();
    return true;
}

bool Game::playUci(const QString& uci) {
    Move m = pos_.parseUci(uci.toStdString());
    return play(m);
}

bool Game::playSan(const QString& san) {
    Move m = pos_.parseSan(san.toStdString());
    return play(m);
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

void Game::rebuildTo(int ply) {
    ply = std::clamp(ply, 0, int(moves_.size()));
    pos_ = startPos_;
    for (int i = 0; i < ply; ++i) pos_.makeMove(moves_[i]);
    currentPly_ = ply;
    if (ply > 0) {
        wMs_ = wClockAfter_[ply - 1];
        bMs_ = bClockAfter_[ply - 1];
    } else {
        wMs_ = tc_.baseMs;
        bMs_ = tc_.baseMs;
    }
    emit clockChanged(WHITE, wMs_);
    emit clockChanged(BLACK, bMs_);
}

void Game::goToPly(int ply) {
    if (finished()) {
        rebuildTo(ply);
        emit positionChanged();
        return;
    }
    stopClock();
    rebuildTo(ply);
    emit positionChanged();
    if (isAtTip() && !finished() && tc_.enabled) startClock(pos_.stm);
}

void Game::undo() {
    if (moves_.isEmpty()) return;
    if (finished()) {
        result_ = GameResult::InProgress;
        endReason_.clear();
        rebuildTo(moves_.size() - 1);
        moves_.pop_back();
        sans_.pop_back();
        wClockAfter_.pop_back();
        bClockAfter_.pop_back();
        nags_.pop_back();
        comments_.pop_back();
        currentPly_ = moves_.size();
        emit positionChanged();
        if (tc_.enabled) startClock(pos_.stm);
        return;
    }
    stopClock();
    moves_.pop_back();
    sans_.pop_back();
    wClockAfter_.pop_back();
    bClockAfter_.pop_back();
    nags_.pop_back();
    comments_.pop_back();
    rebuildTo(moves_.size());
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
    moves_.clear();
    sans_.clear();
    wClockAfter_.clear();
    bClockAfter_.clear();
    nags_.clear();
    comments_.clear();
    currentPly_ = 0;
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
    if (endPly < 0) endPly = int(moves_.size());
    startPly = std::clamp(startPly, 0, int(moves_.size()));
    endPly = std::clamp(endPly, startPly, int(moves_.size()));
    QString out;
    for (int i = startPly; i < endPly; ++i) {
        if (i % 2 == 0) out += QString::number(i / 2 + 1) + ". ";
        out += sans_[i];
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
    const Position startPos = startPos_;
    if (startPos.chess960)
        out += QString("[Variant \"Chess960\"]\n");
    if (startPos.fen() != "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" || startPos.chess960)
        out += QString("[FEN \"%1\"]\n[SetUp \"1\"]\n").arg(startFen_);
    if (result_ != GameResult::InProgress) out += QString("[Termination \"%1\"]\n").arg(endReason_);
    out += QString("[Result \"%1\"]\n\n").arg(resultString());

    QString body;
    int lineLen = 0;
    for (int i = 0; i < moves_.size(); ++i) {
        QString san = sans_[i] + nagString(i < nags_.size() ? nags_[i] : 0);
        QString token;
        if (i % 2 == 0) token = QString::number(i / 2 + 1) + ". " + san;
        else token = san;
        if (i < comments_.size() && !comments_[i].isEmpty()) {
            QString c = comments_[i];
            c.replace('}', ')');
            token += " {" + c + "}";
        }
        if (lineLen + token.size() > 78) { body += '\n'; lineLen = 0; }
        else if (lineLen) { body += ' '; ++lineLen; }
        body += token;
        lineLen += token.size();
    }
    if (!body.isEmpty()) body += ' ';
    body += resultString();
    out += body;
    return out;
}

bool Game::loadPgn(const QString& text, QString* error) {
    GameTags tags;
    QRegularExpression tagRe("\\[([A-Za-z0-9_]+)\\s+\"([^\"]*)\"\\]");
    auto it = tagRe.globalMatch(text);
    QString fen;
    QString variant;
    while (it.hasNext()) {
        auto m = it.next();
        const QString key = m.captured(1), value = m.captured(2);
        if (key == "White") tags.white = value;
        else if (key == "Black") tags.black = value;
        else if (key == "Event") tags.event = value;
        else if (key == "Site") tags.site = value;
        else if (key == "Round") tags.round = value;
        else if (key == "Date") tags.date = value;
        else if (key == "FEN") fen = value;
        else if (key == "Variant") variant = value;
        else if (key == "WhiteElo") tags.whiteElo = value;
        else if (key == "BlackElo") tags.blackElo = value;
    }
    GameResult loadedResult = GameResult::InProgress;
    {
        const QString trimmed = text.trimmed();
        if (trimmed.endsWith("1-0")) loadedResult = GameResult::WhiteWin;
        else if (trimmed.endsWith("0-1")) loadedResult = GameResult::BlackWin;
        else if (trimmed.endsWith("1/2-1/2")) loadedResult = GameResult::Draw;
    }
    int bodyStart = text.lastIndexOf(']');
    QString body = bodyStart >= 0 ? text.mid(bodyStart + 1) : text;
    QStringList pgnComments;
    // Extract { } comments as placeholders so they can be attached to moves.
    {
        QRegularExpression cmtRe(R"(\{([^\}]*)\})");
        QString out; int last = 0;
        auto it = cmtRe.globalMatch(body);
        while (it.hasNext()) {
            auto m = it.next();
            out += body.mid(last, m.capturedStart() - last);
            out += QString(" __CMT%1__ ").arg(pgnComments.size());
            pgnComments << m.captured(1).trimmed();
            last = m.capturedEnd();
        }
        out += body.mid(last);
        body = out;
    }
    // Convert ; line comments to placeholders.
    {
        QRegularExpression lcRe(R"(;([^\n\r]*))");
        QString out; int last = 0;
        auto it = lcRe.globalMatch(body);
        while (it.hasNext()) {
            auto m = it.next();
            out += body.mid(last, m.capturedStart() - last);
            out += QString(" __CMT%1__ ").arg(pgnComments.size());
            pgnComments << m.captured(1).trimmed();
            last = m.capturedEnd();
        }
        out += body.mid(last);
        body = out;
    }
    body.replace(QRegularExpression(R"(\([^)]*\))"), " ");
    body.replace(QRegularExpression(R"(\d+\.(\.\.)?)"), " ");
    body.replace(QRegularExpression(R"((1-0|0-1|1/2-1/2|\*))"), " ");

    QStringList tokens = body.split(QRegularExpression(R"(\s+)"), Qt::SkipEmptyParts);
    if (fen.isEmpty()) fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    newGame(fen, tags);
    if (variant.compare("Chess960", Qt::CaseInsensitive) == 0 ||
        variant.compare("Fischerandom", Qt::CaseInsensitive) == 0) {
        pos_.chess960 = true;
        startPos_.chess960 = true;
    }
    setTimeControl(TimeControl{});
    auto nagFromToken = [](const QString& t) -> int {
        if (t == "$1") return 1; if (t == "$2") return 2; if (t == "$3") return 3;
        if (t == "$4") return 4; if (t == "$5") return 5; if (t == "$6") return 6;
        return 0;
    };
    auto splitNag = [](const QString& t, int& nag) -> QString {
        nag = 0;
        QString s = t;
        if (s.endsWith("!!")) { nag = 3; s.chop(2); }
        else if (s.endsWith("??")) { nag = 4; s.chop(2); }
        else if (s.endsWith("!?")) { nag = 5; s.chop(2); }
        else if (s.endsWith("?!")) { nag = 6; s.chop(2); }
        else if (s.endsWith('!')) { nag = 1; s.chop(1); }
        else if (s.endsWith('?')) { nag = 2; s.chop(1); }
        return s;
    };
    for (const QString& token : tokens) {
        if (token.startsWith("__CMT") && token.endsWith("__")) {
            bool okIdx = false;
            int idx = token.mid(5, token.size() - 7).toInt(&okIdx);
            if (okIdx && idx >= 0 && idx < pgnComments.size() && !moves_.isEmpty()) {
                setComment(moves_.size() - 1, pgnComments[idx]);
            }
            continue;
        }
        if (token.startsWith('$')) {
            int tn = nagFromToken(token);
            if (tn && !moves_.isEmpty()) setNag(moves_.size() - 1, tn);
            continue;
        }
        int nag = 0;
        QString san = splitNag(token, nag);
        if (san.isEmpty()) continue;
        if (!playSan(san)) {
            if (error) *error = tr("Could not parse move \"%1\".").arg(token);
            return false;
        }
        if (nag) setNag(moves_.size() - 1, nag);
    }
    if (loadedResult != GameResult::InProgress) {
        finish(loadedResult, tr("Result from PGN"));
    }
    return true;
}

void Game::clearHistoryKeepPosition() {
    startPos_ = pos_;
    startFen_ = QString::fromStdString(pos_.fen());
    moves_.clear();
    sans_.clear();
    wClockAfter_.clear();
    bClockAfter_.clear();
    nags_.clear();
    comments_.clear();
    currentPly_ = 0;
}

} // namespace arena

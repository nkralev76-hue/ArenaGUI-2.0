#include "piecepainter.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QLinearGradient>
#include <algorithm>

namespace arena {

namespace {
enum { PAWN_ = 1, KNIGHT_ = 2, BISHOP_ = 3, ROOK_ = 4, QUEEN_ = 5, KING_ = 6 };

QPainterPath basePath(qreal w = 46) {
    QPainterPath p;
    p.addRoundedRect(QRectF(50 - w / 2, 78, w, 8), 3.5, 3.5);
    p.addRoundedRect(QRectF(50 - w / 2 - 4, 84, w + 8, 7), 3.0, 3.0);
    return p;
}

QPainterPath classicPath(int t) {
    QPainterPath p;
    switch (t) {
    case PAWN_: {
        p.addEllipse(QPointF(50, 34), 12.0, 12.0);
        QPainterPath body;
        body.moveTo(40, 44);
        body.cubicTo(46, 52, 38, 62, 35, 72);
        body.lineTo(65, 72);
        body.cubicTo(62, 62, 54, 52, 60, 44);
        body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(31, 70, 38, 9), 3.5, 3.5);
        p = p.united(basePath(40));
        break;
    }
    case ROOK_: {
        p.addRoundedRect(QRectF(37, 40, 26, 34), 2, 2);
        p.addRoundedRect(QRectF(34, 34, 32, 8), 2, 2);
        p.addRoundedRect(QRectF(31, 24, 9, 12), 1.5, 1.5);
        p.addRoundedRect(QRectF(45.5, 22, 9, 14), 1.5, 1.5);
        p.addRoundedRect(QRectF(60, 24, 9, 12), 1.5, 1.5);
        p.addRoundedRect(QRectF(29, 20, 42, 6), 2, 2);
        p = p.united(basePath(46));
        break;
    }
    case KNIGHT_: {
        QPainterPath head;
        head.moveTo(33, 76);
        head.lineTo(31, 60);
        head.cubicTo(29, 48, 38, 40, 47, 36);
        head.lineTo(43, 27);
        head.lineTo(52, 31);
        head.cubicTo(60, 24, 70, 29, 69, 43);
        head.lineTo(74, 58);
        head.lineTo(64, 61);
        head.lineTo(57, 50);
        head.cubicTo(55, 61, 58, 68, 61, 76);
        head.closeSubpath();
        p.addPath(head);
        p.addEllipse(QPointF(58, 41), 2.4, 2.4);
        p = p.united(basePath(44));
        break;
    }
    case BISHOP_: {
        p.addEllipse(QPointF(50, 24), 7.5, 7.5);
        QPainterPath body;
        body.moveTo(50, 31);
        body.cubicTo(60, 40, 63, 54, 65, 70);
        body.lineTo(35, 70);
        body.cubicTo(37, 54, 40, 40, 50, 31);
        body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(32, 69, 36, 7), 3, 3);
        p = p.united(basePath(44));
        break;
    }
    case QUEEN_: {
        QPainterPath body;
        body.moveTo(36, 52);
        body.lineTo(34, 34);
        body.lineTo(42, 44);
        body.lineTo(44, 26);
        body.lineTo(50, 40);
        body.lineTo(56, 26);
        body.lineTo(58, 44);
        body.lineTo(66, 34);
        body.lineTo(64, 52);
        body.cubicTo(66, 60, 68, 66, 68, 72);
        body.lineTo(32, 72);
        body.cubicTo(32, 66, 34, 60, 36, 52);
        body.closeSubpath();
        p.addPath(body);
        p.addEllipse(QPointF(33, 31), 4.5, 4.5);
        p.addEllipse(QPointF(44, 22), 4.5, 4.5);
        p.addEllipse(QPointF(56, 22), 4.5, 4.5);
        p.addEllipse(QPointF(67, 31), 4.5, 4.5);
        p.addEllipse(QPointF(50, 36), 3.4, 3.4);
        p.addRoundedRect(QRectF(31, 70, 38, 8), 3, 3);
        p = p.united(basePath(48));
        break;
    }
    case KING_: {
        QPainterPath body;
        body.moveTo(36, 50);
        body.cubicTo(36, 42, 41, 36, 50, 34);
        body.cubicTo(59, 36, 64, 42, 64, 50);
        body.cubicTo(66, 59, 68, 66, 68, 72);
        body.lineTo(32, 72);
        body.cubicTo(32, 66, 34, 59, 36, 50);
        body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(46.5, 15, 7, 19), 2, 2);
        p.addRoundedRect(QRectF(40, 20, 20, 7), 2, 2);
        p.addRoundedRect(QRectF(31, 70, 38, 8), 3, 3);
        p = p.united(basePath(48));
        break;
    }
    default: break;
    }
    return p.simplified();
}

QPainterPath simplePath(int t) {
    QPainterPath p;
    switch (t) {
    case PAWN_: {
        p.addEllipse(QPointF(50, 34), 11, 11);
        QPainterPath body;
        body.moveTo(42, 44); body.lineTo(35, 74); body.lineTo(65, 74); body.lineTo(58, 44); body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(28, 74, 44, 10), 3, 3);
        p.addRoundedRect(QRectF(24, 84, 52, 8), 3, 3);
        break;
    }
    case ROOK_: {
        p.addRoundedRect(QRectF(30, 30, 40, 46), 2, 2);
        p.addRoundedRect(QRectF(26, 20, 10, 12), 1, 1);
        p.addRoundedRect(QRectF(38, 18, 10, 14), 1, 1);
        p.addRoundedRect(QRectF(50, 18, 10, 14), 1, 1);
        p.addRoundedRect(QRectF(62, 20, 10, 12), 1, 1);
        p.addRoundedRect(QRectF(24, 76, 52, 10), 3, 3);
        p.addRoundedRect(QRectF(22, 86, 56, 7), 3, 3);
        break;
    }
    case KNIGHT_: {
        QPainterPath h;
        h.moveTo(28, 86); h.lineTo(28, 78); h.lineTo(34, 60);
        h.lineTo(30, 46); h.lineTo(40, 34); h.lineTo(40, 24);
        h.lineTo(52, 20); h.lineTo(66, 28); h.lineTo(70, 44);
        h.lineTo(62, 52); h.lineTo(54, 44); h.lineTo(58, 60);
        h.lineTo(66, 78); h.lineTo(66, 86); h.closeSubpath();
        p.addPath(h);
        break;
    }
    case BISHOP_: {
        p.addEllipse(QPointF(50, 24), 7, 7);
        QPainterPath body;
        body.moveTo(50, 31); body.lineTo(66, 74); body.lineTo(34, 74); body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(30, 74, 40, 8), 3, 3);
        p.addRoundedRect(QRectF(24, 82, 52, 10), 3, 3);
        QPainterPath cut; cut.addRect(QRectF(48, 20, 4, 16)); p = p.subtracted(cut);
        break;
    }
    case QUEEN_: {
        p.addEllipse(QPointF(30, 30), 5, 5);
        p.addEllipse(QPointF(50, 22), 5, 5);
        p.addEllipse(QPointF(70, 30), 5, 5);
        QPainterPath body;
        body.moveTo(30, 34); body.lineTo(24, 74); body.lineTo(76, 74); body.lineTo(70, 34);
        body.lineTo(50, 46); body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(24, 74, 52, 9), 3, 3);
        p.addRoundedRect(QRectF(22, 83, 56, 9), 3, 3);
        break;
    }
    case KING_: {
        p.addRect(QRectF(47, 12, 6, 22));
        p.addRect(QRectF(40, 18, 20, 6));
        QPainterPath body;
        body.moveTo(34, 38); body.lineTo(28, 74); body.lineTo(72, 74); body.lineTo(66, 38);
        body.quadTo(50, 30, 34, 38); body.closeSubpath();
        p.addPath(body);
        p.addRoundedRect(QRectF(24, 74, 52, 9), 3, 3);
        p.addRoundedRect(QRectF(22, 83, 56, 9), 3, 3);
        break;
    }
    default: break;
    }
    return p.simplified();
}
} // namespace

const QVector<PieceSetInfo>& pieceSets() {
    static const QVector<PieceSetInfo> sets = {
        {QStringLiteral("classic"), QStringLiteral("Класически")},
        {QStringLiteral("flat"), QStringLiteral("Плоски")},
        {QStringLiteral("simple"), QStringLiteral("Опростени")},
        {QStringLiteral("custom"), QStringLiteral("Собствен (папка)")},
    };
    return sets;
}

QString pieceSetNameById(const QString& id) {
    for (const auto& s : pieceSets()) if (s.id == id) return s.name;
    return id;
}

// ------------------------------------------------------ user supplied sets
namespace {
struct PieceIndex {
    QHash<QString, QString> exact;
    QHash<QString, QString> lower;
};

QString normalizedKey(const QString& baseName, bool stripDigits) {
    QString out;
    out.reserve(baseName.size());
    for (const QChar ch : baseName)
        if (ch.isLetterOrNumber()) out.append(ch);
    if (stripDigits)
        while (!out.isEmpty() && out.back().isDigit()) out.chop(1);
    return out;
}

PieceIndex indexFolder(const QString& dir) {
    PieceIndex idx;
    if (dir.isEmpty()) return idx;
    QDir d(dir);
    if (!d.exists()) return idx;
    static const QStringList filters = {"*.png","*.svg","*.jpg","*.jpeg","*.webp","*.bmp",
                                        "*.PNG","*.SVG","*.JPG","*.JPEG","*.WEBP","*.BMP"};
    const QFileInfoList files = d.entryInfoList(filters, QDir::Files);
    for (const QFileInfo& fi : files) {
        const QString path = fi.absoluteFilePath();
        const QString base = fi.completeBaseName();
        const QString keyExact = normalizedKey(base, false);
        const QString core = normalizedKey(base, true);
        for (const QString& k : {keyExact, core}) {
            if (k.isEmpty()) continue;
            if (!idx.exact.contains(k)) idx.exact.insert(k, path);
            const QString kl = k.toLower();
            if (!idx.lower.contains(kl)) idx.lower.insert(kl, path);
        }
    }
    return idx;
}

QString pieceLetter(int t, bool upper) {
    QString l;
    switch (t) {
    case PAWN_: l = QStringLiteral("p"); break;
    case KNIGHT_: l = QStringLiteral("n"); break;
    case BISHOP_: l = QStringLiteral("b"); break;
    case ROOK_: l = QStringLiteral("r"); break;
    case QUEEN_: l = QStringLiteral("q"); break;
    case KING_: l = QStringLiteral("k"); break;
    default: return QString();
    }
    return upper ? l.toUpper() : l;
}

QString pieceWord(int t) {
    switch (t) {
    case PAWN_: return QStringLiteral("pawn");
    case KNIGHT_: return QStringLiteral("knight");
    case BISHOP_: return QStringLiteral("bishop");
    case ROOK_: return QStringLiteral("rook");
    case QUEEN_: return QStringLiteral("queen");
    case KING_: return QStringLiteral("king");
    default: return QString();
    }
}

QStringList nameCandidates(int t, int color) {
    const QString U = pieceLetter(t, true);
    const QString L = pieceLetter(t, false);
    if (U.isEmpty()) return QStringList();
    const bool white = (color == 0);
    QStringList c;
    auto forms = [&c](const QString& prefix, const QString& suffix) {
        c << prefix + suffix << suffix + prefix
          << prefix.left(1).toUpper() + suffix << suffix + prefix.left(1).toUpper();
    };
    const QString W = pieceWord(t);
    if (white) {
        forms(QStringLiteral("w"), U);
        forms(QStringLiteral("w"), L);
        forms(QStringLiteral("white"), U);
        forms(QStringLiteral("light"), U);
        forms(QStringLiteral("white"), W);
        forms(QStringLiteral("light"), W);
        forms(QStringLiteral("w"), W);
        c << QStringLiteral("chess") + L + QStringLiteral("lt")
          << L + QStringLiteral("lt") << U + QStringLiteral("LT");
        c << U;
    } else {
        forms(QStringLiteral("b"), U);
        forms(QStringLiteral("b"), L);
        forms(QStringLiteral("black"), U);
        forms(QStringLiteral("dark"), U);
        forms(QStringLiteral("black"), W);
        forms(QStringLiteral("dark"), W);
        forms(QStringLiteral("b"), W);
        c << QStringLiteral("chess") + L + QStringLiteral("dt")
          << L + QStringLiteral("dt") << U + QStringLiteral("DT");
        c << L;
    }
    return c;
}

QString resolvePieceFile(const PieceIndex& idx, int t, int color) {
    const QStringList cands = nameCandidates(t, color);
    // First pass keeps the case, so "K.png" (white) and "k.png" (black) stay apart.
    for (const QString& key : cands) {
        auto it = idx.exact.constFind(key);
        if (it != idx.exact.constEnd()) return it.value();
    }
    // Case-insensitive pass, but never for the bare letter: a folder holding only
    // one colour must not paint the other side with it.
    for (int i = 0; i + 1 < cands.size(); ++i) {
        auto it = idx.lower.constFind(cands.at(i).toLower());
        if (it != idx.lower.constEnd()) return it.value();
    }
    return QString();
}
} // namespace

namespace {
QString g_customDir;
PieceIndex g_customIndex;
bool g_customLoaded = false;
QHash<int, QString> g_customFiles;
QHash<int, QPixmap> g_customSources;
QHash<QString, QPixmap> g_customPixmaps;

QPixmap loadImageFile(const QString& path) {
    QPixmap pm(path);
    if (pm.isNull()) {
        QIcon ic(path);
        if (!ic.isNull()) pm = ic.pixmap(256, 256);
    }
    return pm;
}

bool customActive() { return g_customLoaded && !g_customDir.isEmpty(); }

QString customFileFor(int t, int color) {
    if (!customActive()) return QString();
    const int key = t * 10 + color;
    auto it = g_customFiles.constFind(key);
    if (it != g_customFiles.constEnd()) return it.value();
    const QString path = resolvePieceFile(g_customIndex, t, color);
    g_customFiles.insert(key, path);
    return path;
}

QPixmap customPieceScaled(int t, int color, int px) {
    if (!customActive()) return QPixmap();
    const int key = t * 10 + color;
    QPixmap src;
    auto it = g_customSources.constFind(key);
    if (it != g_customSources.constEnd()) {
        src = it.value();
    } else {
        const QString path = customFileFor(t, color);
        if (!path.isEmpty()) src = loadImageFile(path);
        g_customSources.insert(key, src);
    }
    if (src.isNull()) return QPixmap();
    const QString ck = QStringLiteral("%1|%2|%3").arg(t).arg(color).arg(px);
    auto itc = g_customPixmaps.constFind(ck);
    if (itc != g_customPixmaps.constEnd()) return itc.value();
    const QPixmap out = src.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (g_customPixmaps.size() > 512) g_customPixmaps.clear();
    g_customPixmaps.insert(ck, out);
    return out;
}
} // namespace

void setCustomPieceSetDir(const QString& dir) {
    g_customDir = dir;
    g_customIndex = indexFolder(dir);
    g_customLoaded = !dir.isEmpty();
    g_customFiles.clear();
    g_customSources.clear();
    g_customPixmaps.clear();
}

QString customPieceSetDir() { return g_customDir; }

int customPieceSetCount(const QString& dir) {
    const PieceIndex idx = indexFolder(dir);
    int found = 0;
    for (int t = PAWN_; t <= KING_; ++t)
        for (int color = 0; color < 2; ++color)
            if (!resolvePieceFile(idx, t, color).isEmpty()) ++found;
    return found;
}

QPainterPath piecePath(int t, const QString& setId) {
    if (setId == QLatin1String("simple")) return simplePath(t);
    return classicPath(t);
}

void drawPiece(QPainter& painter, int t, int color, const QRectF& target, qreal opacity, const QString& setId) {
    if (t <= 0) return;
    if (setId == QLatin1String("custom") && customActive()) {
        const int px = qMax(8, qRound(std::min(target.width(), target.height())));
        const QPixmap img = customPieceScaled(t, color, px);
        if (!img.isNull()) {
            painter.save();
            painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
            painter.setOpacity(opacity);
            const QRectF dst(target.center().x() - img.width() / 2.0,
                             target.center().y() - img.height() / 2.0,
                             img.width(), img.height());
            painter.drawPixmap(dst, img, QRectF(img.rect()));
            painter.restore();
            return;
        }
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(target.topLeft());
    const qreal s = std::min(target.width(), target.height()) / 100.0;
    painter.scale(s, s);
    painter.setOpacity(opacity);

    const QPainterPath path = piecePath(t, setId);
    const bool white = (color == 0);

    painter.save();
    painter.translate(1.6, 2.4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, white ? 60 : 90));
    painter.drawPath(path);
    painter.restore();

    if (setId == QLatin1String("flat")) {
        painter.setBrush(white ? QColor("#f3efe4") : QColor("#2f3440"));
        QPen outline(white ? QColor("#3d372c") : QColor("#e7e3d8"), 3.0);
        outline.setJoinStyle(Qt::RoundJoin);
        painter.setPen(outline);
        painter.drawPath(path);
        painter.save();
        painter.setClipPath(path);
        painter.setPen(QPen(QColor(255, 255, 255, white ? 60 : 25), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
        painter.restore();
    } else if (setId == QLatin1String("simple")) {
        painter.setBrush(white ? QColor("#f6f1e6") : QColor("#3a3f4b"));
        QPen outline(white ? QColor("#2e2a22") : QColor("#f0ece2"), 3.2);
        outline.setJoinStyle(Qt::RoundJoin);
        painter.setPen(outline);
        painter.drawPath(path);
    } else {
        QLinearGradient g(28, 16, 72, 92);
        if (white) {
            g.setColorAt(0.0, QColor("#fffdf7"));
            g.setColorAt(0.45, QColor("#f1ece0"));
            g.setColorAt(0.75, QColor("#d9d2c2"));
            g.setColorAt(1.0, QColor("#bfb7a5"));
        } else {
            g.setColorAt(0.0, QColor("#565a66"));
            g.setColorAt(0.45, QColor("#33363f"));
            g.setColorAt(0.8, QColor("#1b1d23"));
            g.setColorAt(1.0, QColor("#0d0e12"));
        }
        painter.setBrush(g);
        QPen outline(white ? QColor(48, 44, 36, 230) : QColor(240, 238, 232, 150));
        outline.setWidthF(2.4);
        outline.setJoinStyle(Qt::RoundJoin);
        painter.setPen(outline);
        painter.drawPath(path);

        painter.save();
        painter.setClipPath(path);
        QLinearGradient sheen(20, 10, 60, 70);
        sheen.setColorAt(0.0, QColor(255, 255, 255, white ? 150 : 55));
        sheen.setColorAt(0.6, QColor(255, 255, 255, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(sheen);
        painter.drawRect(QRectF(0, 0, 100, 100));
        painter.restore();
    }

    painter.restore();
}

QPixmap piecePixmap(int t, int color, int px, const QString& setId) {
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    drawPiece(p, t, color, QRectF(0, 0, px, px), 1.0, setId);
    return pm;
}

QIcon pieceIcon(int t, int color, const QString& setId) {
    QIcon icon;
    for (int size : {16, 24, 32, 48, 64, 96}) icon.addPixmap(piecePixmap(t, color, size, setId));
    return icon;
}

} // namespace arena

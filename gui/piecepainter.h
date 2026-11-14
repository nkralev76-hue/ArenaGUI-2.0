// Vector piece rendering (no external assets needed).
#pragma once

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QIcon>
#include <QString>
#include <QVector>

namespace arena {

struct PieceSetInfo { QString id; QString name; };
const QVector<PieceSetInfo>& pieceSets();
QString pieceSetNameById(const QString& id);

// User supplied piece sets: point to a folder with PNG/SVG images such as
// wK.png / bQ.svg, white_king.png, Chess_klt45.svg or K.png (white) / k.png.
void setCustomPieceSetDir(const QString& dir);
QString customPieceSetDir();
int customPieceSetCount(const QString& dir); // how many of the 12 pieces resolve

QPainterPath piecePath(int pieceType, const QString& setId = QStringLiteral("classic"));
void drawPiece(QPainter& painter, int pieceType, int color, const QRectF& target, qreal opacity = 1.0, const QString& setId = QStringLiteral("classic"));
QPixmap piecePixmap(int pieceType, int color, int px, const QString& setId = QStringLiteral("classic"));
QIcon pieceIcon(int pieceType, int color, const QString& setId = QStringLiteral("classic"));

} // namespace arena

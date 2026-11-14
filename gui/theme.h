// Board & UI theme palette.
#pragma once

#include <QColor>
#include <QString>
#include <QVector>

namespace arena {

struct BoardTheme {
    QString id;
    QString name;
    QColor light;
    QColor dark;
    QColor lightAlt;
    QColor darkAlt;
    QColor highlight;     // selected / last move
    QColor legalDot;
    QColor check;
    QColor coord;
    QColor arrow;
    QColor border;
    bool woodGrain = false;
};

const QVector<BoardTheme>& boardThemes();
const BoardTheme& boardThemeById(const QString& id);

struct UiPalette {
    QColor window;
    QColor windowAlt;
    QColor panel;
    QColor panelAlt;
    QColor text;
    QColor textDim;
    QColor accent;
    QColor accentAlt;
    QColor border;
    QColor good;
    QColor bad;
};

enum class UiStyleMode { Dark, Midnight, Slate, Daylight, Ocean, Forest, Ember, Amethyst };

const UiPalette& uiPalette(UiStyleMode mode);
QString buildStyleSheet(UiStyleMode mode);
int uiStyleCount();
QString uiStyleName(int index);

} // namespace arena

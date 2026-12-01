#include "theme.h"

namespace arena {

const QVector<BoardTheme>& boardThemes() {
    static const QVector<BoardTheme> themes = {
        {"marble", "Carrara Marble",
         QColor("#e9e3d6"), QColor("#7d8b8f"), QColor("#f6f4ec"), QColor("#6a777b"),
         QColor(255, 196, 64, 110), QColor(60, 200, 160, 190), QColor(232, 60, 60, 200),
         QColor("#cfd6d6"), QColor(255, 190, 60, 200), QColor("#39424a"), false},
        {"walnut", "Walnut & Maple",
         QColor("#e9cf9f"), QColor("#8d5a2b"), QColor("#f4dfb8"), QColor("#7a4a22"),
         QColor(255, 190, 60, 120), QColor(70, 190, 120, 200), QColor(210, 50, 50, 210),
         QColor("#8d5a2b"), QColor(255, 200, 80, 210), QColor("#3b2614"), true},
        {"emerald", "Emerald Hall",
         QColor("#dfe8dd"), QColor("#3f6b4f"), QColor("#eef5ec"), QColor("#355c43"),
         QColor(255, 210, 90, 120), QColor(120, 240, 190, 200), QColor(235, 70, 70, 210),
         QColor("#7f9a86"), QColor(255, 215, 90, 210), QColor("#22392b"), false},
        {"midnight", "Midnight Ink",
         QColor("#5d6b86"), QColor("#2b3247"), QColor("#6a7893"), QColor("#242a3c"),
         QColor(120, 190, 255, 110), QColor(150, 220, 255, 200), QColor(255, 90, 90, 200),
         QColor("#9aa8c4"), QColor(140, 200, 255, 200), QColor("#161a26"), false},
        {"coral", "Coral Reef",
         QColor("#f2ded3"), QColor("#b3574a"), QColor("#fbeade"), QColor("#a04a3e"),
         QColor(255, 220, 120, 130), QColor(120, 240, 210, 200), QColor(240, 80, 80, 210),
         QColor("#e0b3a6"), QColor(255, 225, 130, 210), QColor("#5d2a22"), false},
        {"slate", "Studio Slate",
         QColor("#c9ced6"), QColor("#5c6472"), QColor("#d7dbe2"), QColor("#525a67"),
         QColor(255, 200, 70, 120), QColor(120, 210, 255, 200), QColor(240, 70, 70, 210),
         QColor("#adb5c1"), QColor(255, 205, 80, 210), QColor("#2a2f37"), false},
    };
    return themes;
}

const BoardTheme& boardThemeById(const QString& id) {
    const auto& all = boardThemes();
    for (const auto& t : all) if (t.id == id) return t;
    return all.front();
}

namespace {
const UiPalette darkPalette = {
    QColor("#12151b"), QColor("#171b23"), QColor("#1b2029"), QColor("#222834"),
    QColor("#eef2f7"), QColor("#93a0b2"), QColor("#e0a94a"), QColor("#f2c46a"),
    QColor("#2c333f"), QColor("#4fd1a5"), QColor("#ef6a6a")};

const UiPalette midnightPalette = {
    QColor("#090d18"), QColor("#0f1524"), QColor("#141c30"), QColor("#1b2740"),
    QColor("#e8f0ff"), QColor("#8498c2"), QColor("#4f8cff"), QColor("#7cb0ff"),
    QColor("#22304a"), QColor("#46d9a8"), QColor("#ff6b7a")};

const UiPalette slatePalette = {
    QColor("#17191c"), QColor("#1e2227"), QColor("#262b32"), QColor("#303742"),
    QColor("#f2f4f7"), QColor("#9aa6b5"), QColor("#8fa3b8"), QColor("#b7cadb"),
    QColor("#3a4350"), QColor("#4fd1a5"), QColor("#ef6a6a")};

const UiPalette daylightPalette = {
    QColor("#edf1f6"), QColor("#ffffff"), QColor("#f7f9fc"), QColor("#e6ebf2"),
    QColor("#1c2430"), QColor("#5b6878"), QColor("#2f6fed"), QColor("#5a93ff"),
    QColor("#cfd8e3"), QColor("#1f9d68"), QColor("#d64545")};

const UiPalette oceanPalette = {
    QColor("#071822"), QColor("#0b2230"), QColor("#102c3d"), QColor("#16384d"),
    QColor("#e6f6ff"), QColor("#7fb1c9"), QColor("#20b5c9"), QColor("#5fd8e6"),
    QColor("#1e465c"), QColor("#38d9a9"), QColor("#ff7a7a")};

const UiPalette forestPalette = {
    QColor("#0f1712"), QColor("#152019"), QColor("#1b2a21"), QColor("#23362a"),
    QColor("#edf7f0"), QColor("#8fb3a0"), QColor("#3da66a"), QColor("#66c990"),
    QColor("#2e4636"), QColor("#4fd1a5"), QColor("#ef7a6a")};

const UiPalette emberPalette = {
    QColor("#17110e"), QColor("#201613"), QColor("#2a1c18"), QColor("#352420"),
    QColor("#fff1ea"), QColor("#c8a195"), QColor("#e0703c"), QColor("#ff9b66"),
    QColor("#453029"), QColor("#59d39b"), QColor("#ff6b6b")};

const UiPalette amethystPalette = {
    QColor("#120f19"), QColor("#191524"), QColor("#211c2e"), QColor("#2b2440"),
    QColor("#f3efff"), QColor("#a99bc7"), QColor("#9b6dff"), QColor("#c29cff"),
    QColor("#362d52"), QColor("#4fd1a5"), QColor("#ff6b8a")};
} // namespace

const UiPalette& uiPalette(UiStyleMode mode) {
    switch (mode) {
    case UiStyleMode::Midnight: return midnightPalette;
    case UiStyleMode::Slate: return slatePalette;
    case UiStyleMode::Daylight: return daylightPalette;
    case UiStyleMode::Ocean: return oceanPalette;
    case UiStyleMode::Forest: return forestPalette;
    case UiStyleMode::Ember: return emberPalette;
    case UiStyleMode::Amethyst: return amethystPalette;
    case UiStyleMode::Dark:
    default: return darkPalette;
    }
}

int uiStyleCount() { return 8; }

QString uiStyleName(int index) {
    static const char* names[] = {
        "Graphite", "Midnight", "Slate", "Daylight",
        "Ocean", "Forest", "Ember", "Amethyst"};
    if (index < 0 || index >= 8) index = 0;
    return QString::fromLatin1(names[index]);
}

QString buildStyleSheet(UiStyleMode mode) {
    const UiPalette& p = uiPalette(mode);
    QString qss = QString(R"(
* { outline: none; }
QWidget { background: transparent; color: %1; font-size: 13px; }
QMainWindow, QDialog { background: %2; }
QMenuBar { background: %3; padding: 2px 6px; border-bottom: 1px solid %9; }
QMenuBar::item { padding: 6px 12px; border-radius: 6px; background: transparent; }
QMenuBar::item:selected { background: %5; color: %6; }
QMenu { background: %3; border: 1px solid %9; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 7px 26px 7px 18px; border-radius: 6px; }
QMenu::item:selected { background: %5; color: %6; }
QMenu::separator { height: 1px; background: %9; margin:  horizontal 8px; }
QToolBar { background: %3; border-bottom: 1px solid %9; spacing: 4px; padding: 5px; }
QToolBar::separator { width: 1px; background: %9; margin: 4px 6px; }
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 8px; padding: 5px; }
QToolButton:hover { background: %4; border-color: %9; }
QToolButton:pressed { background: %5; }
QToolButton:checked { background: %5; border-color: %8; }
QDockWidget { titlebar-close-icon: none; font-weight: 600; }
QDockWidget::title { background: %3; padding: 8px 10px; border-bottom: 1px solid %9; letter-spacing: 1px; }
QTabWidget::pane { border: 1px solid %9; border-radius: 10px; background: %4; top: -1px; }
QTabBar::tab { background: transparent; padding: 8px 14px; margin-right: 2px; border-top-left-radius: 8px; border-top-right-radius: 8px; color: %7; }
QTabBar::tab:selected { background: %4; color: %6; border-bottom: 2px solid %8; }
QTabBar::tab:hover:!selected { color: %7; background: %3; }
QPushButton { background: %3; border: 1px solid %9; border-radius: 8px; padding: 7px 16px; }
QPushButton:hover { background: %4; border-color: %8; }
QPushButton:pressed { background: %5; }
QPushButton:disabled { color: %7; }
QPushButton[accent="true"] { background: %8; color: #1a1206; border: 1px solid %8; font-weight: 700; }
QPushButton[accent="true"]:hover { background: %6; }
QPushButton[danger="true"] { background: #b3443f; color: #fff; border: none; font-weight: 600; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
  background: %2; border: 1px solid %9; border-radius: 7px; padding: 5px 8px; selection-background-color: %8; }
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: %8; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView { background: %3; border: 1px solid %9; selection-background-color: %5; }
QListView, QTreeView, QTableView { background: %2; border: 1px solid %9; border-radius: 9px; alternate-background-color: %3; }
QTreeView::item, QTableView::item, QListView::item { padding: 5px; border-radius: 5px; }
QTreeView::item:selected, QTableView::item:selected, QListView::item:selected { background: %5; color: %6; }
QHeaderView::section { background: %3; color: %7; padding: 6px; border: none; border-bottom: 1px solid %9; font-weight: 600; }
QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
QScrollBar::handle:vertical { background: %5; border-radius: 5px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: %8; }
QScrollBar:horizontal { background: transparent; height: 11px; }
QScrollBar::handle:horizontal { background: %5; border-radius: 5px; min-width: 28px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QGroupBox { border: 1px solid %9; border-radius: 10px; margin-top: 14px; padding: 12px 10px 10px 10px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: %7; }
QCheckBox, QRadioButton { spacing: 8px; }
QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid %9; border-radius: 4px; background: %2; }
QCheckBox::indicator:checked { background: %8; border-color: %8; }
QSlider::groove:horizontal { height: 5px; background: %5; border-radius: 3px; }
QSlider::handle:horizontal { width: 15px; height: 15px; margin: -6px 0; border-radius: 8px; background: %6; }
QProgressBar { border: 1px solid %9; border-radius: 7px; text-align: center; background: %2; height: 16px; }
QProgressBar::chunk { background: %8; border-radius: 6px; }
QStatusBar { background: %3; border-top: 1px solid %9; color: %7; }
QSplitter::handle { background: %9; }
QToolTip { background: %3; color: %1; border: 1px solid %8; padding: 5px; border-radius: 6px; }
)");
    qss = qss.arg(p.text.name(), p.window.name(), p.windowAlt.name(), p.panel.name(), p.panelAlt.name(), p.accentAlt.name(), p.textDim.name(), p.accent.name(), p.border.name());
    qss.replace("margin:  horizontal", "margin: 4px 8px");

    // The Fusion style draws spin buttons almost invisibly on the dark
    // palettes, so give them a visible background and an explicit arrow. The
    // arrow colour follows the window lightness (light arrows on dark themes,
    // dark arrows on the light Daylight theme).
    const QString arrowSet = p.window.lightness() < 128
                                 ? QStringLiteral("light")
                                 : QStringLiteral("dark");
    qss += QStringLiteral(R"(
QSpinBox, QDoubleSpinBox { padding-right: 28px; }
QSpinBox::up-button, QDoubleSpinBox::up-button {
  subcontrol-origin: border;
  subcontrol-position: top right;
  width: 18px;
  background: %1;
  border-left: 1px solid %2;
  border-bottom: 1px solid %2;
  border-top-right-radius: 6px;
}
QSpinBox::down-button, QDoubleSpinBox::down-button {
  subcontrol-origin: border;
  subcontrol-position: bottom right;
  width: 18px;
  background: %1;
  border-left: 1px solid %2;
  border-top: 1px solid %2;
  border-bottom-right-radius: 6px;
}
QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover { background: %3; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
  image: url(:/icons/spin-up-%4.svg); width: 9px; height: 5px;
}
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
  image: url(:/icons/spin-down-%4.svg); width: 9px; height: 5px;
}
)")
               .arg(p.panel.name(), p.border.name(), p.panelAlt.name(), arrowSet);
    return qss;
}

} // namespace arena

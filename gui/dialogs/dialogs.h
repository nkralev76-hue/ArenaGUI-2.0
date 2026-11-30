// Application dialogs.
#pragma once

#include "engineregistry.h"
#include "tournament.h"
#include "theme.h"

#include <QDialog>
#include <QStringList>

class QComboBox;
class QCheckBox;
class QSpinBox;
class QLineEdit;
class QListWidget;
class QTableWidget;
class QPlainTextEdit;
class QLabel;

namespace arena {

class EngineManagerDialog : public QDialog {
    Q_OBJECT
public:
    explicit EngineManagerDialog(EngineRegistry* registry, QWidget* parent = nullptr);
    QString selectedId() const;

private:
    void reload();
    void loadIntoForm(int index);
    void saveCurrent();
    void addNew();
    void removeCurrent();
    void browse();
    void testEngine();
    void readEngineOptions();
    void fillOptionRows();
    void fitRowToEditor(int row);
    EngineProfile profileFromForm() const;
    QMap<QString, QVariant> collectOptionValues() const;
    int currentRow() const;

    EngineRegistry* registry_;
    QListWidget* list_;
    QLineEdit* name_;
    QLineEdit* path_;
    QLineEdit* args_;
    QLineEdit* workDir_;
    QSpinBox* hash_;
    QSpinBox* threads_;
    QSpinBox* skill_;
    QCheckBox* ownBook_;
    QCheckBox* ponder_;
    QTableWidget* options_;
    QLabel* optStatus_;
    QVector<UciOption> optionDefs_;
    EngineWorker* optionProbe_ = nullptr;
    EngineWorker* testWorker_ = nullptr;
    QPlainTextEdit* log_;
    QLabel* status_;
    QString currentId_;
};

class ThemeDialog : public QDialog {
    Q_OBJECT
public:
    explicit ThemeDialog(QWidget* parent = nullptr);
    QString boardThemeId() const;
    QString pieceSetId() const;
    QString customPieceSetDir() const;
    int uiStyle() const;
    bool showCoords() const;
    bool showLegal() const;
    bool animate() const;
    bool blindfold() const;
    int pieceScale() const;

    void setBoardThemeId(const QString& id);
    void setPieceSetId(const QString& id);
    void setCustomPieceSetDir(const QString& dir);
    void setUiStyle(int idx);
    void setShowCoords(bool on);
    void setShowLegal(bool on);
    void setAnimate(bool on);
    void setBlindfold(bool on);
    void setPieceScale(int v);

private:
    void browsePieceFolder();
    void updatePieceSetInfo();
    void updatePiecePreview();

    QListWidget* boards_;
    QComboBox* pieceSet_;
    QLabel* pieceSetInfo_;
    QLabel* piecePreview_;
    QString customDir_;
    QComboBox* uiStyle_;
    QCheckBox* coords_;
    QCheckBox* legal_;
    QCheckBox* animate_;
    QCheckBox* blindfold_;
    QSpinBox* scale_;
};

class NewGameDialog : public QDialog {
    Q_OBJECT
public:
    explicit NewGameDialog(EngineRegistry* registry, QWidget* parent = nullptr);
    QString whiteEngineId() const;
    QString blackEngineId() const;
    bool whiteIsHuman() const;
    bool blackIsHuman() const;
    TimeControl timeControl() const;
    QString startFen() const;
    bool isChess960() const;
    int chess960Index() const;

private:
    void syncEnabled();
    QString applyOdds(const QString& fen) const;
    EngineRegistry* registry_;
    QComboBox* whiteKind_;
    QComboBox* blackKind_;
    QComboBox* whiteEngine_;
    QComboBox* blackEngine_;
    QSpinBox* minutes_;
    QSpinBox* increment_;
    QCheckBox* useClock_;
    QComboBox* whiteOdds_;
    QComboBox* blackOdds_;
    QCheckBox* chess960_ = nullptr;
    QSpinBox* chess960Index_ = nullptr;
    QLineEdit* fen_;
};

class TournamentDialog : public QDialog {
    Q_OBJECT
public:
    explicit TournamentDialog(EngineRegistry* registry, QWidget* parent = nullptr,
                             const QString& pgnBookPath = QString(),
                             const QString& pgnBookInfo = QString());
    TournamentConfig config() const;
    QString pgnBookPath() const;
    bool pgnBookCleared() const { return pgnBookCleared_; }

private:
    EngineRegistry* registry_;
    QComboBox* name_;
    QLabel* nameHint_;
    QListWidget* engines_;
    QComboBox* format_;
    QSpinBox* cycles_;
    QCheckBox* swap_;
    QSpinBox* minutes_;
    QSpinBox* increment_;
    QCheckBox* useClock_;
    QSpinBox* resignCp_;
    QSpinBox* resignMoves_;
    QSpinBox* drawCp_;
    QSpinBox* drawMoves_;
    QSpinBox* maxMoves_;
    QCheckBox* book_;
    QSpinBox* bookPlies_;
    QLineEdit* bookFile_;
    QLabel* bookInfo_;
    QLineEdit* pgn_;
    QCheckBox* livePgn_;
    QSpinBox* parallel_;
    bool pgnBookCleared_ = false;
};

class PgnDialog : public QDialog {
    Q_OBJECT
public:
    enum class Mode { Load, Save };
    explicit PgnDialog(Mode mode, QWidget* parent = nullptr);
    QString text() const;
    QString filePath() const { return filePath_; }
    int selectedGameIndex() const { return selectedGameIndex_; } // -1 if not from DB list selection

private:
    Mode mode_;
    QPlainTextEdit* editor_;
    QString filePath_;
    class QListWidget* gamesList_ = nullptr;
    int selectedGameIndex_ = -1;
};

class AboutDialog : public QDialog {
    Q_OBJECT
public:
    explicit AboutDialog(QWidget* parent = nullptr);
};


class EpdTestDialog : public QDialog {
    Q_OBJECT
public:
    explicit EpdTestDialog(EngineRegistry* registry, QWidget* parent = nullptr);
};

} // namespace arena

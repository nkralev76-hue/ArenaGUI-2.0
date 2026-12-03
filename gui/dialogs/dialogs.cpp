#include "dialogs.h"
#include "piecepainter.h"
#include "../pgnbook.h"
#include "../core/chess.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QIcon>
#include <QListView>
#include <QMessageBox>
#include <QPainter>
#include <QSysInfo>
#include <QTimer>
#include <algorithm>
#include <vector>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QSettings>
#include <QFileInfo>
#include <QFormLayout>
#include <QScrollArea>
#include <QProgressBar>
#include <QElapsedTimer>
#include <QRegularExpression>
#include <functional>
#include <memory>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QProcess>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

namespace arena {

namespace {
// Options that already have a dedicated control in the dialog. They are not
// duplicated in the raw UCI table, and the dedicated field is the single source
// of truth when the worker configures the engine.
bool hasDedicatedControl(const QString& name) {
    return name == QLatin1String("Threads") || name == QLatin1String("Hash") ||
           name == QLatin1String("Skill Level") || name == QLatin1String("OwnBook") ||
           name == QLatin1String("Ponder");
}
} // namespace

// ---------------------------------------------------------------- engines
EngineManagerDialog::EngineManagerDialog(EngineRegistry* registry, QWidget* parent)
    : QDialog(parent), registry_(registry) {
    setWindowTitle(tr("Engine Manager"));
    resize(840, 700);

    auto* root = new QHBoxLayout(this);
    auto* left = new QVBoxLayout();
    list_ = new QListWidget(this);
    list_->setMinimumWidth(240);
    auto* addBtn = new QPushButton(tr("Add engine…"), this);
    auto* delBtn = new QPushButton(tr("Remove"), this);
    addBtn->setProperty("accent", true);
    auto* buttonsRow = new QHBoxLayout();
    buttonsRow->addWidget(addBtn);
    buttonsRow->addWidget(delBtn);
    left->addWidget(new QLabel(tr("Installed engines"), this));
    left->addWidget(list_, 1);
    left->addLayout(buttonsRow);
    root->addLayout(left);

    auto* form = new QFormLayout();
    name_ = new QLineEdit(this);
    path_ = new QLineEdit(this);
    auto* browseBtn = new QPushButton(tr("Browse…"), this);
    auto* pathRow = new QHBoxLayout();
    pathRow->addWidget(path_, 1);
    pathRow->addWidget(browseBtn);
    args_ = new QLineEdit(this);
    workDir_ = new QLineEdit(this);
    hash_ = new QSpinBox(this);
    hash_->setRange(1, 4096);
    hash_->setSuffix(" MB");
    threads_ = new QSpinBox(this);
    threads_->setRange(1, 64);
    skill_ = new QSpinBox(this);
    skill_->setRange(0, 20);
    ownBook_ = new QCheckBox(tr("Allow engine's own opening book"), this);
    ponder_ = new QCheckBox(tr("Ponder (think on opponent's time)"), this);
    status_ = new QLabel(this);
    log_ = new QPlainTextEdit(this);
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(400);
    log_->setFont(QFont("Consolas", 9));
    log_->setMinimumHeight(90);

    form->addRow(tr("Name"), name_);
    form->addRow(tr("Executable"), pathRow);
    form->addRow(tr("Arguments"), args_);
    form->addRow(tr("Working directory"), workDir_);
    form->addRow(tr("Hash"), hash_);
    form->addRow(tr("Threads"), threads_);
    form->addRow(tr("Skill level"), skill_);
    form->addRow(QString(), ownBook_);
    form->addRow(QString(), ponder_);

    auto* optBox = new QGroupBox(tr("Engine options (UCI)"), this);
    auto* optLay = new QVBoxLayout(optBox);
    options_ = new QTableWidget(0, 2, optBox);
    options_->setHorizontalHeaderLabels({tr("Option"), tr("Value")});
    options_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    options_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    options_->setColumnWidth(1, 220);
    options_->verticalHeader()->setVisible(false);
    options_->verticalHeader()->setMinimumSectionSize(34);
    options_->verticalHeader()->setDefaultSectionSize(34);
    options_->setShowGrid(false);
    options_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    options_->setMinimumHeight(210);
    auto* optRow = new QHBoxLayout();
    auto* readOptsBtn = new QPushButton(tr("Read from engine"), optBox);
    optStatus_ = new QLabel(tr("Read the engine's option list, then edit the values you need."), optBox);
    optStatus_->setWordWrap(true);
    optStatus_->setStyleSheet("color:#8b99ab;font-size:11px;");
    optRow->addWidget(readOptsBtn);
    optRow->addWidget(optStatus_, 1);
    optLay->addWidget(options_, 1);
    optLay->addLayout(optRow);

    auto* right = new QVBoxLayout();
    right->addLayout(form);
    right->addWidget(optBox, 1);
    auto* saveBtn = new QPushButton(tr("Save changes"), this);
    auto* testBtn = new QPushButton(tr("Test UCI handshake"), this);
    auto* closeBtn = new QPushButton(tr("Close"), this);
    auto* row = new QHBoxLayout();
    row->addWidget(saveBtn);
    row->addWidget(testBtn);
    row->addStretch();
    row->addWidget(closeBtn);
    right->addLayout(row);
    right->addWidget(status_);
    right->addWidget(log_, 1);
    root->addLayout(right, 1);

    connect(addBtn, &QPushButton::clicked, this, &EngineManagerDialog::addNew);
    connect(delBtn, &QPushButton::clicked, this, &EngineManagerDialog::removeCurrent);
    connect(browseBtn, &QPushButton::clicked, this, &EngineManagerDialog::browse);
    connect(saveBtn, &QPushButton::clicked, this, &EngineManagerDialog::saveCurrent);
    connect(testBtn, &QPushButton::clicked, this, &EngineManagerDialog::testEngine);
    connect(readOptsBtn, &QPushButton::clicked, this, &EngineManagerDialog::readEngineOptions);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(list_, &QListWidget::currentRowChanged, this, [this](int row) { loadIntoForm(row); });
    connect(registry_, &EngineRegistry::changed, this, &EngineManagerDialog::reload);

    reload();
    if (list_->count()) list_->setCurrentRow(0);
}

void EngineManagerDialog::reload() {
    const QString keep = currentId_;
    list_->clear();
    for (const auto& e : registry_->engines()) {
        auto* item = new QListWidgetItem(QString("%1\n%2").arg(e.name, e.path), list_);
        item->setData(Qt::UserRole, e.id);
        if (e.id == keep) list_->setCurrentItem(item);
        update();
    }
}

int EngineManagerDialog::currentRow() const { return list_->currentRow(); }

void EngineManagerDialog::loadIntoForm(int row) {
    if (row < 0 || row >= list_->count()) { currentId_.clear(); return; }
    const QString id = list_->item(row)->data(Qt::UserRole).toString();
    EngineProfile* p = registry_->find(id);
    if (!p) return;
    currentId_ = p->id;
    name_->setText(p->name);
    path_->setText(p->path);
    args_->setText(p->args);
    workDir_->setText(p->workingDir);
    hash_->setValue(p->hashMb);
    threads_->setValue(p->threads);
    skill_->setValue(p->skill);
    ownBook_->setChecked(p->ownBook);
    // Older builds exposed Ponder in the UCI table as well. If it was enabled
    // there, carry that over to the checkbox so ponder does not silently turn off.
    bool ponderOn = p->ponder;
    if (p->options.contains("Ponder")) {
        const QVariant v = p->options.value("Ponder");
        ponderOn = ponderOn || v.toBool() ||
                   v.toString().compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
    }
    ponder_->setChecked(ponderOn);
    fillOptionRows();
}

EngineProfile EngineManagerDialog::profileFromForm() const {
    EngineProfile p;
    if (const EngineProfile* saved = registry_->find(currentId_)) p = *saved;
    p.name = name_->text().trimmed();
    p.path = path_->text().trimmed();
    p.args = args_->text();
    p.workingDir = workDir_->text();
    p.hashMb = hash_->value();
    p.threads = threads_->value();
    p.skill = skill_->value();
    p.ownBook = ownBook_->isChecked();
    p.ponder = ponder_->isChecked();
    // Keep the stored UCI values until the user actually reads the option list;
    // otherwise pressing Save (or Test) with an unread table would wipe them.
    if (options_ && options_->rowCount() > 0) p.options = collectOptionValues();
    return p;
}

QMap<QString, QVariant> EngineManagerDialog::collectOptionValues() const {
    QMap<QString, QVariant> out;
    if (!options_) return out;
    for (int row = 0; row < options_->rowCount(); ++row) {
        auto* nameItem = options_->item(row, 0);
        if (!nameItem) continue;
        const QString name = nameItem->text();
        QWidget* w = options_->cellWidget(row, 1);
        if (auto* sp = qobject_cast<QSpinBox*>(w)) {
            out.insert(name, sp->value());
        } else if (auto* cb = qobject_cast<QComboBox*>(w)) {
            const QString v = cb->currentText();
            if (v == "true" || v == "false") out.insert(name, QVariant(v == "true"));
            else if (!v.isEmpty()) out.insert(name, v);
        } else if (auto* le = qobject_cast<QLineEdit*>(w)) {
            if (!le->text().isEmpty()) out.insert(name, le->text());
        }
    }
    return out;
}

void EngineManagerDialog::fillOptionRows() {
    if (!options_) return;
    options_->setRowCount(0);
    const EngineProfile* prof = registry_->find(currentId_);
    const QMap<QString, QVariant> saved = prof ? prof->options : QMap<QString, QVariant>();
    for (const UciOption& opt : optionDefs_) {
        const int row = options_->rowCount();
        options_->insertRow(row);
        auto* nameItem = new QTableWidgetItem(opt.name);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        nameItem->setToolTip(tr("type: %1").arg(opt.type));
        options_->setItem(row, 0, nameItem);

        const QVariant cur = saved.contains(opt.name) ? saved.value(opt.name)
                                                      : QVariant(opt.def);
        if (opt.type == QLatin1String("spin")) {
            auto* sp = new QSpinBox(options_);
            const int hi = opt.max > opt.min ? opt.max : opt.min + 1000000;
            sp->setRange(opt.min, hi);
            sp->setValue(cur.isValid() && !cur.toString().isEmpty() ? cur.toInt() : opt.def.toInt());
            options_->setCellWidget(row, 1, sp);
        } else if (opt.type == QLatin1String("check")) {
            auto* cb = new QComboBox(options_);
            cb->addItems({"true", "false"});
            const QString v = cur.isValid() && !cur.toString().isEmpty() ? cur.toString()
                                                                         : (opt.def.isEmpty() ? "true" : opt.def);
            cb->setCurrentText(v == "false" ? "false" : "true");
            options_->setCellWidget(row, 1, cb);
        } else if (opt.type == QLatin1String("combo")) {
            auto* cb = new QComboBox(options_);
            cb->addItems(opt.vars);
            const QString v = cur.isValid() ? cur.toString() : opt.def;
            if (!v.isEmpty() && !opt.vars.contains(v)) cb->addItem(v);
            if (!v.isEmpty()) cb->setCurrentText(v);
            options_->setCellWidget(row, 1, cb);
        } else {
            auto* le = new QLineEdit(options_);
            le->setText(cur.isValid() ? cur.toString() : opt.def);
            options_->setCellWidget(row, 1, le);
        }
        fitRowToEditor(row);
    }
    // Values saved for options this engine no longer lists stay editable.
    for (auto it = saved.constBegin(); it != saved.constEnd(); ++it) {
        if (hasDedicatedControl(it.key())) continue;
        bool known = false;
        for (const UciOption& o : optionDefs_)
            if (o.name == it.key()) { known = true; break; }
        if (known) continue;
        const int row = options_->rowCount();
        options_->insertRow(row);
        auto* nameItem = new QTableWidgetItem(it.key());
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        options_->setItem(row, 0, nameItem);
        auto* le = new QLineEdit(options_);
        le->setText(it.value().toString());
        options_->setCellWidget(row, 1, le);
        fitRowToEditor(row);
    }
}

// The active theme pads and borders every input widget, so a row must be tall
// enough for the editor placed inside it; otherwise values appear clipped.
void EngineManagerDialog::fitRowToEditor(int row) {
    QWidget* cell = options_->cellWidget(row, 1);
    if (!cell) return;
    const int h = qMax(30, cell->sizeHint().height() + 6);
    options_->setRowHeight(row, h);
    cell->setFixedHeight(h - 4);
}

void EngineManagerDialog::readEngineOptions() {
    const EngineProfile probeProfile = profileFromForm();
    if (probeProfile.path.isEmpty()) {
        optStatus_->setText(tr("Choose an executable first."));
        return;
    }
    if (optionProbe_) { optionProbe_->killProcess(); optionProbe_->deleteLater(); optionProbe_ = nullptr; }
    optStatus_->setText(tr("Reading UCI options…"));
    auto* w = new EngineWorker(probeProfile, this);
    w->setLogging(false);
    optionProbe_ = w;
    connect(w, &EngineWorker::ready, this, [this, w]() {
        // These have dedicated fields above, so they are not duplicated here.
        optionDefs_.clear();
        for (const UciOption& o : w->advertisedOptions()) {
            if (o.isButton() || hasDedicatedControl(o.name)) continue;
            optionDefs_.push_back(o);
        }
        fillOptionRows();
        optStatus_->setText(optionDefs_.isEmpty()
                                ? tr("This engine reports no additional options.")
                                : tr("%1 options read from the engine.").arg(optionDefs_.size()));
        optionProbe_ = nullptr;   // the shutdown notice must not overwrite this status
        w->quitGracefully();
    });
    connect(w, &EngineWorker::engineDied, this, [this, w](const QString& reason) {
        if (optionProbe_ == w) {
            optStatus_->setText(reason);
            optionProbe_ = nullptr;
        }
        w->deleteLater();
    });
    QString err;
    if (!w->start(&err)) {
        optStatus_->setText(err.isEmpty() ? tr("Engine failed to start.") : err);
        w->deleteLater();
        optionProbe_ = nullptr;
    }
}

void EngineManagerDialog::saveCurrent() {
    EngineProfile* p = registry_->find(currentId_);
    if (!p) { addNew(); return; }
    const QString id = p->id;
    EngineProfile edited = profileFromForm();
    edited.id = id;
    registry_->update(edited);
    status_->setText(tr("Saved."));
}

void EngineManagerDialog::addNew() {
    EngineProfile p;
    p.name = tr("New engine");
    p.hashMb = 128;
    p.threads = 1;
    p.skill = 20;
    currentId_ = registry_->add(p);
    reload();
    for (int i = 0; i < list_->count(); ++i) {
        if (list_->item(i)->data(Qt::UserRole).toString() == currentId_) { list_->setCurrentRow(i); break; }
    }
    name_->setFocus();
    name_->selectAll();
}

void EngineManagerDialog::removeCurrent() {
    if (currentId_.isEmpty()) return;
    registry_->remove(currentId_);
    currentId_.clear();
    reload();
    if (list_->count()) list_->setCurrentRow(0);
}

void EngineManagerDialog::browse() {
    const QString file = QFileDialog::getOpenFileName(this, tr("Select engine executable"), path_->text(),
                                                      tr("Executables (*.exe *.bat *.cmd);;All files (*)"));
    if (file.isEmpty()) return;
    path_->setText(file);
    if (name_->text().isEmpty() || name_->text() == tr("New engine"))
        name_->setText(QFileInfo(file).completeBaseName());
}

void EngineManagerDialog::testEngine() {
    log_->clear();
    const QString path = path_->text().trimmed();
    if (path.isEmpty()) { status_->setText(tr("Choose an executable first.")); return; }
    if (testWorker_) { testWorker_->killProcess(); testWorker_->deleteLater(); testWorker_ = nullptr; }
    const EngineProfile profile = profileFromForm();
    status_->setText(tr("Testing…"));
    log_->appendPlainText(tr("--- UCI handshake: --> = sent by ArenaGUI, <-- = engine reply"));
    log_->appendPlainText(tr("--- \"default ...\" is the engine's factory default, not your setting"));
    auto* w = new EngineWorker(profile, this);
    w->setLogging(true);
    testWorker_ = w;
    connect(w, &EngineWorker::logLine, this, [this](const QString& text, bool) { log_->appendPlainText(text); });
    connect(w, &EngineWorker::ready, this, [this, w, profile]() {
        const int opts = w->advertisedOptions().size();
        QStringList sent;
        if (profile.hashMb > 0) sent << QStringLiteral("Hash %1 MB").arg(profile.hashMb);
        if (profile.threads > 0) sent << QStringLiteral("Threads %1").arg(profile.threads);
        if (profile.skill < 20) sent << QStringLiteral("Skill %1").arg(profile.skill);
        sent << tr("Ponder %1").arg(profile.ponder ? tr("on") : tr("off"));
        if (!profile.ownBook) sent << tr("OwnBook off");
        log_->appendPlainText(tr("--- handshake OK: %1 UCI options; ArenaGUI values: %2 ---")
                                  .arg(opts).arg(sent.join(", ")));
        status_->setText(tr("Handshake OK — %1 options. ArenaGUI sends: %2.")
                             .arg(opts).arg(sent.join(", ")));
        if (testWorker_ == w) testWorker_ = nullptr;
        w->quitGracefully();
        w->deleteLater();
    });
    connect(w, &EngineWorker::engineDied, this, [this, w](const QString& reason) {
        if (testWorker_ == w) testWorker_ = nullptr;
        status_->setText(reason);
        log_->appendPlainText(tr("--- %1 ---").arg(reason));
        w->deleteLater();
    });
    QString err;
    if (!w->start(&err)) {
        status_->setText(err.isEmpty() ? tr("Engine failed to start.") : err);
        log_->appendPlainText(tr("--- %1 ---").arg(status_->text()));
        if (testWorker_ == w) testWorker_ = nullptr;
        w->deleteLater();
    }
}

QString EngineManagerDialog::selectedId() const { return currentId_; }

// ---------------------------------------------------------------- theme
ThemeDialog::ThemeDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Appearance"));
    resize(560, 520);
    auto* root = new QVBoxLayout(this);

    auto* tabs = new QTabWidget(this);
    auto* boardPage = new QWidget(this);
    auto* boardLay = new QVBoxLayout(boardPage);
    boards_ = new QListWidget(boardPage);
    boards_->setViewMode(QListView::IconMode);
    boards_->setIconSize(QSize(112, 112));
    boards_->setGridSize(QSize(128, 140));
    boards_->setResizeMode(QListView::Adjust);
    boards_->setMovement(QListView::Static);
    boards_->setSpacing(6);
    for (const auto& t : boardThemes()) {
        QPixmap preview(112, 112);
        preview.fill(Qt::transparent);
        QPainter p(&preview);
        p.setRenderHint(QPainter::Antialiasing, true);
        for (int r = 0; r < 8; ++r)
            for (int f = 0; f < 8; ++f) {
                p.fillRect(QRect(f * 14, r * 14, 14, 14), ((r + f) & 1) ? t.light : t.dark);
            }
        p.end();
        auto* item = new QListWidgetItem(QIcon(preview), t.name, boards_);
        item->setData(Qt::UserRole, t.id);
        item->setTextAlignment(Qt::AlignHCenter);
    }
    boardLay->addWidget(boards_);
    tabs->addTab(boardPage, tr("Board"));

    auto* uiPage = new QWidget(this);
    auto* uiForm = new QFormLayout(uiPage);
    uiStyle_ = new QComboBox(uiPage);
    {
        QStringList names;
        for (int i = 0; i < uiStyleCount(); ++i) names << tr(uiStyleName(i).toUtf8().constData());
        uiStyle_->addItems(names);
    }
    pieceSet_ = new QComboBox(uiPage);
    for (const auto& ps : pieceSets()) {
        pieceSet_->addItem(ps.name, ps.id);
    }
    coords_ = new QCheckBox(tr("Show coordinates"), uiPage);
    legal_ = new QCheckBox(tr("Show legal move dots"), uiPage);
    animate_ = new QCheckBox(tr("Animate moves"), uiPage);
    blindfold_ = new QCheckBox(tr("Blindfold mode (hide pieces)"), uiPage);
    scale_ = new QSpinBox(uiPage);
    scale_->setRange(60, 115);
    scale_->setSuffix(" %");
    coords_->setChecked(true);
    legal_->setChecked(true);
    animate_->setChecked(true);
    blindfold_->setChecked(false);
    scale_->setValue(100);
    auto* piecesRow = new QWidget(uiPage);
    auto* piecesLay = new QHBoxLayout(piecesRow);
    piecesLay->setContentsMargins(0, 0, 0, 0);
    piecesLay->addWidget(pieceSet_, 1);
    auto* browsePieces = new QPushButton(tr("Folder…"), piecesRow);
    browsePieces->setToolTip(tr("Load your own piece images (PNG/SVG) from a folder"));
    piecesLay->addWidget(browsePieces);
    pieceSetInfo_ = new QLabel(uiPage);
    pieceSetInfo_->setWordWrap(true);
    pieceSetInfo_->setEnabled(false);
    piecePreview_ = new QLabel(uiPage);
    piecePreview_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    piecePreview_->setMinimumHeight(96);
    connect(browsePieces, &QPushButton::clicked, this, &ThemeDialog::browsePieceFolder);
    connect(pieceSet_, &QComboBox::currentIndexChanged, this, [this](int) {
        updatePiecePreview();
        updatePieceSetInfo();
    });
    uiForm->addRow(tr("UI style"), uiStyle_);
    uiForm->addRow(tr("Pieces"), piecesRow);
    uiForm->addRow(QString(), piecePreview_);
    uiForm->addRow(QString(), pieceSetInfo_);
    uiForm->addRow(QString(), coords_);
    uiForm->addRow(QString(), legal_);
    uiForm->addRow(QString(), animate_);
    uiForm->addRow(QString(), blindfold_);
    uiForm->addRow(tr("Piece size"), scale_);
    tabs->addTab(uiPage, tr("Interface"));
    root->addWidget(tabs, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);
    if (boards_->count()) boards_->setCurrentRow(0);
    updatePiecePreview();
}

QString ThemeDialog::boardThemeId() const {
    auto* item = boards_->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QStringLiteral("marble");
}

QString ThemeDialog::pieceSetId() const {
    return pieceSet_ ? pieceSet_->currentData().toString() : QStringLiteral("classic");
}

int ThemeDialog::uiStyle() const { return uiStyle_->currentIndex(); }
bool ThemeDialog::showCoords() const { return coords_->isChecked(); }
bool ThemeDialog::showLegal() const { return legal_->isChecked(); }
bool ThemeDialog::animate() const { return animate_->isChecked(); }
int ThemeDialog::pieceScale() const { return scale_->value(); }

void ThemeDialog::setBoardThemeId(const QString& id) {
    for (int i = 0; i < boards_->count(); ++i) {
        if (boards_->item(i)->data(Qt::UserRole).toString() == id) { boards_->setCurrentRow(i); break; }
    }
}
void ThemeDialog::setPieceSetId(const QString& id) {
    if (!pieceSet_) return;
    int idx = pieceSet_->findData(id);
    if (idx >= 0) pieceSet_->setCurrentIndex(idx);
    updatePiecePreview();
}
void ThemeDialog::updatePiecePreview() {
    if (!piecePreview_) return;
    const QString id = pieceSetId();
    const qreal dpr = devicePixelRatioF();
    const int cell = 44;
    const int w = cell * 6;
    const int h = cell * 2;
    QPixmap pm(QSize(qRound(w * dpr), qRound(h * dpr)));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    for (int c = 0; c < 2; ++c) {
        for (int i = 0; i < 6; ++i) {
            const QRectF r(i * cell + 2, c * cell + 2, cell - 4, cell - 4);
            drawPiece(p, i + 1, c, r, 1.0, id);
        }
    }
    p.end();
    piecePreview_->setPixmap(pm);
}

QString ThemeDialog::customPieceSetDir() const { return customDir_; }

void ThemeDialog::setCustomPieceSetDir(const QString& dir) {
    customDir_ = dir;
    updatePiecePreview();
    updatePieceSetInfo();
}

void ThemeDialog::updatePieceSetInfo() {
    if (!pieceSetInfo_) return;
    if (pieceSetId() != QLatin1String("custom")) {
        pieceSetInfo_->clear();
        pieceSetInfo_->setVisible(false);
        return;
    }
    pieceSetInfo_->setVisible(true);
    if (customDir_.isEmpty()) {
        pieceSetInfo_->setText(tr("Choose a folder with your piece images."));
        return;
    }
    const int found = arena::customPieceSetCount(customDir_);
    pieceSetInfo_->setText(tr("%1 of 12 pieces found: %2")
                               .arg(found)
                               .arg(QDir::toNativeSeparators(customDir_)));
}

void ThemeDialog::browsePieceFolder() {
    const QString start = customDir_.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
        : customDir_;
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Choose piece folder"), start);
    if (dir.isEmpty()) return;
    const int found = arena::customPieceSetCount(dir);
    if (found == 0) {
        QMessageBox::warning(this, tr("Piece folder"),
            tr("No piece images were found in that folder.\n\n"
               "Expected names such as wK.png / bK.png, white_king.png, "
               "Chess_klt45.svg, or K.png for white and k.png for black."));
        return;
    }
    customDir_ = dir;
    arena::setCustomPieceSetDir(customDir_);
    int idx = pieceSet_->findData(QStringLiteral("custom"));
    if (idx >= 0) pieceSet_->setCurrentIndex(idx);
    updatePiecePreview();
    updatePieceSetInfo();
    if (found < 12)
        QMessageBox::information(this, tr("Piece folder"),
            tr("Found %1 of 12 pieces. Pieces that were not found keep the classic look.").arg(found));
}

void ThemeDialog::setUiStyle(int idx) { if (uiStyle_) { const int m = std::max(0, uiStyle_->count() - 1); uiStyle_->setCurrentIndex(idx < 0 ? 0 : (idx > m ? m : idx)); } }
void ThemeDialog::setShowCoords(bool on) { if (coords_) coords_->setChecked(on); }
void ThemeDialog::setShowLegal(bool on) { if (legal_) legal_->setChecked(on); }
void ThemeDialog::setAnimate(bool on) { if (animate_) animate_->setChecked(on); }
void ThemeDialog::setBlindfold(bool on) { if (blindfold_) blindfold_->setChecked(on); }
void ThemeDialog::setPieceScale(int v) { if (scale_) scale_->setValue(v); }
bool ThemeDialog::blindfold() const { return blindfold_ && blindfold_->isChecked(); }

// ---------------------------------------------------------------- new game
NewGameDialog::NewGameDialog(EngineRegistry* registry, QWidget* parent)
    : QDialog(parent), registry_(registry) {
    setWindowTitle(tr("New Game"));
    resize(470, 480);
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    whiteKind_ = new QComboBox(this);
    blackKind_ = new QComboBox(this);
    whiteKind_->addItems({tr("Human"), tr("Engine")});
    blackKind_->addItems({tr("Human"), tr("Engine")});
    whiteEngine_ = new QComboBox(this);
    blackEngine_ = new QComboBox(this);
    for (const auto& e : registry_->engines()) {
        whiteEngine_->addItem(e.name, e.id);
        blackEngine_->addItem(e.name, e.id);
    }
    if (blackEngine_->count() > 0) blackEngine_->setCurrentIndex(0);

    form->addRow(tr("White"), whiteKind_);
    form->addRow(QString(), whiteEngine_);
    form->addRow(tr("Black"), blackKind_);
    form->addRow(QString(), blackEngine_);

    useClock_ = new QCheckBox(tr("Use chess clock"), this);
    useClock_->setChecked(true);
    minutes_ = new QSpinBox(this);
    minutes_->setRange(1, 180);
    minutes_->setValue(5);
    minutes_->setSuffix(tr(" min"));
    increment_ = new QSpinBox(this);
    increment_->setRange(0, 60);
    increment_->setValue(3);
    increment_->setSuffix(tr(" s"));
    form->addRow(QString(), useClock_);
    form->addRow(tr("Base time"), minutes_);
    form->addRow(tr("Increment"), increment_);

    whiteOdds_ = new QComboBox(this);
    blackOdds_ = new QComboBox(this);
    for (QComboBox* box : {whiteOdds_, blackOdds_}) {
        box->addItem(tr("No odds"), 0);
        box->addItem(tr("Without a pawn"), PAWN);
        box->addItem(tr("Without a knight"), KNIGHT);
        box->addItem(tr("Without a bishop"), BISHOP);
        box->addItem(tr("Without a rook"), ROOK);
        box->addItem(tr("Without the queen"), QUEEN);
    }
    form->addRow(tr("White odds"), whiteOdds_);
    form->addRow(tr("Black odds"), blackOdds_);

    chess960_ = new QCheckBox(tr("Chess960 (Fischer Random)"), this);
    chess960Index_ = new QSpinBox(this);
    chess960Index_->setRange(0, 959);
    chess960Index_->setValue(518);
    chess960Index_->setEnabled(false);
    auto* rnd960 = new QPushButton(tr("Random"), this);
    rnd960->setEnabled(false);
    auto* row960 = new QHBoxLayout();
    row960->addWidget(chess960Index_);
    row960->addWidget(rnd960);
    form->addRow(chess960_, row960);
    connect(chess960_, &QCheckBox::toggled, this, [this, rnd960](bool on) {
        chess960Index_->setEnabled(on);
        rnd960->setEnabled(on);
        fen_->setEnabled(!on);
        whiteOdds_->setEnabled(!on);
        blackOdds_->setEnabled(!on);
    });
    connect(rnd960, &QPushButton::clicked, this, [this]() {
        chess960Index_->setValue(int(QRandomGenerator::global()->bounded(960)));
    });

    fen_ = new QLineEdit(this);
    fen_->setPlaceholderText(tr("Leave empty for the standard start position"));
    form->addRow(tr("Start FEN"), fen_);
    root->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Start game"));
    buttons->button(QDialogButtonBox::Ok)->setProperty("accent", true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);

    blackKind_->setCurrentIndex(1);
    connect(whiteKind_, &QComboBox::currentIndexChanged, this, &NewGameDialog::syncEnabled);
    connect(blackKind_, &QComboBox::currentIndexChanged, this, &NewGameDialog::syncEnabled);
    syncEnabled();
}

void NewGameDialog::syncEnabled() {
    whiteEngine_->setEnabled(whiteKind_->currentIndex() == 1);
    blackEngine_->setEnabled(blackKind_->currentIndex() == 1);
    const bool anyEngine = whiteKind_->currentIndex() == 1 || blackKind_->currentIndex() == 1;
    useClock_->setEnabled(anyEngine);
    minutes_->setEnabled(anyEngine && useClock_->isChecked());
    increment_->setEnabled(anyEngine && useClock_->isChecked());
    const bool c960 = chess960_ && chess960_->isChecked();
    if (fen_) fen_->setEnabled(!c960);
    if (whiteOdds_) whiteOdds_->setEnabled(!c960);
    if (blackOdds_) blackOdds_->setEnabled(!c960);
}

QString NewGameDialog::whiteEngineId() const { return whiteEngine_->currentData().toString(); }
QString NewGameDialog::blackEngineId() const { return blackEngine_->currentData().toString(); }
bool NewGameDialog::whiteIsHuman() const { return whiteKind_->currentIndex() == 0; }
bool NewGameDialog::blackIsHuman() const { return blackKind_->currentIndex() == 0; }

TimeControl NewGameDialog::timeControl() const {
    TimeControl tc;
    tc.enabled = useClock_->isChecked() && useClock_->isEnabled();
    tc.baseMs = qint64(minutes_->value()) * 60000;
    tc.incMs = qint64(increment_->value()) * 1000;
    return tc;
}

QString NewGameDialog::startFen() const { if (isChess960()) return QString(); return applyOdds(fen_->text().trimmed()); }
bool NewGameDialog::isChess960() const { return chess960_ && chess960_->isChecked(); }
int NewGameDialog::chess960Index() const { return chess960Index_ ? chess960Index_->value() : 518; }

namespace {
// Material odds, as in Arena: the chosen side starts without one piece.
bool removeFirstPiece(arena::Position& pos, int color, int type) {
    for (int r = 0; r < 8; ++r) {
        for (int f = 0; f < 8; ++f) {
            const int sq = arena::makeSquare(f, r);
            const int p = pos.board[sq];
            if (!p || arena::colorOf(p) != color || arena::typeOf(p) != type) continue;
            pos.board[sq] = 0;
            if (type == arena::ROOK) {   // a rook that never moved cannot be removed from the FEN for free
                if (sq == arena::parseSquare("a1")) pos.castling &= ~arena::CR_WQ;
                else if (sq == arena::parseSquare("h1")) pos.castling &= ~arena::CR_WK;
                else if (sq == arena::parseSquare("a8")) pos.castling &= ~arena::CR_BQ;
                else if (sq == arena::parseSquare("h8")) pos.castling &= ~arena::CR_BK;
            }
            pos.hash = pos.computeHash();
            return true;
        }
    }
    return false;
}
} // namespace

QString NewGameDialog::applyOdds(const QString& fen) const {
    const int whiteType = whiteOdds_->currentData().toInt();
    const int blackType = blackOdds_->currentData().toInt();
    if (whiteType == arena::NO_TYPE && blackType == arena::NO_TYPE) return fen;

    arena::Position pos;
    if (fen.isEmpty()) pos.setStartPos();
    else if (!pos.setFen(fen.toStdString())) return fen;   // let the FEN check report it

    bool changed = false;
    if (whiteType != arena::NO_TYPE) changed |= removeFirstPiece(pos, arena::WHITE, whiteType);
    if (blackType != arena::NO_TYPE) changed |= removeFirstPiece(pos, arena::BLACK, blackType);
    if (!changed) return fen;
    return QString::fromStdString(pos.fen());
}

// ---------------------------------------------------------------- tournament
TournamentDialog::TournamentDialog(EngineRegistry* registry, QWidget* parent,
                                   const QString& pgnBookPath, const QString& pgnBookInfo)
    : QDialog(parent), registry_(registry) {
    setWindowTitle(tr("Tournament"));
    resize(720, 720);
    auto* root = new QVBoxLayout(this);

    auto* nameBox = new QGroupBox(tr("Tournament"), this);
    auto* nameLay = new QVBoxLayout(nameBox);
    name_ = new QComboBox(nameBox);
    name_->setEditable(true);
    name_->setInsertPolicy(QComboBox::NoInsert);
    name_->setPlaceholderText(tr("Tournament name (used for the PGN and the saved state)"));
    nameHint_ = new QLabel(nameBox);
    nameHint_->setWordWrap(true);
    nameHint_->setStyleSheet("color:#8b99ab;font-size:11px;");
    nameLay->addWidget(name_);
    nameLay->addWidget(nameHint_);
    root->addWidget(nameBox);

    auto* enginesBox = new QGroupBox(tr("Participants"), this);
    auto* engLay = new QVBoxLayout(enginesBox);
    engines_ = new QListWidget(enginesBox);
    for (const auto& e : registry_->engines()) {
        auto* item = new QListWidgetItem(e.name, engines_);
        item->setData(Qt::UserRole, e.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    engLay->addWidget(engines_);
    auto* hint = new QLabel(tr("Tick at least two engines. The ArenaEngine is built in and strong; add weaker engines for a fair match."), enginesBox);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#8b99ab;font-size:11px;");
    engLay->addWidget(hint);
    root->addWidget(enginesBox, 1);

    auto* settings = new QGroupBox(tr("Format & conditions"), this);
    auto* form = new QFormLayout(settings);
    format_ = new QComboBox(settings);
    format_->addItems({tr("Round robin"), tr("Gauntlet (first engine vs all)")});
    cycles_ = new QSpinBox(settings);
    cycles_->setRange(1, 200);
    cycles_->setValue(2);
    swap_ = new QCheckBox(tr("Play both colours"), settings);
    swap_->setChecked(true);
    minutes_ = new QSpinBox(settings);
    minutes_->setRange(1, 180);
    minutes_->setValue(3);
    minutes_->setSuffix(tr(" min"));
    increment_ = new QSpinBox(settings);
    increment_->setRange(0, 60);
    increment_->setValue(2);
    increment_->setSuffix(tr(" s"));
    useClock_ = new QCheckBox(tr("Engine clock"), settings);
    useClock_->setChecked(true);
    resignCp_ = new QSpinBox(settings);
    resignCp_->setRange(100, 5000);
    resignCp_->setValue(600);
    resignCp_->setSuffix(tr(" cp"));
    resignMoves_ = new QSpinBox(settings);
    resignMoves_->setRange(2, 40);
    resignMoves_->setValue(5);
    resignMoves_->setSuffix(tr(" moves"));
    drawCp_ = new QSpinBox(settings);
    drawCp_->setRange(0, 200);
    drawCp_->setValue(10);
    drawCp_->setSuffix(tr(" cp"));
    drawMoves_ = new QSpinBox(settings);
    drawMoves_->setRange(2, 100);
    drawMoves_->setValue(8);
    drawMoves_->setSuffix(tr(" moves"));
    maxMoves_ = new QSpinBox(settings);
    maxMoves_->setRange(40, 1000);
    maxMoves_->setValue(250);
    maxMoves_->setSuffix(tr(" plies"));
    book_ = new QCheckBox(tr("Use opening book for variety"), settings);
    book_->setChecked(true);
    bookPlies_ = new QSpinBox(settings);
    bookPlies_->setRange(0, 36);
    bookPlies_->setValue(8);
    bookPlies_->setSuffix(tr(" plies"));
    bookPlies_->setToolTip(tr("How many half-moves to play from the book at the start of each game (36 = 18 full moves). Uses the loaded PGN book if available, otherwise the built-in book."));
    connect(book_, &QCheckBox::toggled, bookPlies_, &QSpinBox::setEnabled);

    bookFile_ = new QLineEdit(settings);
    bookFile_->setReadOnly(true);
    bookFile_->setPlaceholderText(tr("No PGN opening book loaded"));
    bookFile_->setText(pgnBookPath);
    auto* bookBrowse = new QPushButton(tr("…"), settings);
    auto* bookClear = new QPushButton(tr("Clear"), settings);
    auto* bookRow = new QHBoxLayout();
    bookRow->addWidget(bookFile_, 1);
    bookRow->addWidget(bookBrowse);
    bookRow->addWidget(bookClear);
    bookInfo_ = new QLabel(pgnBookInfo.isEmpty() ? tr("Uses the global PGN book from the Engine menu if set.") : pgnBookInfo, settings);
    bookInfo_->setWordWrap(true);
    bookInfo_->setStyleSheet("color:#8b99ab;font-size:11px;");

    pgn_ = new QLineEdit(settings);
    pgn_->setPlaceholderText(tr("Optional PGN file for all games"));
    auto* pgnBtn = new QPushButton(tr("…"), settings);
    auto* pgnRow = new QHBoxLayout();
    pgnRow->addWidget(pgn_, 1);
    pgnRow->addWidget(pgnBtn);

    livePgn_ = new QCheckBox(tr("Write live PGN for broadcast"), settings);
    livePgn_->setChecked(true);
    livePgn_->setToolTip(tr("Rewrites <name>-live.pgn after every move. Another chess program "
                            "or a broadcast tool can follow the current game from it."));
    parallel_ = new QSpinBox(settings);
    parallel_->setRange(1, 32);
    parallel_->setValue(1);
    parallel_->setSuffix(tr(" games"));
    parallel_->setToolTip(tr("How many tournament games run at the same time. Each game uses "
                             "two engine processes, so more parallel games need more CPU."));

    form->addRow(tr("Format"), format_);
    form->addRow(tr("Cycles"), cycles_);
    form->addRow(QString(), swap_);
    form->addRow(QString(), useClock_);
    form->addRow(tr("Base time"), minutes_);
    form->addRow(tr("Increment"), increment_);
    form->addRow(tr("Resign if |eval| ≥"), resignCp_);
    form->addRow(tr("Resign for consecutive"), resignMoves_);
    form->addRow(tr("Draw if |eval| ≤"), drawCp_);
    form->addRow(tr("Draw for consecutive"), drawMoves_);
    form->addRow(tr("Adjudicate draw after"), maxMoves_);
    form->addRow(QString(), book_);
    form->addRow(tr("Book depth"), bookPlies_);
    form->addRow(tr("PGN opening book"), bookRow);
    form->addRow(QString(), bookInfo_);
    form->addRow(tr("PGN output"), pgnRow);
    form->addRow(QString(), livePgn_);
    form->addRow(tr("Play in parallel"), parallel_);

    auto* summary = new QLabel(settings);
    summary->setWordWrap(true);
    summary->setStyleSheet("color:#cfe3ff; font-size:12px; padding:6px; background:#1e2a38; border:1px solid #334;");
    form->addRow(tr("Summary"), summary);

    auto updateSummary = [this, summary]() {
        const int n = [&]() { int c=0; for(int i=0;i<engines_->count();++i) if(engines_->item(i)->checkState()==Qt::Checked) ++c; return c; }();
        QString fmt = format_->currentIndex()==0 ? tr("Round robin") : tr("Gauntlet");
        QString tc = useClock_->isChecked() ? tr("%1 min + %2 s").arg(minutes_->value()).arg(increment_->value()) : tr("no clock");
        QString book = book_->isChecked() ? tr("book %1 plies").arg(bookPlies_->value()) : tr("no book");
        summary->setText(tr("Engines: %1 · %2, %3 cycle(s), %4 · %5 · resign %6cp/%7m · draw %8cp/%9m/%10 plies · %11 · %12 · %13")
            .arg(n).arg(fmt).arg(cycles_->value())
            .arg(swap_->isChecked()?tr("swap colors"):tr("no swap"))
            .arg(tc)
            .arg(resignCp_->value()).arg(resignMoves_->value())
            .arg(drawCp_->value()).arg(drawMoves_->value()).arg(maxMoves_->value())
            .arg(book)
            .arg(livePgn_->isChecked() ? tr("live PGN") : tr("no live PGN"))
            .arg(parallel_->value() > 1 ? tr("%1 parallel games").arg(parallel_->value())
                                        : tr("one game at a time")));
    };
    connect(format_, qOverload<int>(&QComboBox::currentIndexChanged), this, [updateSummary](int){ updateSummary(); });
    connect(cycles_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(swap_, &QCheckBox::toggled, this, [updateSummary](bool){ updateSummary(); });
    connect(useClock_, &QCheckBox::toggled, this, [updateSummary](bool){ updateSummary(); });
    connect(minutes_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(increment_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(resignCp_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(resignMoves_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(drawCp_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(drawMoves_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(maxMoves_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(book_, &QCheckBox::toggled, this, [updateSummary](bool){ updateSummary(); });
    connect(bookPlies_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(livePgn_, &QCheckBox::toggled, this, [updateSummary](bool){ updateSummary(); });
    connect(parallel_, qOverload<int>(&QSpinBox::valueChanged), this, [updateSummary](int){ updateSummary(); });
    connect(engines_, &QListWidget::itemChanged, this, [updateSummary](QListWidgetItem*){ updateSummary(); });

    // Load last tournament settings
    {
        QSettings ts("ArenaGUI", "ArenaGUI");
        format_->setCurrentIndex(ts.value("tournament/format", format_->currentIndex()).toInt());
        cycles_->setValue(ts.value("tournament/cycles", cycles_->value()).toInt());
        swap_->setChecked(ts.value("tournament/swapColors", swap_->isChecked()).toBool());
        useClock_->setChecked(ts.value("tournament/useClock", useClock_->isChecked()).toBool());
        minutes_->setValue(ts.value("tournament/minutes", minutes_->value()).toInt());
        increment_->setValue(ts.value("tournament/increment", increment_->value()).toInt());
        resignCp_->setValue(ts.value("tournament/resignCp", resignCp_->value()).toInt());
        resignMoves_->setValue(ts.value("tournament/resignMoves", resignMoves_->value()).toInt());
        drawCp_->setValue(ts.value("tournament/drawCp", drawCp_->value()).toInt());
        drawMoves_->setValue(ts.value("tournament/drawMoves", drawMoves_->value()).toInt());
        maxMoves_->setValue(ts.value("tournament/maxMoves", maxMoves_->value()).toInt());
        book_->setChecked(ts.value("tournament/useBook", book_->isChecked()).toBool());
        bookPlies_->setValue(ts.value("tournament/bookPlies", bookPlies_->value()).toInt());
        bookPlies_->setEnabled(book_->isChecked());
        const QString lastPgnOut = ts.value("tournament/pgnOut").toString();
        if (!lastPgnOut.isEmpty() && pgn_) pgn_->setText(lastPgnOut);
        livePgn_->setChecked(ts.value("tournament/livePgn", true).toBool());
        parallel_->setValue(ts.value("tournament/parallelGames", 1).toInt());
        const QStringList sel = ts.value("tournament/selectedEngines").toStringList();
        if (!sel.isEmpty()) {
            for (int i = 0; i < engines_->count(); ++i) {
                auto* it = engines_->item(i);
                if (sel.contains(it->data(Qt::UserRole).toString())) it->setCheckState(Qt::Checked);
            }
        }
        name_->addItems(TournamentRunner::savedTournamentNames());
        QString lastName = ts.value("tournament/name").toString().trimmed();
        if (lastName.isEmpty())
            lastName = QDateTime::currentDateTime().toString(QStringLiteral("'Tournament' yyyy-MM-dd HH-mm"));
        name_->setCurrentText(lastName);
    }
    updateSummary();

    // Selecting a saved name restores the settings it was played with, so the
    // tournament continues exactly as it was configured.
    auto applySaved = [this, updateSummary](const TournamentSave& s) {
        format_->setCurrentIndex(s.config.format == TournamentFormat::Gauntlet ? 1 : 0);
        cycles_->setValue(s.config.cycles);
        swap_->setChecked(s.config.swapColors);
        useClock_->setChecked(s.config.tc.enabled);
        if (s.config.tc.baseMs > 0)
            minutes_->setValue(std::clamp<int>(int(s.config.tc.baseMs / 60000), 1, 180));
        increment_->setValue(std::clamp<int>(int(s.config.tc.incMs / 1000), 0, 60));
        resignCp_->setValue(s.config.resignCp);
        resignMoves_->setValue(s.config.resignMoves);
        drawCp_->setValue(s.config.drawCp);
        drawMoves_->setValue(s.config.drawMoves);
        maxMoves_->setValue(s.config.maxMoves);
        book_->setChecked(s.config.useOpeningBook);
        bookPlies_->setValue(s.config.bookPlies);
        bookPlies_->setEnabled(book_->isChecked());
        bookFile_->setText(s.config.pgnBookPath);
        pgn_->setText(s.config.pgnFile);
        livePgn_->setChecked(s.config.livePgn);
        // Parallelism is a resource setting, not a game condition. Keep the
        // value the user currently has instead of restoring a stale value from
        // an older save; the resume path also preserves this choice.
        for (int i = 0; i < engines_->count(); ++i) {
            auto* it = engines_->item(i);
            it->setCheckState(s.config.engineIds.contains(it->data(Qt::UserRole).toString())
                                  ? Qt::Checked : Qt::Unchecked);
        }
        updateSummary();
    };
    auto updateNameHint = [this, applySaved](bool prefill) {
        const QString name = name_->currentText().trimmed();
        if (name.isEmpty()) {
            nameHint_->setText(tr("Give the tournament a name. Its PGN and saved state will use it, so it can be continued later."));
            nameHint_->setStyleSheet("color:#8b99ab;font-size:11px;");
            return;
        }
        TournamentSave saved;
        if (TournamentRunner::loadSavedTournament(name, &saved)) {
            nameHint_->setText(tr("Saved tournament: %1/%2 games played. Starting will offer to resume from the next game.")
                                   .arg(saved.gameIndex).arg(saved.pairings.size()));
            nameHint_->setStyleSheet("color:#ffd479;font-size:11px;");
            if (prefill) applySaved(saved);
        } else {
            nameHint_->setText(tr("New tournament. Its PGN and saved state will be named \"%1\".").arg(name));
            nameHint_->setStyleSheet("color:#8b99ab;font-size:11px;");
            // The output PGN follows the tournament name while it still lives
            // in the tournaments folder; a manually chosen PGN is left alone.
            const QString autoDir = QDir(TournamentRunner::tournamentsDir()).absolutePath();
            const QString currentPgn = pgn_->text().trimmed();
            if (currentPgn.isEmpty() || QFileInfo(currentPgn).absolutePath() == autoDir)
                pgn_->setText(TournamentRunner::defaultPgnPath(name));
        }
    };
    connect(name_, &QComboBox::currentTextChanged, this, [updateNameHint](const QString&) { updateNameHint(false); });
    connect(name_, qOverload<int>(&QComboBox::activated), this, [updateNameHint](int) { updateNameHint(true); });
    connect(name_->lineEdit(), &QLineEdit::editingFinished, this, [updateNameHint]() { updateNameHint(true); });
    updateNameHint(true);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(settings);
    root->addWidget(scroll, 2);

    connect(bookBrowse, &QPushButton::clicked, this, [this]() {
        const QString start = bookFile_->text().isEmpty() ? QString() : QFileInfo(bookFile_->text()).absolutePath();
        const QString path = QFileDialog::getOpenFileName(this, tr("Opening book from PGN"), start,
                                                          tr("PGN files (*.pgn);;All files (*)"));
        if (path.isEmpty()) return;
        // Load to validate and show info (actual book used is the global one set by MainWindow).
        PgnBook probe;
        QString err;
        if (!probe.loadFile(path, arena::PgnBook::bookPlies, &err)) {
            QMessageBox::warning(this, tr("PGN opening book"),
                                 err.isEmpty() ? tr("No games could be read from this file.") : err);
            return;
        }
        pgnBookCleared_ = false;
        bookFile_->setText(path);
        bookInfo_->setText(tr("%1 games, %2 positions (first %3 plies)")
                               .arg(probe.gameCount()).arg(probe.entryCount()).arg(PgnBook::bookPlies));
    });
    connect(bookClear, &QPushButton::clicked, this, [this]() {
        pgnBookCleared_ = true;
        bookFile_->clear();
        bookInfo_->setText(tr("No PGN opening book will be used (built-in book may still apply if enabled)." ));
    });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Start tournament"));
    buttons->button(QDialogButtonBox::Ok)->setProperty("accent", true);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        QSettings ts("ArenaGUI", "ArenaGUI");
        ts.setValue("tournament/name", name_->currentText().trimmed());
        ts.setValue("tournament/format", format_->currentIndex());
        ts.setValue("tournament/cycles", cycles_->value());
        ts.setValue("tournament/swapColors", swap_->isChecked());
        ts.setValue("tournament/useClock", useClock_->isChecked());
        ts.setValue("tournament/minutes", minutes_->value());
        ts.setValue("tournament/increment", increment_->value());
        ts.setValue("tournament/resignCp", resignCp_->value());
        ts.setValue("tournament/resignMoves", resignMoves_->value());
        ts.setValue("tournament/drawCp", drawCp_->value());
        ts.setValue("tournament/drawMoves", drawMoves_->value());
        ts.setValue("tournament/maxMoves", maxMoves_->value());
        ts.setValue("tournament/useBook", book_->isChecked());
        ts.setValue("tournament/bookPlies", bookPlies_->value());
        ts.setValue("tournament/pgnOut", pgn_->text());
        ts.setValue("tournament/livePgn", livePgn_->isChecked());
        ts.setValue("tournament/parallelGames", parallel_->value());
        QStringList sel;
        for (int i = 0; i < engines_->count(); ++i)
            if (engines_->item(i)->checkState() == Qt::Checked)
                sel << engines_->item(i)->data(Qt::UserRole).toString();
        ts.setValue("tournament/selectedEngines", sel);
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);
    connect(pgnBtn, &QPushButton::clicked, this, [this]() {
        const QString f = QFileDialog::getSaveFileName(this, tr("Save tournament PGN"), pgn_->text(),
                                                       tr("PGN files (*.pgn)"));
        if (!f.isEmpty()) pgn_->setText(f);
    });
}

TournamentConfig TournamentDialog::config() const {
    TournamentConfig c;
    c.name = name_ ? name_->currentText().trimmed() : QString();
    for (int i = 0; i < engines_->count(); ++i) {
        if (engines_->item(i)->checkState() == Qt::Checked)
            c.engineIds << engines_->item(i)->data(Qt::UserRole).toString();
    }
    c.format = format_->currentIndex() == 0 ? TournamentFormat::RoundRobin : TournamentFormat::Gauntlet;
    c.cycles = cycles_->value();
    c.swapColors = swap_->isChecked();
    c.tc.enabled = useClock_->isChecked();
    c.tc.baseMs = qint64(minutes_->value()) * 60000;
    c.tc.incMs = qint64(increment_->value()) * 1000;
    c.resignCp = resignCp_->value();
    c.resignMoves = resignMoves_->value();
    c.drawCp = drawCp_->value();
    c.drawMoves = drawMoves_->value();
    c.maxMoves = maxMoves_->value();
    c.pgnFile = pgn_->text();
    c.livePgn = livePgn_->isChecked();
    c.parallelGames = std::clamp(parallel_->value(), 1, 32);
    c.useOpeningBook = book_->isChecked();
    c.bookPlies = book_->isChecked() ? bookPlies_->value() : 0;
    return c;
}

QString TournamentDialog::pgnBookPath() const { return bookFile_ ? bookFile_->text().trimmed() : QString(); }

// ---------------------------------------------------------------- PGN
PgnDialog::PgnDialog(Mode mode, QWidget* parent) : QDialog(parent), mode_(mode) {
    setWindowTitle(mode == Mode::Load ? tr("Load PGN") : tr("Save PGN"));
    resize(720, 560);
    auto* root = new QVBoxLayout(this);
    if (mode == Mode::Load) {
        gamesList_ = new QListWidget(this);
        gamesList_->setMaximumHeight(140);
        gamesList_->setVisible(false);
        root->addWidget(gamesList_);
    }
    editor_ = new QPlainTextEdit(this);
    editor_->setFont(QFont("Consolas", 10));
    if (mode == Mode::Load) editor_->setPlaceholderText(tr("Paste PGN here, or use “Open file”…"));
    root->addWidget(editor_, 1);
    auto* row = new QHBoxLayout();
    auto* fileBtn = new QPushButton(mode == Mode::Load ? tr("Open file…") : tr("Save to file…"), this);
    auto* ok = new QPushButton(mode == Mode::Load ? tr("Load") : tr("Save"), this);
    auto* cancel = new QPushButton(tr("Cancel"), this);
    ok->setProperty("accent", true);
    row->addWidget(fileBtn);
    row->addStretch();
    row->addWidget(cancel);
    row->addWidget(ok);
    root->addLayout(row);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(ok, &QPushButton::clicked, this, [this]() {
        if (mode_ == Mode::Save) {
            const QString f = QFileDialog::getSaveFileName(this, tr("Save PGN"), filePath_, tr("PGN files (*.pgn)"));
            if (f.isEmpty()) return;
            filePath_ = f;
        }
        accept();
    });
    if (mode == Mode::Load && gamesList_) {
        connect(gamesList_, &QListWidget::currentRowChanged, this, [this](int row) {
            selectedGameIndex_ = row;
            if (row < 0 || !gamesList_->item(row)) return;
            const QString txt = gamesList_->item(row)->data(Qt::UserRole).toString();
            editor_->setPlainText(txt);
        });
    }
    connect(fileBtn, &QPushButton::clicked, this, [this]() {
        if (mode_ == Mode::Load) {
            const QString f = QFileDialog::getOpenFileName(this, tr("Open PGN"), {}, tr("PGN files (*.pgn);;All files (*)"));
            if (f.isEmpty()) return;
            std::vector<arena::PgnGameInfo> games;
            QString err;
            if (arena::PgnBook::listGames(f, games, &err) && !games.empty()) {
                filePath_ = f;
                if (gamesList_) {
                    gamesList_->clear();
                    for (size_t i = 0; i < games.size(); ++i) {
                        const auto& g = games[i];
                        QString label = QString::number(i + 1) + ". ";
                        const QString w = g.white.isEmpty() ? "?" : g.white;
                        const QString b = g.black.isEmpty() ? "?" : g.black;
                        label += w + " - " + b;
                        if (!g.result.isEmpty()) label += "  " + g.result;
                        if (!g.date.isEmpty()) label += "  " + g.date;
                        auto* item = new QListWidgetItem(label);
                        item->setData(Qt::UserRole, g.fullText);
                        gamesList_->addItem(item);
                    }
                    if (games.size() == 1) {
                        gamesList_->setVisible(false);
                        selectedGameIndex_ = 0;
                        editor_->setPlainText(games[0].fullText);
                    } else {
                        gamesList_->setVisible(true);
                        gamesList_->setCurrentRow(0);
                        selectedGameIndex_ = 0;
                    }
                } else {
                    selectedGameIndex_ = 0;
                    editor_->setPlainText(games[0].fullText);
                }
                return;
            }
            QFile file(f);
            if (file.open(QIODevice::ReadOnly)) {
                editor_->setPlainText(QString::fromUtf8(file.readAll()));
                filePath_ = f;
                if (gamesList_) gamesList_->setVisible(false);
            } else if (!err.isEmpty()) {
                QMessageBox::warning(this, tr("Open PGN"), err);
            }
        } else {
            const QString f = QFileDialog::getSaveFileName(this, tr("Save PGN"), filePath_, tr("PGN files (*.pgn)"));
            if (!f.isEmpty()) {
                QFile file(f);
                if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                    file.write(editor_->toPlainText().toUtf8());
                    filePath_ = f;
                }
            }
        }
    });
}

QString PgnDialog::text() const { return editor_->toPlainText(); }

// ---------------------------------------------------------------- about
AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("About ArenaGUI / Help"));
    resize(700, 600);
    auto* root = new QVBoxLayout(this);

    auto* header = new QHBoxLayout();
    auto* logo = new QLabel(this);
    logo->setPixmap(piecePixmap(KING, WHITE, 72));
    logo->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    header->addWidget(logo);

    auto* titleBox = new QVBoxLayout();
    auto* title = new QLabel(QStringLiteral("<h2>ArenaGUI %1</h2>")
                                 .arg(QCoreApplication::applicationVersion()), this);
    auto* subtitle = new QLabel(tr(
        "<p style='color:#a9b6c7'>A modern chess GUI in the spirit of the classic Arena. "
        "Play, analyse, and run engine tournaments — with a built-in UCI engine.</p>"
        "<p><b>Built-in engine:</b> ArenaEngine 2.0 (PVS search, TT, tapered evaluation, MultiPV).</p>"
        "<p style='color:#7d8a9c'>Qt %1 · C++20 · %2</p>").arg(QT_VERSION_STR, QSysInfo::prettyProductName()), this);
    subtitle->setWordWrap(true);
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    header->addLayout(titleBox, 1);
    root->addLayout(header);

    auto* help = new QTextBrowser(this);
    help->setOpenExternalLinks(false);
    help->setHtml(tr(
        "<h3>Quick start</h3>"
        "<ul>"
        "<li><b>New game:</b> <i>Game → New game…</i> (Ctrl+N) — choose sides (Human/Engine), time control, starting position.</li>"
        "<li><b>Play vs engine / analysis:</b> use the Engine menu actions (analyse, hint, play against engine) and engine panels.</li>"
        "<li><b>Load/Save PGN:</b> <i>Game → Load PGN…</i> (Ctrl+Shift+O), <i>Save PGN…</i> (Ctrl+S). You can also paste FEN (Ctrl+Shift+V) or copy FEN/PGN.</li>"
        "<li><b>Full game analysis:</b> <i>Game → Analyze game…</i> (Ctrl+Shift+A) — evaluates every move, shows accuracy, mistakes and blunders, and can save or apply an annotated PGN.</li>"
        "</ul>"
        "<h3>Crash recovery</h3>"
        "<ul>"
        "<li>ArenaGUI autosaves the unfinished game every second — moves, clocks, annotations and engine sides.</li>"
        "<li>If the program or the computer stops unexpectedly, the next start offers to restore the game; choose <b>Restore</b> or <b>Discard</b>.</li>"
        "<li>A game closed normally is not kept in the recovery file.</li>"
        "</ul>"
        "<h3>PGN databases (multiple games)</h3>"
        "<ul>"
        "<li>When you load a PGN file with many games, you can pick a game from the list.</li>"
        "<li><b>Previous/Next game in database:</b> Ctrl+Left / Ctrl+Right (or Game menu).</li>"
        "<li><b>GAMES panel</b> (right side): browse games, click to load. Use the filter box to search by player, event, date, result, round, and <b>Clear</b> to reset the filter.</li>"
        "<li>The last opened PGN database and selected game are restored on restart.</li>"
        "</ul>"
        "<h3>Board interaction</h3>"
        "<ul>"
        "<li><b>Move pieces:</b> click or drag (when it is your turn).</li>"
        "<li><b>Right-click drag:</b> draw arrows and highlight squares on the board.</li>"
        "<li><b>Shift + Right-click:</b> board context menu (Flip board, Copy FEN, Copy PGN, Clear drawn arrows/highlights).</li>"
        "<li><b>Flip board:</b> Ctrl+F (also available in menus/context menu).</li>"
        "</ul>"
        "<h3>Keyboard shortcuts</h3>"
        "<table cellpadding='4'>"
        "<tr><td><b>Ctrl+N</b></td><td>New game</td></tr>"
        "<tr><td><b>Ctrl+Z</b></td><td>Undo</td></tr>"
        "<tr><td><b>Ctrl+F</b></td><td>Flip board</td></tr>"
        "<tr><td><b>Home / End</b></td><td>Go to first / last move</td></tr>"
        "<tr><td><b>Left / Right</b></td><td>Previous / next move (in game)</td></tr>"
        "<tr><td><b>Ctrl+Left / Ctrl+Right</b></td><td>Previous / next game in opened PGN database</td></tr>"
        "<tr><td><b>Ctrl+Shift+O</b></td><td>Load PGN</td></tr>"
        "<tr><td><b>Ctrl+S</b></td><td>Save PGN</td></tr>"
        "<tr><td><b>Ctrl+Shift+A</b></td><td>Analyze the whole game (accuracy, mistakes, annotated PGN)</td></tr>"
        "<tr><td><b>Ctrl+Shift+C</b></td><td>Copy FEN</td></tr>"
        "<tr><td><b>Ctrl+Shift+V</b></td><td>Paste FEN</td></tr>"
        "<tr><td><b>F4</b></td><td>Analyse</td></tr>"
        "<tr><td><b>H</b></td><td>Hint</td></tr>"
        "<tr><td><b>Ctrl+Shift+M</b></td><td>Play engine move / play against engine</td></tr>"
        "<tr><td><b>Ctrl+T</b></td><td>Tournament</td></tr>"
        "<tr><td><b>Ctrl+M</b></td><td>Toggle sound (if enabled)</td></tr>"
        "<tr><td><b>Ctrl+Q</b></td><td>Quit</td></tr>"
        "</table>"
        "<h3>Tips</h3>"
        "<ul>"
        "<li>Use the <b>Engine</b> menu to manage engines, set opening book (PGN) and depth, and configure Syzygy tablebases.</li>"
        "<li>For tournaments, open <i>Engine → Tournament…</i> and select at least two engines.</li>"
        "<li>Most actions are also available from the menus and panels — explore the View menu to show/hide panels.</li>"
        "</ul>"
    ));
    root->addWidget(help, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);
}



// ---------------------------------------------------------------- EPD test suite
namespace {
struct EpdTest { QString id; QString fen; QStringList bm; QStringList am; };
static bool parseEpdLine(const QString& line, EpdTest& out) {
    QString s = line.trimmed();
    if (s.isEmpty() || s.startsWith('#')) return false;
    QStringList parts = s.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 4) return false;
    QString fen = parts[0] + " " + parts[1] + " " + parts[2] + " " + parts[3];
    int idx = 4;
    if (idx + 1 < parts.size()) {
        bool ok1 = false, ok2 = false;
        parts[idx].toInt(&ok1);
        parts[idx+1].toInt(&ok2);
        if (ok1 && ok2) { fen += " " + parts[idx] + " " + parts[idx+1]; idx += 2; }
        else { fen += " 0 1"; }
    } else { fen += " 0 1"; }
    out.fen = fen;
    QString rest;
    if (idx < parts.size()) {
        int pos = 0, field = 0; bool inSpace = false;
        for (int i = 0; i < s.size() && field < idx; ++i) {
            if (s[i].isSpace()) { if (!inSpace) inSpace = true; }
            else { if (inSpace || i == 0) { ++field; inSpace = false; } }
            pos = i + 1;
        }
        rest = s.mid(pos).trimmed();
    }
    const QStringList ops = rest.split(';', Qt::SkipEmptyParts);
    for (QString op : ops) {
        op = op.trimmed();
        if (op.isEmpty()) continue;
        if (op.startsWith("bm ")) out.bm = op.mid(3).trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        else if (op.startsWith("am ")) out.am = op.mid(3).trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        else if (op.startsWith("id ")) {
            QString v = op.mid(3).trimmed();
            if (v.startsWith('"') && v.endsWith('"') && v.size() >= 2) v = v.mid(1, v.size() - 2);
            out.id = v;
        }
    }
    return true;
}
} // namespace

EpdTestDialog::EpdTestDialog(EngineRegistry* registry, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(tr("EPD Test Suite"));
    resize(760, 560);
    auto* root = new QVBoxLayout(this);
    auto* top = new QHBoxLayout();
    auto* epdEdit = new QLineEdit(this);
    epdEdit->setPlaceholderText(tr("EPD file…"));
    auto* browse = new QPushButton(tr("Browse…"), this);
    auto* engCombo = new QComboBox(this);
    if (registry) for (const auto& e : registry->engines()) engCombo->addItem(e.name, e.id);
    auto* msBox = new QSpinBox(this);
    msBox->setRange(100, 600000);
    msBox->setValue(1000);
    msBox->setSuffix(tr(" ms"));
    auto* startBtn = new QPushButton(tr("Start"), this);
    startBtn->setProperty("accent", true);
    auto* stopBtn = new QPushButton(tr("Stop"), this);
    stopBtn->setEnabled(false);
    top->addWidget(new QLabel(tr("EPD:"), this));
    top->addWidget(epdEdit, 1);
    top->addWidget(browse);
    top->addWidget(new QLabel(tr("Engine:"), this));
    top->addWidget(engCombo);
    top->addWidget(new QLabel(tr("Time:"), this));
    top->addWidget(msBox);
    top->addWidget(startBtn);
    top->addWidget(stopBtn);
    root->addLayout(top);
    auto* progress = new QProgressBar(this);
    progress->setValue(0);
    auto* status = new QLabel(tr("Load an EPD file and press Start."), this);
    root->addWidget(progress);
    root->addWidget(status);
    auto* log = new QPlainTextEdit(this);
    log->setReadOnly(true);
    log->setFont(QFont("Consolas", 9));
    root->addWidget(log, 1);
    auto* closeBtn = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(closeBtn, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(closeBtn);

    struct RunState {
        QVector<EpdTest> tests;
        int idx = 0, passed = 0, failed = 0, totalMs = 0, movetime = 1000;
        EngineWorker* engine = nullptr;
        QElapsedTimer timer;
        bool running = false;
    };
    auto st = std::make_shared<RunState>();
    auto stopRun = [st, startBtn, stopBtn, status](const QString& why) {
        if (st->engine) { st->engine->stop(); st->engine->quitGracefully(); st->engine->deleteLater(); st->engine = nullptr; }
        st->running = false;
        startBtn->setEnabled(true);
        stopBtn->setEnabled(false);
        if (!why.isEmpty()) status->setText(why);
    };
    connect(stopBtn, &QPushButton::clicked, this, [stopRun]() { stopRun(QString()); });
    auto runNext = std::make_shared<std::function<void()>>();
    *runNext = [this, st, log, progress, status, stopRun, runNext]() {
        if (!st->running) return;
        if (st->idx >= st->tests.size()) {
            const int total = st->passed + st->failed;
            log->appendPlainText(QString("\n== %1 ==" ).arg(tr("Done: %1/%2 passed, %3 failed, %4 ms total").arg(st->passed).arg(total).arg(st->failed).arg(st->totalMs)));
            status->setText(tr("Done: %1 passed, %2 failed").arg(st->passed).arg(st->failed));
            stopRun(QString());
            return;
        }
        const EpdTest& t = st->tests[st->idx];
        progress->setValue(st->idx);
        status->setText(tr("Test %1/%2: %3").arg(st->idx + 1).arg(st->tests.size()).arg(t.id.isEmpty() ? t.fen.left(40) : t.id));
        if (!st->engine) { stopRun(tr("No engine.")); return; }
        st->engine->setPosition(t.fen, QString());
        st->timer.restart();
        GoParams gp; gp.movetime = st->movetime;
        st->engine->go(gp);
    };
    connect(browse, &QPushButton::clicked, this, [this, epdEdit]() {
        const QString f = QFileDialog::getOpenFileName(this, tr("Open EPD"), epdEdit->text(), tr("EPD (*.epd);;All (*)"));
        if (!f.isEmpty()) epdEdit->setText(f);
    });
    connect(startBtn, &QPushButton::clicked, this, [this, registry, epdEdit, engCombo, msBox, log, progress, status, startBtn, stopBtn, st, stopRun, runNext]() {
        if (st->running) return;
        const QString path = epdEdit->text().trimmed();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { QMessageBox::warning(this, tr("EPD"), tr("Cannot open file.")); return; }
        st->tests.clear();
        while (!f.atEnd()) {
            const QString line = QString::fromUtf8(f.readLine());
            EpdTest t;
            if (parseEpdLine(line, t)) st->tests.push_back(t);
        }
        f.close();
        if (st->tests.isEmpty()) { QMessageBox::warning(this, tr("EPD"), tr("No valid EPD tests found.")); return; }
        if (!registry || engCombo->count() == 0) { QMessageBox::warning(this, tr("EPD"), tr("No engine configured.")); return; }
        const QString engId = engCombo->currentData().toString();
        const EngineProfile* prof = registry->find(engId);
        if (!prof) { QMessageBox::warning(this, tr("EPD"), tr("Engine not found.")); return; }
        st->idx = 0; st->passed = 0; st->failed = 0; st->totalMs = 0; st->movetime = msBox->value(); st->running = true;
        progress->setRange(0, st->tests.size());
        progress->setValue(0);
        log->clear();
        log->appendPlainText(tr("Running %1 tests with %2 (%3 ms)…").arg(st->tests.size()).arg(prof->name).arg(st->movetime));
        st->engine = new EngineWorker(*prof, this);
        st->engine->setLogging(false);
        connect(st->engine, &EngineWorker::engineDied, this, [stopRun](const QString& r) { stopRun(tr("Engine died: %1").arg(r)); });
        connect(st->engine, &EngineWorker::bestMove, this, [this, st, log, stopRun, runNext](const QString& move, const QString&) {
            if (!st->running || st->idx >= st->tests.size()) return;
            const int elapsed = (int)st->timer.elapsed();
            st->totalMs += elapsed;
            const EpdTest& t = st->tests[st->idx];
            bool ok = true;
            QString reason;
            if (!t.bm.isEmpty() || !t.am.isEmpty()) {
                arena::Position pos;
                if (pos.setFen(t.fen.toStdString())) {
                    const QString bestUci = move.trimmed();
                    QSet<QString> bmUci, amUci;
                    auto addMove = [&](const QString& tok, QSet<QString>& set) {
                        const QString s = tok.trimmed();
                        if (s.isEmpty()) return;
                        // treat as UCI if looks like uci (e.g. e2e4, e7e8q)
                        if (s.length() >= 4 && s.length() <= 5 && s[0].isLetter() && s[1].isDigit() && s[2].isLetter() && s[3].isDigit()) {
                            set.insert(s.toLower());
                            return;
                        }
                        arena::Move m = pos.parseSan(s.toStdString());
                        if (!m.isNull()) set.insert(QString::fromStdString(pos.uciMove(m)));
                        else set.insert(s.toLower()); // fallback: compare as-is
                    };
                    for (const QString& san : t.bm) addMove(san, bmUci);
                    for (const QString& san : t.am) addMove(san, amUci);
                    if (!t.bm.isEmpty() && !bmUci.contains(bestUci.toLower())) { ok = false; reason = tr("expected one of: %1").arg(t.bm.join(", ")); }
                    if (!t.am.isEmpty() && amUci.contains(bestUci.toLower())) { ok = false; reason = tr("played avoid-move %1").arg(bestUci); }
                } else { ok = false; reason = tr("invalid FEN"); }
            }
            const QString label = t.id.isEmpty() ? QString::number(st->idx + 1) : t.id;
            if (ok) { ++st->passed; log->appendPlainText(tr("[OK]   %1  best=%2  (%3 ms)").arg(label, move, QString::number(elapsed))); }
            else { ++st->failed; log->appendPlainText(tr("[FAIL] %1  best=%2  — %3 (%4 ms)").arg(label, move, reason, QString::number(elapsed))); }
            ++st->idx;
            QTimer::singleShot(0, this, *runNext);
        });
        QString err;
        if (!st->engine->start(&err)) {
            QMessageBox::warning(this, tr("EPD"), tr("Failed to start engine: %1").arg(err));
            st->engine->deleteLater(); st->engine = nullptr; st->running = false;
            startBtn->setEnabled(true); stopBtn->setEnabled(false);
            return;
        }
        startBtn->setEnabled(false);
        stopBtn->setEnabled(true);
        connect(st->engine, &EngineWorker::ready, this, [runNext, st]() { if (st->running && st->idx == 0) (*runNext)(); }, Qt::SingleShotConnection);
    });
}


} // namespace arena

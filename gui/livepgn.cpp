#include "livepgn.h"
#include "tournament.h"

#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QTextCursor>
#include <QUrl>
#include <QVBoxLayout>

namespace arena {

LivePgnDialog::LivePgnDialog(TournamentRunner* runner, QWidget* parent)
    : QDialog(parent), runner_(runner) {
    setWindowTitle(tr("Live PGN"));
    resize(720, 560);

    auto* root = new QVBoxLayout(this);
    auto* hint = new QLabel(tr("The current game is written to this file after every move, so another "
                               "chess program or a broadcast tool can follow it live."),
                            this);
    hint->setWordWrap(true);
    root->addWidget(hint);

    const QString path = runner_ ? runner_->livePgnFile() : QString();
    auto* pathLabel = new QLabel(path.isEmpty()
                                     ? tr("Live PGN is disabled for this tournament.")
                                     : tr("File: %1").arg(path),
                                 this);
    pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    pathLabel->setStyleSheet("color:#8b99ab;font-size:11px;");
    pathLabel->setWordWrap(true);
    root->addWidget(pathLabel);

    editor_ = new QPlainTextEdit(this);
    editor_->setReadOnly(true);
    editor_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    editor_->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor_->setPlaceholderText(tr("Waiting for the first move…"));
    root->addWidget(editor_, 1);

    auto* row = new QHBoxLayout();
    status_ = new QLabel(this);
    status_->setStyleSheet("color:#8b99ab;font-size:11px;");
    row->addWidget(status_, 1);

    auto* copyBtn = new QPushButton(tr("Copy PGN"), this);
    auto* saveBtn = new QPushButton(tr("Save as…"), this);
    auto* openFolderBtn = new QPushButton(tr("Open folder"), this);
    openFolderBtn->setEnabled(!path.isEmpty());
    row->addWidget(copyBtn);
    row->addWidget(saveBtn);
    row->addWidget(openFolderBtn);
    root->addLayout(row);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    root->addWidget(buttons);

    connect(copyBtn, &QPushButton::clicked, this, [this]() {
        QGuiApplication::clipboard()->setText(editor_->toPlainText());
        status_->setText(tr("Copied to the clipboard."));
    });
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        const QString start = runner_ ? runner_->livePgnFile() : QString();
        const QString file = QFileDialog::getSaveFileName(this, tr("Save live PGN"), start,
                                                          tr("PGN files (*.pgn);;All files (*)"));
        if (file.isEmpty()) return;
        QSaveFile out(file);
        if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, tr("Save live PGN"), out.errorString());
            return;
        }
        out.write(editor_->toPlainText().toUtf8());
        out.write("\n");
        if (!out.commit()) {
            QMessageBox::warning(this, tr("Save live PGN"), out.errorString());
            return;
        }
        status_->setText(tr("Saved to %1").arg(QFileInfo(file).fileName()));
    });
    connect(openFolderBtn, &QPushButton::clicked, this, [path]() {
        if (path.isEmpty()) return;
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    });

    if (runner_) {
        // Show whatever is already known, then follow the runner.
        QString text = runner_->livePgnText();
        if (text.isEmpty()) {
            QFile f(runner_->livePgnFile());
            if (!runner_->livePgnFile().isEmpty() && f.open(QIODevice::ReadOnly | QIODevice::Text))
                text = QString::fromUtf8(f.readAll());
        }
        setPgn(text);
        connect(runner_, &TournamentRunner::livePgnChanged, this, &LivePgnDialog::setPgn);
    }
}

void LivePgnDialog::setPgn(const QString& pgn) {
    editor_->setPlainText(pgn);
    if (pgn.isEmpty()) {
        status_->setText(tr("Waiting for the first move…"));
        return;
    }
    status_->setText(tr("Updated %1").arg(QDateTime::currentDateTime().toString("HH:mm:ss")));
    QTextCursor cursor = editor_->textCursor();
    cursor.movePosition(QTextCursor::End);
    editor_->setTextCursor(cursor);
    editor_->ensureCursorVisible();
}

} // namespace arena

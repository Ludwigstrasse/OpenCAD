#include "MainWindow.h"

#include <opencad/storage/DocumentIO.h>
#include <opencad/core/features/BoxFeature.h>

#include <QtCore/QDir>
#include <QtCore/QByteArray>
#include <QtWidgets/QAction>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QTextEdit>

#include <filesystem>
#include <memory>
#include <string_view>

static std::filesystem::path fsPathFromQString(const QString& s)
{
#if defined(_WIN32)
    return std::filesystem::path(s.toStdWString());
#else
    const QByteArray utf8 = s.toUtf8();
    return std::filesystem::path(std::string(utf8.constData(), static_cast<std::size_t>(utf8.size())));
#endif
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setMinimumSize(900, 600);

    _console = new QTextEdit(this);
    _console->setReadOnly(true);
    setCentralWidget(_console);

    // File
    auto* mFile = menuBar()->addMenu(tr("&File"));

    auto* aNew = mFile->addAction(tr("&New"));
    connect(aNew, &QAction::triggered, this, &MainWindow::onNewDoc);

    auto* aOpen = mFile->addAction(tr("&Open..."));
    connect(aOpen, &QAction::triggered, this, &MainWindow::onOpenDoc);

    auto* aSave = mFile->addAction(tr("&Save..."));
    connect(aSave, &QAction::triggered, this, &MainWindow::onSaveDoc);

    // VCS
    auto* mVcs = menuBar()->addMenu(tr("&VCS"));

    auto* aRepo = mVcs->addAction(tr("Init/Open Repo..."));
    connect(aRepo, &QAction::triggered, this, &MainWindow::onRepoInitOrOpen);

    auto* aCommit = mVcs->addAction(tr("Commit..."));
    connect(aCommit, &QAction::triggered, this, &MainWindow::onCommit);

    auto* aLog = mVcs->addAction(tr("Log"));
    connect(aLog, &QAction::triggered, this, &MainWindow::onLog);

    auto* aDiff = mVcs->addAction(tr("Diff..."));
    connect(aDiff, &QAction::triggered, this, &MainWindow::onDiff);

    auto* aCheckout = mVcs->addAction(tr("Checkout..."));
    connect(aCheckout, &QAction::triggered, this, &MainWindow::onCheckout);

    // Initial doc
    onNewDoc();
}

void MainWindow::appendStatus(const QString& line)
{
    _console->append(line);
}

void MainWindow::refreshTitle()
{
    QString t = "OpenCAD";
    if (!_doc.name().empty())
        t += " - " + QString::fromStdString(_doc.name());
    if (_repo && !_repo->head().empty())
        t += QString("  [HEAD %1...]").arg(QString::fromStdString(_repo->head()).left(8));
    setWindowTitle(t);
}

void MainWindow::onNewDoc()
{
    _doc = opencad::core::Document();
    _doc.setName("Untitled");
    _currentDocPath.clear();

    // Put one sample feature so diff/commit has something visible.
    auto box = std::make_shared<opencad::core::features::BoxFeature>();
    _doc.addObject(box);

    appendStatus("New document created.");
    refreshTitle();
}

void MainWindow::onOpenDoc()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Open OpenCAD document"), QString(), tr("OpenCAD JSON (*.json);;All Files (*.*)"));
    if (path.isEmpty()) return;

    const auto r = opencad::storage::DocumentIO::loadJson(fsPathFromQString(path));
    if (!r.ok()) {
        QMessageBox::critical(this, tr("Open failed"), QString::fromStdString(r.status().toString()));
        return;
    }

    _doc = r.value();
    _currentDocPath = path;

    appendStatus(QString("Opened: %1").arg(path));
    refreshTitle();
}

void MainWindow::onSaveDoc()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Save OpenCAD document"), _currentDocPath, tr("OpenCAD JSON (*.json);;All Files (*.*)"));
    if (path.isEmpty()) return;

    const auto st = opencad::storage::DocumentIO::saveJson(_doc, fsPathFromQString(path));
    if (!st.ok()) {
        QMessageBox::critical(this, tr("Save failed"), QString::fromStdString(st.toString()));
        return;
    }

    _currentDocPath = path;
    appendStatus(QString("Saved: %1").arg(path));
    refreshTitle();
}

void MainWindow::onRepoInitOrOpen()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Select working directory"), _workingDir.isEmpty() ? QDir::currentPath() : _workingDir);
    if (dir.isEmpty()) return;

    _workingDir = dir;
    const auto r = opencad::vcs::Repository::openOrInit(fsPathFromQString(dir));
    if (!r.ok()) {
        QMessageBox::critical(this, tr("Repo error"), QString::fromStdString(r.status().toString()));
        return;
    }

    _repo = r.value();

    appendStatus(QString("Repo ready at: %1/.opencad").arg(dir));
    refreshTitle();
}

void MainWindow::onCommit()
{
    if (!_repo || !_repo->isValid()) {
        QMessageBox::warning(this, tr("Repo not ready"), tr("Init/Open a repository first."));
        return;
    }

    bool ok = false;
    const QString msg = QInputDialog::getText(this, tr("Commit"), tr("Message:"), QLineEdit::Normal, QString(), &ok);
    if (!ok || msg.trimmed().isEmpty()) return;

    const QString author = qEnvironmentVariable("USERNAME", qEnvironmentVariable("USER", "unknown"));

    opencad::vcs::Commit c;
    const auto st = _repo->commit(_doc,
                                  msg.trimmed().toUtf8().toStdString(),
                                  author.toUtf8().toStdString(),
                                  &c);
    if (!st.ok()) {
        QMessageBox::critical(this, tr("Commit failed"), QString::fromStdString(st.toString()));
        return;
    }

    appendStatus(QString("Committed %1...  %2").arg(QString::fromStdString(c.hash).left(8), QString::fromStdString(c.message)));
    refreshTitle();
}

void MainWindow::onLog()
{
    if (!_repo || !_repo->isValid()) return;

    const auto commits = _repo->log(50);
    if (!commits.ok()) {
        QMessageBox::critical(this, tr("Log failed"), QString::fromStdString(commits.status().toString()));
        return;
    }

    appendStatus("---- LOG ----");
    for (const auto& c : commits.value()) {
        appendStatus(QString("%1  %2  %3")
            .arg(QString::fromStdString(c.hash).left(8))
            .arg(QString::fromStdString(c.timeUtc))
            .arg(QString::fromStdString(c.message)));
    }
    appendStatus("-------------");
}

void MainWindow::onDiff()
{
    if (!_repo || !_repo->isValid()) return;

    bool okA = false, okB = false;
    const QString a = QInputDialog::getText(this, tr("Diff"), tr("Commit A hash:"), QLineEdit::Normal,
                                            _repo ? QString::fromStdString(_repo->head()) : QString(), &okA);
    if (!okA || a.trimmed().isEmpty()) return;

    const QString b = QInputDialog::getText(this, tr("Diff"), tr("Commit B hash:"), QLineEdit::Normal, QString(), &okB);
    if (!okB || b.trimmed().isEmpty()) return;

    const auto r = _repo->diff(a.trimmed().toUtf8().toStdString(), b.trimmed().toUtf8().toStdString());
    if (!r.ok()) {
        QMessageBox::critical(this, tr("Diff failed"), QString::fromStdString(r.status().toString()));
        return;
    }

    appendStatus(QString("---- DIFF %1..%2 ----").arg(a.left(8), b.left(8)));
    for (const auto& e : r.value().entries) {
        QString msg = QString("[%1] %2  %3")
                          .arg(QString::fromStdString(e.kind),
                               QString::fromStdString(e.objectId).left(8),
                               QString::fromStdString(e.field));
        if (!e.before.empty() || !e.after.empty()) {
            msg += QString(" (%1 -> %2)").arg(QString::fromStdString(e.before), QString::fromStdString(e.after));
        }
        appendStatus(msg);
    }
    appendStatus("---------------------");
}

void MainWindow::onCheckout()
{
    if (!_repo || !_repo->isValid()) return;

    bool ok = false;
    const QString h = QInputDialog::getText(this, tr("Checkout"), tr("Commit hash:"), QLineEdit::Normal,
                                            _repo ? QString::fromStdString(_repo->head()) : QString(), &ok);
    if (!ok || h.trimmed().isEmpty()) return;

    opencad::core::Document doc;
    const auto st = _repo->checkout(h.trimmed().toUtf8().toStdString(), &doc);
    if (!st.ok()) {
        QMessageBox::critical(this, tr("Checkout failed"), QString::fromStdString(st.toString()));
        return;
    }

    _doc = doc;
    appendStatus(QString("Checked out %1...").arg(h.left(8)));
    refreshTitle();
}

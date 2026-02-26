#pragma once

#include <opencad/core/Document.h>
#include <opencad/vcs/Repository.h>

#include <QtWidgets/QMainWindow>

#include <optional>

class QTextEdit;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onNewDoc();
    void onOpenDoc();
    void onSaveDoc();

    void onRepoInitOrOpen();
    void onCommit();
    void onLog();
    void onDiff();
    void onCheckout();

private:
    void refreshTitle();
    void appendStatus(const QString& line);

private:
    opencad::core::Document _doc;
    QString _currentDocPath;

    std::optional<opencad::vcs::Repository> _repo;
    QString _workingDir;

    QTextEdit* _console{nullptr};
};

#pragma once

#include <QMainWindow>
#include <QTreeWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>

#include "filesystem/virtual_filesystem.h"

class MainWindow : public QMainWindow {
private:
    VirtualFileSystem fs_;
    std::string current_path_ = "/";

    QTreeWidget* tree_;
    QTableWidget* table_;
    QLineEdit* path_edit_;

    QPushButton* up_button_;
    QPushButton* create_button_;
    QPushButton* attach_button_;
    QPushButton* rename_button_;
    QPushButton* move_button_;
    QPushButton* remove_button_;
    QPushButton* search_button_;

    void SetupUi();
    void ConnectSignals();
    void RefreshTree();
    void RefreshTable();
    void UpdateButtons();
    void FillDemo();

    void AddDirectories(QTreeWidgetItem* parent,
                        const Directory& directory,
                        const std::string& path);

    QString SelectedName() const;

    void OpenDirectory(const std::string& path);
    void OpenSelected();
    void GoUp();
    void CreateFolder();
    void AttachFiles();
    void RenameSelected();
    void MoveSelected();
    void RemoveSelected();
    void SearchFiles();

public:
    MainWindow(bool demo = false, QWidget* parent = nullptr);
};
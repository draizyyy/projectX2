#include "main_window.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QTreeWidgetItemIterator>
#include <QSignalBlocker>
#include <QStyle>
#include <QFileDialog>
#include <QDesktopServices>
#include <QUrl>
#include <QComboBox>
#include <QFileInfo>
#include <QListWidget>
#include <QLabel>
#include <QElapsedTimer>
#include <QAbstractButton>
#include <QStringList>

MainWindow::MainWindow(bool demo, QWidget* parent)
    : QMainWindow(parent) {
    SetupUi();
    ConnectSignals();

    if (demo) {
        try {
            FillDemo();
        } catch (const std::exception& e) {
            QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
        }
    }

    RefreshTree();
}

void MainWindow::SetupUi() {
    setWindowTitle("Виртуальная файловая система");
    resize(1200, 800);

    auto central = new QWidget(this);
    auto layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto toolbar = new QHBoxLayout();

    create_button_ = new QPushButton("Создать папку");
    attach_button_ = new QPushButton("Прикрепить файлы");
    rename_button_ = new QPushButton("Переименовать");
    move_button_ = new QPushButton("Переместить");
    remove_button_ = new QPushButton("Удалить");

    create_button_->setIcon(style()->standardIcon(QStyle::SP_FileDialogNewFolder));
    attach_button_->setIcon(style()->standardIcon(QStyle::SP_FileIcon));
    move_button_->setIcon(style()->standardIcon(QStyle::SP_ArrowRight));
    remove_button_->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));

    toolbar->addWidget(create_button_);
    toolbar->addWidget(attach_button_);
    toolbar->addWidget(rename_button_);
    toolbar->addWidget(move_button_);
    toolbar->addWidget(remove_button_);
    toolbar->addStretch();
    layout->addLayout(toolbar);

    auto navigation = new QHBoxLayout();

    up_button_ = new QPushButton("↑");
    up_button_->setFixedWidth(40);

    path_edit_ = new QLineEdit();
    path_edit_->setReadOnly(true);

    search_button_ = new QPushButton("Поиск файлов");

    navigation->addWidget(up_button_);
    navigation->addWidget(path_edit_);
    navigation->addWidget(search_button_);
    layout->addLayout(navigation);

    auto splitter = new QSplitter(Qt::Horizontal);

    tree_ = new QTreeWidget();
    tree_->setHeaderLabel("Директории");
    tree_->setMinimumWidth(200);

    table_ = new QTableWidget();
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({"Имя", "Тип", "Размер"});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->hide();
    table_->setShowGrid(false);
    table_->setAlternatingRowColors(true);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table_->setColumnWidth(1, 120);
    table_->setColumnWidth(2, 130);
    table_->verticalHeader()->setDefaultSectionSize(34);

    splitter->addWidget(tree_);
    splitter->addWidget(table_);
    splitter->setSizes({280, 900});

    layout->addWidget(splitter);
    setCentralWidget(central);
}

void MainWindow::ConnectSignals() {
    connect(create_button_, &QPushButton::clicked, this, &MainWindow::CreateFolder);
    connect(attach_button_, &QPushButton::clicked, this, &MainWindow::AttachFiles);
    connect(rename_button_, &QPushButton::clicked, this, &MainWindow::RenameSelected);
    connect(move_button_, &QPushButton::clicked, this, &MainWindow::MoveSelected);
    connect(remove_button_, &QPushButton::clicked, this, &MainWindow::RemoveSelected);
    connect(search_button_, &QPushButton::clicked, this, &MainWindow::SearchFiles);
    connect(up_button_, &QPushButton::clicked, this, &MainWindow::GoUp);

    connect(tree_, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* item) {
        if (item)
            OpenDirectory(item->data(0, Qt::UserRole).toString().toStdString());
    });

    connect(table_, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int) {
        table_->setCurrentCell(row, 0);
        OpenSelected();
    });

    connect(table_, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::UpdateButtons);
}

void MainWindow::RefreshTree() {
    QSignalBlocker blocker(tree_);
    tree_->clear();

    auto root = new QTreeWidgetItem(tree_);
    root->setText(0, "Корень /");
    root->setData(0, Qt::UserRole, "/");
    root->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));

    AddDirectories(root, *fs_.GetRoot(), "/");
    root->setExpanded(true);

    OpenDirectory(current_path_);
}

void MainWindow::AddDirectories(QTreeWidgetItem* parent,
                                const Directory& directory,
                                const std::string& path) {
    directory.ForEach([&](const DirectoryEntry& entry) {
        if (!entry.directory)
            return;

        auto child = new QTreeWidgetItem(parent);
        auto full_path = path == "/" ? "/" + entry.name : path + "/" + entry.name;

        child->setText(0, QString::fromStdString(entry.name));
        child->setData(0, Qt::UserRole, QString::fromStdString(full_path));
        child->setIcon(0, style()->standardIcon(QStyle::SP_DirIcon));

        AddDirectories(child, *entry.directory, full_path);
    });
}

void MainWindow::RefreshTable() {
    QSignalBlocker blocker(table_);
    table_->setRowCount(0);

    fs_.GetDirectory(current_path_)->ForEach([&](const DirectoryEntry& entry) {
        int row = table_->rowCount();
        table_->insertRow(row);

        auto name = new QTableWidgetItem(QString::fromStdString(entry.name));
        QString type = entry.directory ? "Папка" : "Файл";
        QString size = "—";

        name->setIcon(style()->standardIcon(
            entry.directory ? QStyle::SP_DirIcon : QStyle::SP_FileIcon
        ));

        if (entry.file) {
            try {
                auto bytes = entry.file->GetSize();

                if (bytes < 1024)
                    size = QString::number(static_cast<qulonglong>(bytes)) + " Б";
                else if (bytes < 1024ULL * 1024)
                    size = QString::number(bytes / 1024.0, 'f', 1) + " КБ";
                else if (bytes < 1024ULL * 1024 * 1024)
                    size = QString::number(bytes / 1048576.0, 'f', 1) + " МБ";
                else
                    size = QString::number(bytes / 1073741824.0, 'f', 1) + " ГБ";
            } catch (const std::exception&) {
                size = "Недоступен";
            }

            name->setToolTip(QString::fromStdString(entry.file->GetRealPath().u8string()));
        }

        table_->setItem(row, 0, name);
        table_->setItem(row, 1, new QTableWidgetItem(type));
        table_->setItem(row, 2, new QTableWidgetItem(size));
    });

    statusBar()->showMessage(QString("Элементов: %1").arg(table_->rowCount()));
    UpdateButtons();
}

QString MainWindow::SelectedName() const {
    auto items = table_->selectedItems();

    if (items.isEmpty())
        return {};

    return table_->item(items.first()->row(), 0)->text();
}

void MainWindow::UpdateButtons() {
    bool selected = !SelectedName().isEmpty();

    rename_button_->setEnabled(selected);
    move_button_->setEnabled(selected);
    remove_button_->setEnabled(selected);
}

void MainWindow::OpenDirectory(const std::string& path) {
    current_path_ = path;
    path_edit_->setText(QString::fromStdString(path));
    up_button_->setEnabled(path != "/");

    QSignalBlocker blocker(tree_);

    for (QTreeWidgetItemIterator it(tree_); *it; ++it) {
        if ((*it)->data(0, Qt::UserRole).toString() == path_edit_->text()) {
            tree_->setCurrentItem(*it);

            for (auto parent = (*it)->parent(); parent; parent = parent->parent())
                parent->setExpanded(true);

            tree_->scrollToItem(*it);
            break;
        }
    }

    RefreshTable();
}

void MainWindow::OpenSelected() {
    auto name = SelectedName().toStdString();
    auto entry = fs_.GetDirectory(current_path_)->Find(name);

    if (!entry)
        return;

    if (entry->directory) {
        OpenDirectory(current_path_ == "/" ? "/" + name : current_path_ + "/" + name);
    } else {
        auto path = QString::fromStdString(entry->file->GetRealPath().u8string());

        if (!entry->file->IsAvailable() ||
            !QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть физический файл");
        }
    }
}

void MainWindow::GoUp() {
    if (current_path_ == "/")
        return;

    auto pos = current_path_.find_last_of('/');
    OpenDirectory(pos == 0 ? "/" : current_path_.substr(0, pos));
}

void MainWindow::CreateFolder() {
    QInputDialog dialog(this);
    dialog.setWindowTitle("Создание папки");
    dialog.setLabelText("Имя новой папки:");
    dialog.setOkButtonText("Создать");
    dialog.setCancelButtonText("Отмена");

    if (!dialog.exec())
        return;

    try {
        fs_.CreateFolder(current_path_, dialog.textValue().toStdString());
        RefreshTree();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::AttachFiles() {
    QFileDialog dialog(this);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setWindowTitle("Прикрепление файлов");
    dialog.setFileMode(QFileDialog::ExistingFiles);
    dialog.setNameFilter("Все файлы (*)");
    dialog.setLabelText(QFileDialog::Accept, "Прикрепить");
    dialog.setLabelText(QFileDialog::Reject, "Отмена");

    if (!dialog.exec())
        return;

    for (const auto& path : dialog.selectedFiles()) {
        QInputDialog name_dialog(this);
        name_dialog.setWindowTitle("Прикрепить как");
        name_dialog.setLabelText(
            "Физический файл:\n" + path +
            "\n\nИмя виртуального файла:"
        );
        name_dialog.setTextValue(QFileInfo(path).fileName());
        name_dialog.setOkButtonText("Прикрепить");
        name_dialog.setCancelButtonText("Отмена");
        name_dialog.resize(500, 150);

        while (name_dialog.exec()) {
            try {
                fs_.AttachFile(
                    current_path_,
                    std::filesystem::u8path(path.toStdString()),
                    name_dialog.textValue().toStdString()
                );
                break;
            } catch (const std::exception& e) {
                QMessageBox::warning(
                    this, "Ошибка", QString::fromUtf8(e.what())
                );
            }
        }
    }

    RefreshTable();
}

void MainWindow::RenameSelected() {
    auto name = SelectedName();

    QInputDialog dialog(this);
    dialog.setWindowTitle("Переименование");
    dialog.setLabelText("Новое имя:");
    dialog.setTextValue(name);
    dialog.setOkButtonText("Переименовать");
    dialog.setCancelButtonText("Отмена");

    if (!dialog.exec())
        return;

    try {
        fs_.Rename(current_path_, name.toStdString(), dialog.textValue().toStdString());
        RefreshTree();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::MoveSelected() {
    auto name = SelectedName();
    auto source = QString::fromStdString(current_path_);
    auto selected = source == "/" ? "/" + name : source + "/" + name;

    QStringList destinations;

    for (QTreeWidgetItemIterator it(tree_); *it; ++it) {
        auto path = (*it)->data(0, Qt::UserRole).toString();

        if (path != source && path != selected && !path.startsWith(selected + "/"))
            destinations.append(path);
    }

    if (destinations.isEmpty()) {
        QMessageBox::information(this, "Перемещение", "Нет доступных директорий");
        return;
    }

    QInputDialog dialog(this);
    dialog.setWindowTitle("Перемещение");
    dialog.setLabelText("Директория назначения:");
    dialog.setComboBoxItems(destinations);
    dialog.setTextValue(destinations.first());
    dialog.setOkButtonText("Переместить");
    dialog.setCancelButtonText("Отмена");

    if (!dialog.exec())
        return;

    try {
        fs_.Move(current_path_, name.toStdString(), dialog.textValue().toStdString());
        RefreshTree();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::RemoveSelected() {
    auto name = SelectedName();

    QMessageBox dialog(QMessageBox::Question, "Удаление",
        QString("Удалить «%1»?\nФизические файлы не будут удалены.").arg(name),
        QMessageBox::Yes | QMessageBox::No, this);

    dialog.button(QMessageBox::Yes)->setText("Удалить");
    dialog.button(QMessageBox::No)->setText("Отмена");
    dialog.setDefaultButton(QMessageBox::No);

    if (dialog.exec() != QMessageBox::Yes)
        return;

    try {
        fs_.Remove(current_path_, name.toStdString());
        RefreshTree();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::SearchFiles() {
    QDialog dialog(this);
    dialog.setWindowTitle("Поиск файлов");
    dialog.resize(750, 500);

    auto layout = new QVBoxLayout(&dialog);
    auto controls = new QHBoxLayout();

    auto input = new QLineEdit();
    input->setPlaceholderText("Точное имя файла");

    auto algorithm = new QComboBox();
    algorithm->addItems({"Линейный поиск", "Индексированный поиск"});
    algorithm->setCurrentIndex(1);

    auto find = new QPushButton("Найти");
    auto close = new QPushButton("Закрыть");
    auto results = new QListWidget();
    auto info = new QLabel("Введите имя файла");

    controls->addWidget(input, 1);
    controls->addWidget(algorithm);
    controls->addWidget(find);

    layout->addLayout(controls);
    layout->addWidget(results);
    layout->addWidget(info);
    layout->addWidget(close);

    connect(find, &QPushButton::clicked, &dialog, [&]() {
        if (input->text().isEmpty())
            return;

        results->clear();
        QStringList found;

        auto collect = [&](const std::string& path) {
            found.append(QString::fromStdString(path));
        };

        QElapsedTimer timer;
        timer.start();

        auto name = input->text().toStdString();

        try {
            if (algorithm->currentIndex() == 0) {
                fs_.SearchLinear(name, collect);
            } else {
                auto paths = fs_.SearchIndexed(name);
                if (paths)
                    paths->ForEach(collect);
            }
        } catch (const std::exception& e) {
            QMessageBox::warning(&dialog, "Ошибка", QString::fromUtf8(e.what()));
            return;
        }

        double time = timer.nsecsElapsed() / 1000.0;

        results->addItems(found);
        info->setText(QString("Найдено: %1 | Время: %2 мкс")
                      .arg(found.size()).arg(time, 0, 'f', 3));
    });

    connect(results, &QListWidget::itemDoubleClicked, &dialog,
            [&](QListWidgetItem* item) {
        auto path = item->text().toStdString();
        auto pos = path.find_last_of('/');

        OpenDirectory(pos == 0 ? "/" : path.substr(0, pos));

        for (int row = 0; row < table_->rowCount(); ++row) {
            if (table_->item(row, 0)->text().toStdString() == path.substr(pos + 1)) {
                table_->selectRow(row);
                table_->scrollToItem(table_->item(row, 0));
                break;
            }
        }

        dialog.accept();
    });

    connect(close, &QPushButton::clicked, &dialog, &QDialog::reject);

    dialog.exec();
}

void MainWindow::FillDemo() {
    fs_.CreateFolder("/", "Документы");
    fs_.CreateFolder("/", "Исходники");
    fs_.CreateFolder("/", "Тесты");
    fs_.CreateFolder("/", "Архив");

    fs_.CreateFolder("/Исходники", "GUI");
    fs_.CreateFolder("/Исходники", "Ядро");

    fs_.AttachFile("/Документы", "CMakeLists.txt");

    fs_.AttachFile("/Исходники/GUI", "gui/main.cpp");
    fs_.AttachFile("/Исходники/GUI", "gui/main_window.cpp");
    fs_.AttachFile("/Исходники/GUI", "gui/main_window.h");

    fs_.AttachFile("/Исходники/Ядро", "main/main.cpp");
    fs_.AttachFile("/Исходники/Ядро", "filesystem/virtual_filesystem.h");
    fs_.AttachFile("/Исходники/Ядро", "tree_lib/ternary_tree.h");

    fs_.AttachFile("/Тесты", "tests/search/search_tests.cpp");

    fs_.AttachFile("/Архив", "benchmarks/main.cpp");
    fs_.AttachFile("/Архив", "CMakeLists.txt");
}
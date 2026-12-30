#include "MainWindow.h"

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileSystemModel>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QTableView>
#include <QHeaderView>
#include <QDir>
#include <QDirIterator>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDesktopServices>
#include <QUrl>
#include <QLineEdit>
#include <QAbstractItemView>
#include <QTimer>
#include <QFont>
#include <QMenu>
#include <QAction>
#include <QInputDialog>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFile>
#include <QStorageInfo>
#include <QProgressBar>
#include <QFrame>
#include <QTabBar>
#include <QComboBox>
#include <QSettings>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <limits>

namespace
{
    QString formatFileSize(qint64 bytes)
    {
        if (bytes < 1024)
            return QString::number(bytes) + " B";

        double size = bytes / 1024.0;

        if (size < 1024)
            return QString::number(size, 'f', 1) + " KB";

        size /= 1024.0;

        if (size < 1024)
            return QString::number(size, 'f', 1) + " MB";

        size /= 1024.0;

        return QString::number(size, 'f', 2) + " GB";
    }

    bool copyDirectoryContents(const QString &sourcePath,
                               const QString &destinationPath)
    {
        QDir source(sourcePath);
        if (!source.exists())
            return false;

        QDir destination;
        if (!destination.mkpath(destinationPath))
            return false;

        const QFileInfoList entries = source.entryInfoList(
            QDir::NoDotAndDotDot | QDir::AllEntries);

        for (const QFileInfo &entry : entries)
        {
            const QString sourceEntry = entry.absoluteFilePath();
            const QString destinationEntry =
                destinationPath + QDir::separator() + entry.fileName();

            if (entry.isSymLink())
            {
                if (!QFile::link(entry.symLinkTarget(), destinationEntry))
                    return false;
            }
            else if (entry.isDir())
            {
                if (!copyDirectoryContents(sourceEntry, destinationEntry))
                    return false;
            }
            else if (!QFile::copy(sourceEntry, destinationEntry))
            {
                return false;
            }
        }

        return true;
    }

    bool copyPath(const QString &sourcePath,
                  const QString &destinationPath)
    {
        QFileInfo sourceInfo(sourcePath);
        if (sourceInfo.isDir())
            return copyDirectoryContents(sourcePath, destinationPath);

        return QFile::copy(sourcePath, destinationPath);
    }
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      fileModel(nullptr),
      searchResultsModel(nullptr),
      fileView(nullptr),
      currentLocation(nullptr),
      searchStatus(nullptr),
      storagePanel(nullptr),
      storageLayout(nullptr),
      folderTabs(nullptr),
      favouritesLayout(nullptr),
      sortCombo(nullptr),
      filterCombo(nullptr),
      descendingSort(false),
      pathEdit(nullptr),
      searchEdit(nullptr),
      backButton(nullptr),
      forwardButton(nullptr),
      searchTimer(nullptr),
      historyIndex(-1),
      searchGeneration(0)
{
    setWindowTitle("ARC — Advanced Repository Control");
    resize(1350, 850);
    setMinimumSize(1050, 700);

    // Main application container
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Global background
    centralWidget->setStyleSheet(
        "background-color: #111820;"
        "color: #E7EFF1;"
    );

    // --------------------------------------------------
    // APPLICATION HEADER — SPANS THE ENTIRE WINDOW
    // --------------------------------------------------

    QWidget *header = new QWidget();

    header->setFixedHeight(85);

    header->setStyleSheet(
        "background-color: #111820;"
        "border-bottom: 1px solid #263A40;"
    );

    QHBoxLayout *headerLayout = new QHBoxLayout(header);

    headerLayout->setContentsMargins(28, 10, 28, 10);
    headerLayout->setSpacing(18);

    QLabel *arcLogo = new QLabel("ARC");

    QFont logoFont;
    logoFont.setStyleHint(QFont::Monospace);
    logoFont.setWeight(QFont::Bold);
    logoFont.setPointSize(25);
    logoFont.setLetterSpacing(QFont::AbsoluteSpacing, 4);

    arcLogo->setFont(logoFont);

    arcLogo->setStyleSheet(
        "color: #55D6C2;"
        "border: none;"
    );

    QLabel *arcSubtitle = new QLabel(
        "ADVANCED REPOSITORY CONTROL"
    );

    arcSubtitle->setStyleSheet(
        "font-size: 10px;"
        "font-weight: bold;"
        "letter-spacing: 2px;"
        "color: #829398;"
        "border: none;"
    );

    headerLayout->addWidget(arcLogo);
    headerLayout->addWidget(arcSubtitle);
    headerLayout->addStretch();

    rootLayout->addWidget(header);

    // --------------------------------------------------
    // MAIN BODY
    // --------------------------------------------------

    QWidget *body = new QWidget();

    QHBoxLayout *mainLayout = new QHBoxLayout(body);

    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --------------------------------------------------
    // SIDEBAR
    // --------------------------------------------------

    QWidget *sidebar = new QWidget();

    sidebar->setFixedWidth(225);

    sidebar->setStyleSheet(
        "background-color: #111820;"
        "border-right: 1px solid #263A40;"
    );

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);

    // More breathing room above the operator identity
    sidebarLayout->setContentsMargins(18, 40, 18, 20);
    sidebarLayout->setSpacing(7);

    QString userName = QDir::home().dirName();

    QLabel *operatorName = new QLabel(userName);

    operatorName->setStyleSheet(
        "font-size: 18px;"
        "font-weight: 600;"
        "color: #E7EFF1;"
        "border: none;"
    );

    QLabel *operatorRole = new QLabel("OPERATOR");

    operatorRole->setStyleSheet(
        "font-size: 10px;"
        "font-weight: bold;"
        "letter-spacing: 2px;"
        "color: #55D6C2;"
        "border: none;"
    );

    sidebarLayout->addWidget(operatorName);
    sidebarLayout->addWidget(operatorRole);

    sidebarLayout->addSpacing(20);

    // Sidebar divider
    QWidget *divider = new QWidget();

    divider->setFixedHeight(1);

    divider->setStyleSheet(
        "background-color: #263A40;"
        "border: none;"
    );

    sidebarLayout->addWidget(divider);
    sidebarLayout->addSpacing(14);

    QLabel *locationsHeading = new QLabel("LOCATIONS");

    locationsHeading->setStyleSheet(
        "font-size: 10px;"
        "font-weight: bold;"
        "letter-spacing: 1.5px;"
        "color: #829398;"
        "padding-left: 9px;"
        "border: none;"
    );

    sidebarLayout->addWidget(locationsHeading);
    sidebarLayout->addSpacing(5);

    // File system model
    fileModel = new QFileSystemModel(this);

    fileModel->setFilter(
        QDir::AllEntries | QDir::NoDotAndDotDot
    );

    fileModel->setRootPath(QDir::homePath());

    // Search results model
    searchResultsModel = new QStandardItemModel(this);

    searchResultsModel->setHorizontalHeaderLabels({
        "Name",
        "Type",
        "Size",
        "Modified",
        "Location"
    });

    // Sidebar locations
    QStringList locations = {
        "Home",
        "Desktop",
        "Documents",
        "Downloads",
        "Pictures",
        "Music",
        "Videos"
    };

    for (const QString &location : locations)
    {
        QPushButton *button = new QPushButton(location);

        button->setCursor(Qt::PointingHandCursor);

        button->setStyleSheet(
            "QPushButton {"
            "background-color: transparent;"
            "color: #C5D2D5;"
            "border: none;"
            "border-radius: 5px;"
            "text-align: left;"
            "padding: 9px 11px;"
            "font-size: 13px;"
            "}"
            "QPushButton:hover {"
            "background-color: #263A40;"
            "color: #55D6C2;"
            "}"
        );

        sidebarLayout->addWidget(button);

        QString path;

        if (location == "Home")
        {
            path = QDir::homePath();
        }
        else
        {
            QStandardPaths::StandardLocation standardLocation;

            if (location == "Desktop")
                standardLocation = QStandardPaths::DesktopLocation;
            else if (location == "Documents")
                standardLocation = QStandardPaths::DocumentsLocation;
            else if (location == "Downloads")
                standardLocation = QStandardPaths::DownloadLocation;
            else if (location == "Pictures")
                standardLocation = QStandardPaths::PicturesLocation;
            else if (location == "Music")
                standardLocation = QStandardPaths::MusicLocation;
            else
                standardLocation = QStandardPaths::MoviesLocation;

            path = QStandardPaths::writableLocation(
                standardLocation
            );
        }

        connect(button, &QPushButton::clicked,
                this, [this, path]()
        {
            navigateTo(path);
        });
    }

    // Favourites: saved folder shortcuts
    sidebarLayout->addSpacing(14);
    QLabel *favouritesHeading = new QLabel("FAVOURITES");
    favouritesHeading->setStyleSheet(
        "font-size: 10px; font-weight: bold; letter-spacing: 1.5px; "
        "color: #829398; padding-left: 9px; border: none;"
    );
    sidebarLayout->addWidget(favouritesHeading);

    QPushButton *bookmarkButton = new QPushButton("+  Bookmark current folder");
    bookmarkButton->setCursor(Qt::PointingHandCursor);
    bookmarkButton->setStyleSheet(
        "QPushButton { background: transparent; color: #55D6C2; border: 1px dashed #304047; "
        "border-radius: 5px; text-align: left; padding: 8px; font-size: 11px; }"
        "QPushButton:hover { background: #1B292E; }"
    );
    sidebarLayout->addWidget(bookmarkButton);

    favouritesLayout = new QVBoxLayout();
    favouritesLayout->setContentsMargins(0, 0, 0, 0);
    favouritesLayout->setSpacing(2);
    sidebarLayout->addLayout(favouritesLayout);
    connect(bookmarkButton, &QPushButton::clicked,
            this, &MainWindow::addFavourite);
    updateFavourites();

    sidebarLayout->addStretch();

    QLabel *sidebarFooter = new QLabel("ARC  /  FILE MANAGER");

    sidebarFooter->setStyleSheet(
        "font-size: 9px;"
        "letter-spacing: 1px;"
        "color: #71858A;"
        "border: none;"
    );

    sidebarLayout->addWidget(sidebarFooter);

    // --------------------------------------------------
    // WORKSPACE
    // --------------------------------------------------

    QWidget *workspace = new QWidget();

    workspace->setStyleSheet(
        "background-color: #111820;"
    );

    QVBoxLayout *workspaceLayout = new QVBoxLayout(workspace);

    workspaceLayout->setContentsMargins(30, 28, 30, 26);
    workspaceLayout->setSpacing(15);

    currentLocation = new QLabel("Home");

    currentLocation->setStyleSheet(
        "font-size: 21px;"
        "font-weight: 600;"
        "color: #E7EFF1;"
        "border: none;"
    );

    workspaceLayout->addWidget(currentLocation);

    // Folder tabs share the same file view while keeping separate locations.
    folderTabs = new QTabBar();
    folderTabs->setTabsClosable(false);
    folderTabs->setExpanding(false);
    folderTabs->setMovable(false);
    folderTabs->setStyleSheet(
        "QTabBar::tab { background: #1B292E; color: #9BAEB3; padding: 8px 15px; "
        "margin-right: 4px; border: 1px solid #304047; border-bottom: none; }"
        "QTabBar::tab:selected { background: #263A40; color: #55D6C2; }"
    );
    folderTabs->addTab("Home");
    installTabCloseButton(0);
    workspaceLayout->addWidget(folderTabs);

    connect(folderTabs, &QTabBar::currentChanged,
            this, &MainWindow::switchTab);
    connect(folderTabs, &QTabBar::tabCloseRequested,
            this, &MainWindow::closeTab);

    // --------------------------------------------------
    // NAVIGATION TOOLBAR
    // --------------------------------------------------

    QHBoxLayout *toolbarLayout = new QHBoxLayout();

    toolbarLayout->setSpacing(8);

    backButton = new QPushButton("<");
    forwardButton = new QPushButton(">");

    QPushButton *upButton = new QPushButton("Up");
    QPushButton *refreshButton = new QPushButton("Refresh");
    QPushButton *newTabButton = new QPushButton("+ Tab");
    QPushButton *newWindowButton = new QPushButton("New Window");

    QString buttonStyle =
        "QPushButton {"
        "background-color: #1B292E;"
        "color: #55D6C2;"
        "border: 1px solid #304047;"
        "border-radius: 5px;"
        "padding: 8px 12px;"
        "font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "background-color: #263A40;"
        "}"
        "QPushButton:disabled {"
        "color: #526267;"
        "background-color: #151E23;"
        "}";

    backButton->setStyleSheet(buttonStyle);
    forwardButton->setStyleSheet(buttonStyle);
    upButton->setStyleSheet(buttonStyle);
    refreshButton->setStyleSheet(buttonStyle);
    newTabButton->setStyleSheet(buttonStyle);
    newWindowButton->setStyleSheet(buttonStyle);

    pathEdit = new QLineEdit();

    pathEdit->setPlaceholderText("Enter folder path...");

    pathEdit->setStyleSheet(
        "QLineEdit {"
        "background-color: #1B292E;"
        "color: #E7EFF1;"
        "border: 1px solid #304047;"
        "border-radius: 5px;"
        "padding: 8px;"
        "font-size: 12px;"
        "}"
        "QLineEdit:focus {"
        "border: 1px solid #55D6C2;"
        "}"
    );

    toolbarLayout->addWidget(backButton);
    toolbarLayout->addWidget(forwardButton);
    toolbarLayout->addWidget(upButton);
    toolbarLayout->addWidget(pathEdit, 1);
    toolbarLayout->addWidget(refreshButton);
    toolbarLayout->addWidget(newTabButton);
    toolbarLayout->addWidget(newWindowButton);

    workspaceLayout->addLayout(toolbarLayout);
    connect(newTabButton, &QPushButton::clicked,
            this, &MainWindow::addTab);
    connect(newWindowButton, &QPushButton::clicked, this, []()
    {
        MainWindow *window = new MainWindow();
        window->setAttribute(Qt::WA_DeleteOnClose);
        window->show();
    });

    // --------------------------------------------------
    // SEARCH
    // --------------------------------------------------

    searchEdit = new QLineEdit();

    searchEdit->setPlaceholderText(
        "Search this folder and its subfolders..."
    );

    searchEdit->setClearButtonEnabled(true);

    searchEdit->setStyleSheet(
        "QLineEdit {"
        "background-color: #1B292E;"
        "color: #E7EFF1;"
        "border: 1px solid #304047;"
        "border-radius: 5px;"
        "padding: 10px;"
        "font-size: 12px;"
        "}"
        "QLineEdit:focus {"
        "border: 1px solid #55D6C2;"
        "}"
    );

    workspaceLayout->addWidget(searchEdit);

    searchStatus = new QLabel(
        "Search within the current location."
    );

    searchStatus->setStyleSheet(
        "font-size: 10px;"
        "color: #829398;"
        "border: none;"
    );

    workspaceLayout->addWidget(searchStatus);

    // --------------------------------------------------
    // STORAGE INFORMATION
    // --------------------------------------------------

    storagePanel = new QWidget();
    storagePanel->setStyleSheet(
        "QWidget { background-color: #1B292E; color: #E7EFF1; "
        "border: 1px solid #304047; border-radius: 5px; }"
    );
    storageLayout = new QVBoxLayout(storagePanel);
    storageLayout->setContentsMargins(12, 9, 12, 9);
    storageLayout->setSpacing(7);
    workspaceLayout->addWidget(storagePanel);

    // Sorting and file-type filtering controls.
    QHBoxLayout *viewControls = new QHBoxLayout();
    viewControls->setSpacing(8);
    QLabel *sortLabel = new QLabel("SORT BY");
    sortLabel->setStyleSheet("color: #829398; font-size: 10px; font-weight: bold; border: none;");
    sortCombo = new QComboBox();
    sortCombo->addItems({"Name", "Size", "File type", "Date modified"});
    sortCombo->setStyleSheet(
        "QComboBox { background: #1B292E; color: #E7EFF1; border: 1px solid #304047; "
        "border-radius: 4px; padding: 6px 9px; min-width: 115px; }"
        "QComboBox QAbstractItemView { background: #1B292E; color: #E7EFF1; selection-background-color: #28564F; }"
    );
    QPushButton *orderButton = new QPushButton("Ascending");
    orderButton->setStyleSheet(buttonStyle);
    filterCombo = new QComboBox();
    filterCombo->addItems({"All file types", "Images", "Documents", "Audio", "Video", "Archives"});
    filterCombo->setStyleSheet(sortCombo->styleSheet());
    viewControls->addWidget(sortLabel);
    viewControls->addWidget(sortCombo);
    viewControls->addWidget(orderButton);
    viewControls->addStretch();
    QLabel *filterLabel = new QLabel("FILTER");
    filterLabel->setStyleSheet("color: #829398; font-size: 10px; font-weight: bold; border: none;");
    viewControls->addWidget(filterLabel);
    viewControls->addWidget(filterCombo);
    workspaceLayout->addLayout(viewControls);

    connect(sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::applySorting);
    connect(orderButton, &QPushButton::clicked, this, [this, orderButton]()
    {
        descendingSort = !descendingSort;
        orderButton->setText(descendingSort ? "Descending" : "Ascending");
        applySorting();
    });
    connect(filterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::applyFilter);

    // Search delay: avoids starting a scan for every keystroke
    searchTimer = new QTimer(this);

    searchTimer->setSingleShot(true);
    searchTimer->setInterval(400);

    // --------------------------------------------------
    // FILE TABLE
    // --------------------------------------------------

    fileView = new QTableView();

    fileView->setModel(fileModel);

    fileView->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    fileView->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    fileView->setSortingEnabled(true);

    fileView->verticalHeader()->hide();

    fileView->horizontalHeader()->setStretchLastSection(true);

    fileView->setColumnWidth(0, 330);
    fileView->setColumnWidth(1, 110);
    fileView->setColumnWidth(2, 160);
    fileView->setColumnWidth(3, 190);

    fileView->setAlternatingRowColors(true);

    fileView->setStyleSheet(
        "QTableView {"
        "background-color: #182329;"
        "alternate-background-color: #1B292E;"
        "color: #E7EFF1;"
        "gridline-color: #263A40;"
        "border: 1px solid #263A40;"
        "border-radius: 5px;"
        "selection-background-color: #28564F;"
        "selection-color: #FFFFFF;"
        "font-size: 12px;"
        "}"
        "QHeaderView::section {"
        "background-color: #1B292E;"
        "color: #55D6C2;"
        "padding: 10px;"
        "border: none;"
        "font-size: 11px;"
        "font-weight: bold;"
        "}"
    );

    workspaceLayout->addWidget(fileView);

    // Keep file actions in a right-click menu to preserve the clean interface.
    fileView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(fileView, &QTableView::customContextMenuRequested,
            this, &MainWindow::showContextMenu);

    // --------------------------------------------------
    // CONNECTIONS
    // --------------------------------------------------

    connect(backButton, &QPushButton::clicked,
            this, &MainWindow::goBack);

    connect(forwardButton, &QPushButton::clicked,
            this, &MainWindow::goForward);

    connect(upButton, &QPushButton::clicked,
            this, &MainWindow::goUp);

    connect(refreshButton, &QPushButton::clicked,
            this, &MainWindow::refreshView);

    connect(pathEdit, &QLineEdit::returnPressed,
            this, [this]()
    {
        navigateTo(pathEdit->text());
    });

    // Search input
    connect(searchEdit, &QLineEdit::textChanged,
            this, [this](const QString &text)
    {
        ++searchGeneration;
        searchTimer->stop();

        if (text.trimmed().isEmpty())
        {
            showNormalView();
            searchStatus->setText(
                "Search within the current location."
            );
        }
        else
        {
            searchResultsModel->clear();

            searchResultsModel->setHorizontalHeaderLabels({
                "Name",
                "Type",
                "Size",
                "Modified",
                "Location"
            });

            fileView->setModel(searchResultsModel);

            searchStatus->setText("Preparing search...");

            searchTimer->start();
        }
    });

    connect(searchTimer, &QTimer::timeout,
            this, &MainWindow::startSearch);

    // Double-click behaviour
    connect(fileView, &QTableView::doubleClicked,
            this, [this](const QModelIndex &index)
    {
        if (fileView->model() == searchResultsModel)
        {
            QString path = searchResultsModel
                ->item(index.row(), 0)
                ->data(Qt::UserRole)
                .toString();

            QFileInfo info(path);

            if (info.isDir())
                navigateTo(path);
            else
                QDesktopServices::openUrl(
                    QUrl::fromLocalFile(path)
                );
        }
        else
        {
            QFileInfo info = fileModel->fileInfo(index);

            if (info.isDir())
                navigateTo(info.absoluteFilePath());
            else
                QDesktopServices::openUrl(
                    QUrl::fromLocalFile(
                        info.absoluteFilePath()
                    )
                );
        }
    });

    // Assemble body
    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(workspace);

    rootLayout->addWidget(body);

    // Initial directory
    navigateTo(QDir::homePath());
}

// --------------------------------------------------
// TABS, FAVOURITES, SORTING AND PROPERTIES
// --------------------------------------------------

void MainWindow::installTabCloseButton(int index)
{
    if (!folderTabs || index < 0 || index >= folderTabs->count())
        return;

    // Keep the only remaining tab open; close controls appear only with 2+ tabs.
    if (folderTabs->count() <= 1)
    {
        QWidget *existingButton = folderTabs->tabButton(index, QTabBar::RightSide);
        folderTabs->setTabButton(index, QTabBar::RightSide, nullptr);
        if (existingButton)
            existingButton->deleteLater();
        return;
    }

    if (folderTabs->tabButton(index, QTabBar::RightSide))
        return;

    QPushButton *closeButton = new QPushButton(QString::fromUtf8("×"), folderTabs);
    closeButton->setFixedSize(22, 22);
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setToolTip("Close tab");
    closeButton->setStyleSheet(
        "QPushButton { background: transparent; color: #829398; border: none; "
        "border-radius: 4px; font-size: 17px; font-weight: bold; padding: 0px; }"
        "QPushButton:hover { background: #3A3033; color: #FF8A8A; }"
    );

    folderTabs->setTabButton(index, QTabBar::RightSide, closeButton);

    connect(closeButton, &QPushButton::clicked, this, [this, closeButton]()
    {
        for (int tabIndex = 0; tabIndex < folderTabs->count(); ++tabIndex)
        {
            if (folderTabs->tabButton(tabIndex, QTabBar::RightSide) == closeButton)
            {
                closeTab(tabIndex);
                return;
            }
        }
    });
}

void MainWindow::addTab()
{
    const QString path = currentPath.isEmpty() ? QDir::homePath() : currentPath;
    const QFileInfo info(path);
    const QString name = info.fileName().isEmpty() ? path : info.fileName();

    const int index = folderTabs->addTab(name);
    tabPaths.insert(index, path);
    tabHistories.insert(index, QStringList{path});
    tabHistoryIndexes.insert(index, 0);
    folderTabs->setTabToolTip(index, path);
    for (int tabIndex = 0; tabIndex < folderTabs->count(); ++tabIndex)
        installTabCloseButton(tabIndex);
    folderTabs->setCurrentIndex(index);
}

void MainWindow::switchTab(int index)
{
    if (index < 0 || index >= tabPaths.size())
        return;

    if (index < tabHistories.size())
        navigationHistory = tabHistories[index];
    else
        navigationHistory = QStringList{tabPaths[index]};

    historyIndex = index < tabHistoryIndexes.size()
        ? tabHistoryIndexes[index] : navigationHistory.size() - 1;

    navigateTo(tabPaths[index], false);
    updateNavigationButtons();
}

void MainWindow::closeTab(int index)
{
    if (folderTabs->count() <= 1 || index < 0 || index >= tabPaths.size())
        return;

    folderTabs->blockSignals(true);
    folderTabs->removeTab(index);
    tabPaths.removeAt(index);
    if (index < tabHistories.size())
        tabHistories.removeAt(index);
    if (index < tabHistoryIndexes.size())
        tabHistoryIndexes.removeAt(index);

    const int nextIndex = qBound(0, folderTabs->currentIndex(), folderTabs->count() - 1);
    folderTabs->setCurrentIndex(nextIndex);
    folderTabs->blockSignals(false);
    for (int tabIndex = 0; tabIndex < folderTabs->count(); ++tabIndex)
        installTabCloseButton(tabIndex);
    switchTab(nextIndex);
}

void MainWindow::updateFavourites()
{
    while (QLayoutItem *item = favouritesLayout->takeAt(0))
    {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    QSettings settings("ARC", "Advanced Repository Control");
    const QStringList paths = settings.value("favourites").toStringList();
    for (const QString &path : paths)
    {
        if (!QFileInfo(path).isDir())
            continue;
        QPushButton *button = new QPushButton(QFileInfo(path).fileName().isEmpty() ? path : QFileInfo(path).fileName());
        button->setToolTip(path);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(
            "QPushButton { background: transparent; color: #C5D2D5; border: none; "
            "border-radius: 5px; text-align: left; padding: 7px 11px; font-size: 11px; }"
            "QPushButton:hover { background: #263A40; color: #55D6C2; }"
        );
        connect(button, &QPushButton::clicked, this, [this, path]() { navigateTo(path); });
        button->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(button, &QPushButton::customContextMenuRequested, this,
                [this, path, button](const QPoint &pos)
        {
            QMenu menu(this);
            QAction *remove = menu.addAction("Remove favourite");
            if (menu.exec(button->mapToGlobal(pos)) == remove)
                removeFavourite(path);
        });
        favouritesLayout->addWidget(button);
    }
}

void MainWindow::addFavourite()
{
    if (currentPath.isEmpty())
        return;
    QSettings settings("ARC", "Advanced Repository Control");
    QStringList paths = settings.value("favourites").toStringList();
    if (paths.contains(currentPath))
    {
        QMessageBox::information(this, "Already bookmarked", "This folder is already in Favourites.");
        return;
    }
    paths.append(currentPath);
    settings.setValue("favourites", paths);
    updateFavourites();
}

void MainWindow::removeFavourite(const QString &path)
{
    QSettings settings("ARC", "Advanced Repository Control");
    QStringList paths = settings.value("favourites").toStringList();
    paths.removeAll(path);
    settings.setValue("favourites", paths);
    updateFavourites();
}

void MainWindow::applySorting()
{
    if (!fileView || fileView->model() != fileModel)
        return;
    const int columns[] = {0, 1, 2, 3};
    const int column = columns[qBound(0, sortCombo->currentIndex(), 3)];
    fileView->sortByColumn(column, descendingSort ? Qt::DescendingOrder : Qt::AscendingOrder);
}

void MainWindow::applyFilter()
{
    if (!fileModel || fileView->model() != fileModel)
        return;
    QStringList filters;
    switch (filterCombo->currentIndex())
    {
        case 1: filters = {"*.png", "*.jpg", "*.jpeg", "*.gif", "*.bmp", "*.svg", "*.webp"}; break;
        case 2: filters = {"*.pdf", "*.doc", "*.docx", "*.txt", "*.odt", "*.rtf", "*.xls", "*.xlsx", "*.ppt", "*.pptx"}; break;
        case 3: filters = {"*.mp3", "*.wav", "*.flac", "*.ogg", "*.m4a", "*.aac"}; break;
        case 4: filters = {"*.mp4", "*.mkv", "*.avi", "*.mov", "*.webm", "*.mpeg"}; break;
        case 5: filters = {"*.zip", "*.tar", "*.gz", "*.7z", "*.rar", "*.bz2", "*.xz"}; break;
        default: break;
    }
    fileModel->setNameFilterDisables(false);
    fileModel->setNameFilters(filters);
}

void MainWindow::showPropertiesSelected()
{
    const QString path = selectedPath();
    if (path.isEmpty())
        return;

    const QFileInfo info(path);
    QString sizeText;
    QString itemText;

    if (info.isDir())
    {
        quint64 totalBytes = 0;
        quint64 fileCount = 0;
        quint64 folderCount = 0;

        const QFileInfoList directItems = QDir(path).entryInfoList(
            QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
        const quint64 directCount = static_cast<quint64>(directItems.size());

        QDirIterator iterator(
            path,
            QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
            QDirIterator::Subdirectories);

        while (iterator.hasNext())
        {
            const QFileInfo entry = iterator.nextFileInfo();
            if (entry.isSymLink())
                continue;

            if (entry.isDir())
                ++folderCount;
            else if (entry.isFile())
            {
                ++fileCount;
                totalBytes += static_cast<quint64>(qMax<qint64>(0, entry.size()));
            }
        }

        sizeText = formatFileSize(static_cast<qint64>(qMin<quint64>(
            totalBytes, static_cast<quint64>(std::numeric_limits<qint64>::max()))));
        itemText = QString("%1 direct items · %2 files · %3 folders (including subfolders)")
            .arg(directCount).arg(fileCount).arg(folderCount);
    }
    else
    {
        sizeText = formatFileSize(info.size());
        itemText = "Not applicable";
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Properties — " + info.fileName());
    dialog.setMinimumSize(590, 430);
    dialog.resize(640, 470);
    dialog.setStyleSheet(
        "QDialog { background: #111820; color: #E7EFF1; }"
        "QLabel { color: #DCE7E9; font-size: 12px; }"
        "QLabel#propertyHeading { color: #55D6C2; font-size: 17px; font-weight: 600; }"
        "QLabel#propertyValue { color: #E7EFF1; background: #1B292E; border: 1px solid #304047; "
        "border-radius: 5px; padding: 9px 11px; }"
        "QDialogButtonBox QPushButton { background: #1B292E; color: #55D6C2; "
        "border: 1px solid #304047; border-radius: 5px; padding: 8px 18px; min-width: 75px; }"
        "QDialogButtonBox QPushButton:hover { background: #263A40; }"
    );

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(16);

    QLabel *heading = new QLabel(info.fileName());
    heading->setObjectName("propertyHeading");
    heading->setWordWrap(true);
    layout->addWidget(heading);

    QLabel *subheading = new QLabel(info.isDir() ? "FOLDER DETAILS" : "FILE DETAILS");
    subheading->setStyleSheet("color: #829398; font-size: 10px; font-weight: bold; letter-spacing: 1px;");
    layout->addWidget(subheading);

    QFormLayout *form = new QFormLayout();
    form->setHorizontalSpacing(22);
    form->setVerticalSpacing(12);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    auto addProperty = [form](const QString &label, const QString &value)
    {
        QLabel *valueLabel = new QLabel(value);
        valueLabel->setObjectName("propertyValue");
        valueLabel->setWordWrap(true);
        valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        form->addRow(label, valueLabel);
    };

    addProperty("Location", info.absolutePath());
    addProperty("Type", info.isDir() ? "Folder" :
        (info.suffix().isEmpty() ? "File" : info.suffix().toUpper() + " file"));
    addProperty("Total size", sizeText);
    addProperty("Items", itemText);
    addProperty("Modified", info.lastModified().toString("yyyy-MM-dd hh:mm:ss"));

    const QString permissions = QString("%1%2%3")
        .arg(info.isReadable() ? "Read " : "")
        .arg(info.isWritable() ? "Write " : "")
        .arg(info.isExecutable() ? "Execute" : "");
    addProperty("Permissions", permissions.isEmpty() ? "None reported" : permissions.trimmed());

    layout->addLayout(form);
    layout->addStretch();

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    layout->addWidget(buttons);

    dialog.exec();
}

// --------------------------------------------------
// DIRECTORY NAVIGATION
// --------------------------------------------------

void MainWindow::navigateTo(
    const QString &path,
    bool addToHistory)
{
    QFileInfo info(path);

    if (!info.exists() || !info.isDir())
    {
        pathEdit->setText(currentPath);
        return;
    }

    QString cleanPath = QDir::cleanPath(
        info.absoluteFilePath()
    );

    if (addToHistory)
    {
        while (navigationHistory.size() > historyIndex + 1)
            navigationHistory.removeLast();

        if (navigationHistory.isEmpty() ||
            navigationHistory.last() != cleanPath)
        {
            navigationHistory.append(cleanPath);
            historyIndex = navigationHistory.size() - 1;
        }
    }

    searchTimer->stop();
    ++searchGeneration;

    searchEdit->blockSignals(true);
    searchEdit->clear();
    searchEdit->blockSignals(false);

    currentPath = cleanPath;

    if (folderTabs && folderTabs->currentIndex() >= 0)
    {
        const int tabIndex = folderTabs->currentIndex();
        if (tabPaths.size() <= tabIndex)
            tabPaths.resize(tabIndex + 1);
        tabPaths[tabIndex] = cleanPath;
        if (tabHistories.size() <= tabIndex)
        {
            tabHistories.resize(tabIndex + 1);
            tabHistoryIndexes.resize(tabIndex + 1);
        }
        if (addToHistory)
        {
            tabHistories[tabIndex] = navigationHistory;
            tabHistoryIndexes[tabIndex] = historyIndex;
        }
        QString tabName = info.fileName().isEmpty() ? cleanPath : info.fileName();
        folderTabs->setTabText(tabIndex, tabName);
        folderTabs->setTabToolTip(tabIndex, cleanPath);
    }

    showNormalView();

    fileModel->setRootPath(cleanPath);

    fileView->setRootIndex(
        fileModel->index(cleanPath)
    );

    pathEdit->setText(cleanPath);

    currentLocation->setText(
        cleanPath == QDir::homePath()
            ? "Home"
            : (info.fileName().isEmpty()
                ? cleanPath
                : info.fileName())
    );

    searchStatus->setText(
        "Search within the current location."
    );

    updateNavigationButtons();
    updateStorageInfo();
}

void MainWindow::goBack()
{
    if (historyIndex > 0)
    {
        historyIndex--;

        navigateTo(
            navigationHistory[historyIndex],
            false
        );
        const int tabIndex = folderTabs->currentIndex();
        if (tabIndex >= 0 && tabIndex < tabHistories.size())
        {
            tabHistories[tabIndex] = navigationHistory;
            tabHistoryIndexes[tabIndex] = historyIndex;
        }
        updateNavigationButtons();
    }
}

void MainWindow::goForward()
{
    if (historyIndex < navigationHistory.size() - 1)
    {
        historyIndex++;

        navigateTo(
            navigationHistory[historyIndex],
            false
        );
        const int tabIndex = folderTabs->currentIndex();
        if (tabIndex >= 0 && tabIndex < tabHistories.size())
        {
            tabHistories[tabIndex] = navigationHistory;
            tabHistoryIndexes[tabIndex] = historyIndex;
        }
        updateNavigationButtons();
    }
}

void MainWindow::goUp()
{
    QDir directory(currentPath);

    if (directory.cdUp())
        navigateTo(directory.absolutePath());
}

void MainWindow::refreshView()
{
    fileModel->setRootPath(QString());
    fileModel->setRootPath(currentPath);

    fileView->setRootIndex(
        fileModel->index(currentPath)
    );

    updateStorageInfo();
}

void MainWindow::updateNavigationButtons()
{
    backButton->setEnabled(historyIndex > 0);

    forwardButton->setEnabled(
        historyIndex < navigationHistory.size() - 1
    );
}

void MainWindow::updateStorageInfo()
{
    if (!storagePanel || !storageLayout)
        return;

    // Remove the previous volume rows before rebuilding the panel.
    while (QLayoutItem *item = storageLayout->takeAt(0))
    {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    QLabel *heading = new QLabel("STORAGE");
    heading->setStyleSheet(
        "color: #55D6C2; font-size: 10px; font-weight: 700; "
        "letter-spacing: 1px; border: none; background: transparent;"
    );
    storageLayout->addWidget(heading);

    int displayedVolumes = 0;
    const QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();

    for (const QStorageInfo &volume : volumes)
    {
        if (!volume.isValid() || !volume.isReady() ||
            volume.rootPath().isEmpty() || volume.bytesTotal() <= 0)
        {
            continue;
        }

#ifdef Q_OS_LINUX
        // Linux exposes temporary filesystems and Snap loop mounts as volumes.
        // Keep real block-device mounts and omit /dev/loop* application images.
        const QString device = volume.device();
        if (!device.startsWith("/dev/") || device.startsWith("/dev/loop"))
            continue;
#endif

        const qint64 total = volume.bytesTotal();
        const qint64 free = volume.bytesFree();
        const qint64 available = volume.bytesAvailable();
        const qint64 used = qMax<qint64>(0, total - free);
        const int usedPercent = qBound(0, static_cast<int>(
            (static_cast<double>(used) / static_cast<double>(total)) * 100.0), 100);

        QString volumeName = volume.displayName().trimmed();
        if (volumeName.isEmpty())
            volumeName = volume.rootPath();
        if (volumeName == "/")
            volumeName = "System (/)";

        QWidget *volumeRow = new QWidget();
        volumeRow->setStyleSheet("background: transparent; border: none;");
        QVBoxLayout *rowLayout = new QVBoxLayout(volumeRow);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);

        QHBoxLayout *detailsLayout = new QHBoxLayout();
        detailsLayout->setContentsMargins(0, 0, 0, 0);

        QLabel *nameLabel = new QLabel(volumeName);
        nameLabel->setStyleSheet(
            "color: #E7EFF1; font-size: 11px; font-weight: 600; "
            "border: none; background: transparent;"
        );

        QLabel *capacityLabel = new QLabel(
            QString("%1 used of %2  ·  %3 available")
                .arg(formatFileSize(used), formatFileSize(total),
                     formatFileSize(available))
        );
        capacityLabel->setStyleSheet(
            "color: #9BAEB3; font-size: 10px; border: none; "
            "background: transparent;"
        );
        capacityLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        detailsLayout->addWidget(nameLabel);
        detailsLayout->addStretch();
        detailsLayout->addWidget(capacityLabel);
        rowLayout->addLayout(detailsLayout);

        QProgressBar *usageBar = new QProgressBar();
        usageBar->setRange(0, 100);
        usageBar->setValue(usedPercent);
        usageBar->setTextVisible(false);
        usageBar->setFixedHeight(7);
        usageBar->setStyleSheet(
            "QProgressBar { background-color: #304047; border: none; "
            "border-radius: 3px; }"
            "QProgressBar::chunk { background-color: #55D6C2; "
            "border-radius: 3px; }"
        );
        rowLayout->addWidget(usageBar);
        storageLayout->addWidget(volumeRow);
        ++displayedVolumes;
    }

    if (displayedVolumes == 0)
    {
        QLabel *emptyLabel = new QLabel("No accessible storage volumes found.");
        emptyLabel->setStyleSheet(
            "color: #9BAEB3; font-size: 11px; border: none; "
            "background: transparent;"
        );
        storageLayout->addWidget(emptyLabel);
    }

    storagePanel->setMaximumHeight(displayedVolumes > 1 ? 145 : 85);
}

// --------------------------------------------------
// SEARCH
// --------------------------------------------------

void MainWindow::startSearch()
{
    QString query = searchEdit->text().trimmed();
    QString root = currentPath;

    if (query.isEmpty() || root.isEmpty())
        return;

    quint64 request = searchGeneration;

    searchStatus->setText("Searching subfolders...");

    auto *watcher =
        new QFutureWatcher<QList<SearchResult>>(this);

    connect(watcher,
            &QFutureWatcher<QList<SearchResult>>::finished,
            this,
            [this, watcher, request, query, root]()
    {
        QList<SearchResult> results = watcher->result();

        if (request == searchGeneration &&
            query == searchEdit->text().trimmed() &&
            root == currentPath)
        {
            displaySearchResults(results);
        }

        watcher->deleteLater();
    });

    watcher->setFuture(
        QtConcurrent::run([root, query]()
        {
            QList<SearchResult> results;

            QDirIterator iterator(
                root,
                QDir::AllEntries | QDir::NoDotAndDotDot,
                QDirIterator::Subdirectories
            );

            while (iterator.hasNext())
            {
                QFileInfo info = iterator.nextFileInfo();

                if (!info.fileName().contains(
                        query,
                        Qt::CaseInsensitive))
                {
                    continue;
                }

                SearchResult result;

                result.name = info.fileName();
                result.path = info.absoluteFilePath();
                result.isDirectory = info.isDir();

                if (result.isDirectory)
                {
                    result.type = "Folder";
                    result.size = "—";
                }
                else
                {
                    result.type = info.suffix().isEmpty()
                        ? "File"
                        : info.suffix().toUpper();

                    result.size = formatFileSize(info.size());
                }

                result.modified = info.lastModified().toString(
                    "yyyy-MM-dd hh:mm"
                );

                results.append(result);
            }

            return results;
        })
    );
}

void MainWindow::displaySearchResults(
    const QList<SearchResult> &results)
{
    searchResultsModel->clear();

    searchResultsModel->setHorizontalHeaderLabels({
        "Name",
        "Type",
        "Size",
        "Modified",
        "Location"
    });

    for (const SearchResult &result : results)
    {
        QList<QStandardItem *> row;

        QStandardItem *nameItem =
            new QStandardItem(result.name);

        nameItem->setData(result.path, Qt::UserRole);

        row.append(nameItem);
        row.append(new QStandardItem(result.type));
        row.append(new QStandardItem(result.size));
        row.append(new QStandardItem(result.modified));
        row.append(new QStandardItem(
            QFileInfo(result.path).absolutePath()
        ));

        searchResultsModel->appendRow(row);
    }

    searchResultsModel->sort(0, Qt::AscendingOrder);

    fileView->setModel(searchResultsModel);

    fileView->setColumnWidth(0, 250);
    fileView->setColumnWidth(1, 100);
    fileView->setColumnWidth(2, 100);
    fileView->setColumnWidth(3, 160);
    fileView->setColumnWidth(4, 300);

    fileView->horizontalHeader()->setStretchLastSection(true);

    searchStatus->setText(
        QString::number(results.size()) +
        (results.size() == 1
            ? " result found."
            : " results found.")
    );
}

void MainWindow::showNormalView()
{
    fileView->setModel(fileModel);

    fileView->setRootIndex(
        fileModel->index(currentPath)
    );

    fileView->setColumnWidth(0, 330);
    fileView->setColumnWidth(1, 110);
    fileView->setColumnWidth(2, 160);
    fileView->setColumnWidth(3, 190);

    fileView->horizontalHeader()->setStretchLastSection(true);
    applySorting();
    applyFilter();
}


// --------------------------------------------------
// FILE OPERATIONS
// --------------------------------------------------

QString MainWindow::selectedPath() const
{
    if (fileView->model() != fileModel)
        return QString();

    const QModelIndex index = fileView->currentIndex();
    if (!index.isValid())
        return QString();

    return fileModel->filePath(index);
}

void MainWindow::showContextMenu(const QPoint &position)
{
    if (fileView->model() != fileModel)
        return;

    const QModelIndex clickedIndex = fileView->indexAt(position);
    if (clickedIndex.isValid())
        fileView->setCurrentIndex(clickedIndex);

    QMenu menu(this);
    QAction *newFolderAction = menu.addAction("New folder");
    QAction *renameAction = menu.addAction("Rename");
    QAction *copyAction = menu.addAction("Copy to...");
    QAction *moveAction = menu.addAction("Move to...");
    QAction *propertiesAction = menu.addAction("Properties");
    menu.addSeparator();
    QAction *deleteAction = menu.addAction("Move to Trash");

    const bool hasSelection = !selectedPath().isEmpty();
    renameAction->setEnabled(hasSelection);
    copyAction->setEnabled(hasSelection);
    moveAction->setEnabled(hasSelection);
    propertiesAction->setEnabled(hasSelection);
    deleteAction->setEnabled(hasSelection);

    QAction *chosen = menu.exec(fileView->viewport()->mapToGlobal(position));

    if (chosen == newFolderAction)
        createFolder();
    else if (chosen == renameAction)
        renameSelected();
    else if (chosen == copyAction)
        copySelected();
    else if (chosen == moveAction)
        moveSelected();
    else if (chosen == propertiesAction)
        showPropertiesSelected();
    else if (chosen == deleteAction)
        deleteSelected();
}

void MainWindow::createFolder()
{
    bool accepted = false;
    const QString name = QInputDialog::getText(
        this, "Create folder", "Folder name:",
        QLineEdit::Normal, QString(), &accepted).trimmed();

    if (!accepted || name.isEmpty())
        return;

    if (name == "." || name == ".." ||
        name.contains('/') || name.contains('\\'))
    {
        QMessageBox::warning(this, "Invalid name",
                             "Enter a folder name without path separators.");
        return;
    }

    if (QFileInfo::exists(QDir(currentPath).filePath(name)))
    {
        QMessageBox::warning(this, "Already exists",
                             "A file or folder with that name already exists.");
        return;
    }

    if (!fileModel->mkdir(fileModel->index(currentPath), name).isValid())
    {
        QMessageBox::warning(this, "Could not create folder",
                             "Check the folder permissions and try again.");
        return;
    }

    refreshView();
}

void MainWindow::renameSelected()
{
    const QString sourcePath = selectedPath();
    if (sourcePath.isEmpty())
        return;

    const QFileInfo sourceInfo(sourcePath);
    bool accepted = false;
    const QString newName = QInputDialog::getText(
        this, "Rename", "New name:",
        QLineEdit::Normal, sourceInfo.fileName(), &accepted).trimmed();

    if (!accepted || newName.isEmpty() ||
        newName == sourceInfo.fileName())
        return;

    if (newName == "." || newName == ".." ||
        newName.contains('/') || newName.contains('\\'))
    {
        QMessageBox::warning(this, "Invalid name",
                             "Enter a name without path separators.");
        return;
    }

    const QString destinationPath = sourceInfo.dir().filePath(newName);
    if (QFileInfo::exists(destinationPath))
    {
        QMessageBox::warning(this, "Already exists",
                             "An item with that name already exists.");
        return;
    }

    const bool renamed = sourceInfo.isDir()
        ? QDir().rename(sourcePath, destinationPath)
        : QFile::rename(sourcePath, destinationPath);

    if (!renamed)
    {
        QMessageBox::warning(this, "Rename failed",
                             "ARC could not rename this item. Check permissions.");
        return;
    }

    refreshView();
}

void MainWindow::copySelected()
{
    const QString sourcePath = selectedPath();
    if (sourcePath.isEmpty())
        return;

    const QString destinationFolder = QFileDialog::getExistingDirectory(
        this, "Choose destination folder", currentPath);
    if (destinationFolder.isEmpty())
        return;

    const QFileInfo sourceInfo(sourcePath);
    const QString destinationPath =
        QDir(destinationFolder).filePath(sourceInfo.fileName());

    if (QDir::cleanPath(sourcePath) == QDir::cleanPath(destinationPath))
    {
        QMessageBox::warning(this, "Invalid destination",
                             "Choose a different destination folder.");
        return;
    }

    const QString source = QDir::cleanPath(sourcePath);
    const QString target = QDir::cleanPath(destinationFolder);
    if (sourceInfo.isDir() &&
        (target == source || target.startsWith(source + '/')))
    {
        QMessageBox::warning(this, "Invalid destination",
                             "A folder cannot be copied inside itself.");
        return;
    }

    if (QFileInfo::exists(destinationPath))
    {
        QMessageBox::warning(this, "Already exists",
                             "The destination already contains an item with that name.");
        return;
    }

    if (!copyPath(sourcePath, destinationPath))
    {
        QFileInfo partial(destinationPath);
        if (partial.isDir())
            QDir(destinationPath).removeRecursively();
        else
            QFile::remove(destinationPath);

        QMessageBox::warning(this, "Copy failed",
                             "Check available space and permissions, then try again.");
        return;
    }

    if (QDir::cleanPath(destinationFolder) == QDir::cleanPath(currentPath))
        refreshView();

    QMessageBox::information(this, "Copy complete",
                             "The item was copied successfully.");
}

void MainWindow::moveSelected()
{
    const QString sourcePath = selectedPath();
    if (sourcePath.isEmpty())
        return;

    const QString destinationFolder = QFileDialog::getExistingDirectory(
        this, "Choose destination folder", currentPath);
    if (destinationFolder.isEmpty())
        return;

    const QFileInfo sourceInfo(sourcePath);
    const QString destinationPath =
        QDir(destinationFolder).filePath(sourceInfo.fileName());

    if (QDir::cleanPath(sourcePath) == QDir::cleanPath(destinationPath))
        return;

    if (sourceInfo.isDir())
    {
        const QString sourcePrefix =
            QDir::cleanPath(sourcePath) + '/';
        const QString cleanDestination = QDir::cleanPath(destinationFolder);

        if (cleanDestination == QDir::cleanPath(sourcePath) ||
            cleanDestination.startsWith(sourcePrefix))
        {
            QMessageBox::warning(this, "Invalid destination",
                                 "A folder cannot be moved inside itself.");
            return;
        }
    }

    if (QFileInfo::exists(destinationPath))
    {
        QMessageBox::warning(this, "Already exists",
                             "The destination already contains an item with that name.");
        return;
    }

    bool moved = sourceInfo.isDir()
        ? QDir().rename(sourcePath, destinationPath)
        : QFile::rename(sourcePath, destinationPath);

    if (!moved && copyPath(sourcePath, destinationPath))
    {
        moved = sourceInfo.isDir()
            ? QDir(sourcePath).removeRecursively()
            : QFile::remove(sourcePath);

        if (!moved)
        {
            QFileInfo partial(destinationPath);
            if (partial.isDir())
                QDir(destinationPath).removeRecursively();
            else
                QFile::remove(destinationPath);
        }
    }

    if (!moved)
    {
        QMessageBox::warning(
            this, "Move failed",
            "ARC could not complete the move. The original item should remain in place.");
        return;
    }

    refreshView();
    QMessageBox::information(this, "Move complete",
                             "The item was moved successfully.");
}

void MainWindow::deleteSelected()
{
    const QString path = selectedPath();
    if (path.isEmpty())
        return;

    const QFileInfo info(path);
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, "Move to Trash",
        "Move \"" + info.fileName() + "\" to the system Trash?",
        QMessageBox::Yes | QMessageBox::Cancel,
        QMessageBox::Cancel);

    if (answer != QMessageBox::Yes)
        return;

    QString trashPath;
    if (!QFile::moveToTrash(path, &trashPath))
    {
        QMessageBox::warning(
            this, "Could not move to Trash",
            "ARC could not move this item to the system Trash. "
            "It has not been permanently deleted.");
        return;
    }

    refreshView();
}

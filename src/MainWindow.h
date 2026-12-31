#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPoint>

class QFileSystemModel;
class QStandardItemModel;
class QTableView;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;
class QWidget;
class QVBoxLayout;
class QTabBar;
class QComboBox;

struct SearchResult
{
    QString name;
    QString path;
    QString type;
    QString size;
    QString modified;
    bool isDirectory;
};

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QFileSystemModel *fileModel;
    QStandardItemModel *searchResultsModel;
    QTableView *fileView;

    QLabel *currentLocation;
    QLabel *searchStatus;
    QWidget *storagePanel;
    QVBoxLayout *storageLayout;
    QVBoxLayout *favouritesLayout;
    QTabBar *folderTabs;
    QComboBox *sortCombo;
    QComboBox *filterCombo;

    QLineEdit *pathEdit;
    QLineEdit *searchEdit;

    QPushButton *backButton;
    QPushButton *forwardButton;

    QTimer *searchTimer;

    QString currentPath;
    QStringList navigationHistory;
    QStringList tabPaths;
    QList<QStringList> tabHistories;
    QList<int> tabHistoryIndexes;

    int historyIndex;
    quint64 searchGeneration;
    bool descendingSort;

    void navigateTo(const QString &path, bool addToHistory = true);
    void goBack();
    void goForward();
    void goUp();
    void refreshView();
    void startSearch();
    void displaySearchResults(const QList<SearchResult> &results);
    void showNormalView();
    void updateNavigationButtons();
    void updateStorageInfo();

    void installTabCloseButton(int index);
    void addTab();
    void switchTab(int index);
    void closeTab(int index);
    void updateFavourites();
    void addFavourite();
    void removeFavourite(const QString &path);
    void applySorting();
    void applyFilter();
    void showPropertiesSelected();

    void showContextMenu(const QPoint &position);
    void createFolder();
    void createFile();
    void renameSelected();
    void copySelected();
    void moveSelected();
    void deleteSelected();
    QString selectedPath() const;
    QStringList selectedPaths() const;
    void toggleHidden();
    void transfer(bool move);
};

#endif

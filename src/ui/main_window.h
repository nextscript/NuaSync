#pragma once
#include "app_table.h"
#include "cable_ui.h"
#include <QMainWindow>
#include <QSettings>
#include <QSystemTrayIcon>
class QButtonGroup; class QAbstractButton; class QPlainTextEdit; class QStackedWidget; class QVBoxLayout;
namespace ns::ui {
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(EngineLink* link, QSettings* prefs);
    void showUp();
    void quit();
    void showSettings();
Q_SIGNALS:
    void languageChanged();                      // the window must be built again
protected:
    void closeEvent(QCloseEvent* e) override;
    void resizeEvent(QResizeEvent* e) override;
    bool eventFilter(QObject* o, QEvent* e) override;
private:
    QWidget* routingPage(); QWidget* settingsPage(); QWidget* diagnosticsPage();
    void refresh(); void route(const QStringList& apps, const QString& target, bool force = false); void routeMenu(const QStringList& apps, const QPoint& at); void contextMenu(const QPoint& pos); void details(); void fitColumns();
    EngineLink* link_; QSettings* prefs_; AppModel* model_; AppFilter* filter_; QTableView* table_ = nullptr; QStackedWidget* pages_; QVBoxLayout* cards_ = nullptr; QHash<QString, CableCard*> card_; QStringList cardOrder_;
    QLabel *notice_, *driver_, *dot_, *engine_, *detail_ = nullptr, *checked_ = nullptr, *caps_ = nullptr; QComboBox* bulk_ = nullptr; QPushButton *apply_ = nullptr, *undo_ = nullptr; QPlainTextEdit* report_ = nullptr; QSystemTrayIcon tray_; QTimer volTimer_; QHash<QString, int> volPending_; QString bulkKey_; QWidget* nav_ = nullptr; QLabel* appName_ = nullptr; QList<QPushButton*> navButtons_; int compact_ = -1; bool quitting_ = false, trayHint_ = false; Toggle *optDirect_ = nullptr, *optBackground_ = nullptr;
};
} // namespace ns::ui

#pragma once
#include "engine_link.h"
#include <QAbstractTableModel>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QStyledItemDelegate>
#include <QTableView>
namespace ns::ui {
QString statusText(const QJsonObject& app);
QString statusHelp(const QJsonObject& app);

class AppModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Col { Select, Name, Pid, Type, Level, Volume, Output, Status, Count };
    enum Role { Json = Qt::UserRole, SortKey };
    explicit AppModel(EngineLink* link, QObject* parent = nullptr);
    int rowCount(const QModelIndex& p = {}) const override { return p.isValid() ? 0 : int(rows_.size()); }
    int columnCount(const QModelIndex& p = {}) const override { return p.isValid() ? 0 : Count; }
    QVariant data(const QModelIndex& i, int role) const override;
    bool setData(const QModelIndex& i, const QVariant& v, int role) override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    Qt::ItemFlags flags(const QModelIndex& i) const override;
    QStringList checkedApps() const { return QStringList(checked_.begin(), checked_.end()); }
    void clearChecked();
    const QJsonObject& row(int r) const { return rows_[r]; }
    std::pair<float, float> level(const QString& id) const { return levels_.value(id); }
    QString cableName(const QString& id) const;
Q_SIGNALS:
    void checkedChanged();
public:
    void sync();
private:
    void meters(const QJsonObject& a);
    EngineLink* link_; QList<QJsonObject> rows_; QHash<QString, int> index_; QSet<QString> checked_; QHash<QString, std::pair<float, float>> levels_;
};
class AppFilter : public QSortFilterProxyModel {
public:
    enum Mode { All, Audio, Games };
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void setMode(Mode m) { beginFilterChange(); mode_ = m; endFilterChange(); }
    void setText(const QString& t) { beginFilterChange(); text_ = t; endFilterChange(); }
protected:
    bool filterAcceptsRow(int r, const QModelIndex&) const override;
private:
    Mode mode_ = Audio; QString text_;
};
// Paints meter, volume and output columns; volume and output react to mouse and keyboard.
class AppDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit AppDelegate(AppModel* m, QObject* p) : QStyledItemDelegate(p), model_(m) {}
    void paint(QPainter* p, const QStyleOptionViewItem& o, const QModelIndex& i) const override;
    bool editorEvent(QEvent* e, QAbstractItemModel* m, const QStyleOptionViewItem& o, const QModelIndex& i) override;
Q_SIGNALS:
    void outputClicked(const QString& app, const QPoint& global);
    void volumeChanged(const QString& app, int percent);
    void muteClicked(const QString& app, bool mute);
private:
    AppModel* model_; QString dragApp_; int dragPercent_ = 0;
};
} // namespace ns::ui

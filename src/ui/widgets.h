#pragma once
#include <QAbstractButton>
#include <QIcon>
#include <functional>
#include <QJsonObject>
#include <QLayout>
#include <QWidget>
class QPainter;
namespace ns::ui {
void paintMeter(QPainter& p, const QRect& r, float l, float rr, int segments);

class LevelMeter : public QWidget {
public:
    explicit LevelMeter(QWidget* parent = nullptr);
    void set(float l, float r);                 // peaks 0..1; falls back smoothly
    QSize sizeHint() const override { return {260, 34}; }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    float v_[2] = {0, 0};
};
class Toggle : public QAbstractButton {
public:
    explicit Toggle(const QString& name, QWidget* parent = nullptr);
    QSize sizeHint() const override { return {46, 26}; }
protected:
    void paintEvent(QPaintEvent*) override;
};
class FlowLayout : public QLayout {             // wraps the application chips
public:
    using QLayout::QLayout;
    ~FlowLayout() override { while (auto* i = takeAt(0)) delete i; }
    void addItem(QLayoutItem* i) override { items_ << i; }
    int count() const override { return int(items_.size()); }
    QLayoutItem* itemAt(int i) const override { return items_.value(i); }
    QLayoutItem* takeAt(int i) override { return i >= 0 && i < items_.size() ? items_.takeAt(i) : nullptr; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override { return place({0, 0, w, 0}, false); }
    void setGeometry(const QRect& r) override { QLayout::setGeometry(r); place(r, true); }
    QSize sizeHint() const override { return minimumSize(); }
    QSize minimumSize() const override { QSize s; for (auto* i : items_) s = s.expandedTo(i->minimumSize()); return s; }
private:
    int place(const QRect& r, bool apply) const;
    QList<QLayoutItem*> items_;
};
QIcon appIcon(const QString& path, QObject* receiver, std::function<void()> ready);   // loaded in the background, cached
int percentFromDb(double db);
double dbFromPercent(int percent);
} // namespace ns::ui

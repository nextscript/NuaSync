#pragma once
#include "engine_link.h"
#include <QDialog>
#include <QFrame>
class QComboBox; class QLabel; class QLineEdit; class QPushButton; class QSlider;
namespace ns::ui {
class LevelMeter; class Toggle;
QString cableStatusText(const QString& status);

class CableCard : public QFrame {
    Q_OBJECT
public:
    CableCard(EngineLink* link, QString id, bool master, QWidget* parent = nullptr);
    void refresh();
    void level(float l, float r);
protected:
    bool eventFilter(QObject* o, QEvent* e) override;
private:
    void applyName(); void endRename();
    QLineEdit* rename_; bool saving_ = false;
    void set(QJsonObject props);
    EngineLink* link_; QString id_; bool master_;
    QLabel *name_, *badge_, *sources_, *percent_, *endpoint_, *hint_; QWidget *chips_, *gainRow_, *monitorRow_; LevelMeter* meter_; QSlider* gain_; QPushButton *mute_, *black_ = nullptr; Toggle *monitor_, *gaming_ = nullptr, *send_ = nullptr; QComboBox *device_, *pick_; QTimer gainTimer_; QString chipKey_, deviceKey_, pickKey_;
};
// Create or edit a cable: name and endpoint pair of an installed virtual cable.
class CableDialog : public QDialog {
    Q_OBJECT
public:
    CableDialog(EngineLink* link, const QJsonObject& cable, QWidget* parent);
private:
    void save(); void bind(const QString& id);
    EngineLink* link_; QJsonObject cable_; QLineEdit* name_; QLabel* error_; QComboBox *render_, *capture_, *pick_;
};
void editBlacklist(EngineLink* link, const QString& cable, QWidget* parent);
void removeCable(EngineLink* link, const QString& cable, QWidget* parent);
} // namespace ns::ui

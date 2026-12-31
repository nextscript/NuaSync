#include "cable_ui.h"
#include "routing/model.h"
#include "theme.h"
#include "widgets.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QSet>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStandardItemModel>
#include <QStyle>

namespace ns::ui {
QString cableStatusText(const QString& s) {
    if (s == "active") return CableCard::tr("Aktiv"); if (s == "disabled") return CableCard::tr("Inaktiv"); if (s == "notConnected") return CableCard::tr("Kein Kabel gewählt");
    if (s == "endpointMissing") return CableCard::tr("Endpunkt fehlt"); return s;
}
// Fills a list with the installed virtual cables. Item data: {render id, capture id}; empty = none; one entry = "other devices".
static QString fillCables(QComboBox* box, EngineLink* link, const QString& id, bool others, const QString& lastKey) {
    const auto c = link->cable(id); const QString cur = c["renderId"].toString(); struct Item { QString text, tip; QStringList data; bool used; }; QList<Item> items{{CableCard::tr("Virtuelles Kabel wählen …"), {}, {}, false}}; bool found = cur.isEmpty();
    if (!cur.isEmpty()) items[0].text = CableCard::tr("Kein Kabel");
    for (const auto& v : link->state()["available"].toArray()) {
        const auto a = v.toObject(); QString user; for (const auto& x : link->state()["cables"].toArray()) { const auto k = x.toObject(); if (k["id"].toString() != id && (k["renderId"] == a["renderId"] || k["captureId"] == a["captureId"])) user = k["name"].toString(); }
        const bool mine = a["renderId"] == cur && a["captureId"] == c["captureId"]; found |= mine;
        items.append({user.isEmpty() ? a["renderName"].toString() : CableCard::tr("%1 – belegt von „%2“").arg(a["renderName"].toString(), user), a["renderName"].toString() + QStringLiteral(" → ") + a["captureName"].toString(), {a["renderId"].toString(), a["captureId"].toString()}, !user.isEmpty()});
    }
    if (!found) items.append({c["renderName"].toString().isEmpty() ? CableCard::tr("Nicht verfügbares Gerät") : c["renderName"].toString(), {}, {cur, c["captureId"].toString()}, false});
    if (others) items.append({CableCard::tr("Andere Geräte wählen …"), {}, {QStringLiteral("other")}, false});
    QString key = cur + c["captureId"].toString(); for (const auto& i : items) key += '\n' + i.text + i.data.join('|'); if (key == lastKey || box->view()->isVisible()) return lastKey;
    box->clear(); int sel = 0;
    for (const auto& i : items) { box->addItem(i.text, i.data); const int n = box->count() - 1; box->setItemData(n, i.tip, Qt::ToolTipRole); if (i.used) static_cast<QStandardItemModel*>(box->model())->item(n)->setEnabled(false); if (i.data.size() == 2 && i.data[0] == cur && i.data[1] == c["captureId"].toString()) sel = n; }
    box->setCurrentIndex(sel); return key;
}
static QWidget* row(const QString& text, std::initializer_list<QWidget*> w) { auto* r = new QWidget; auto* l = new QHBoxLayout(r); l->setContentsMargins(0, 0, 0, 0); auto* t = new QLabel(text); t->setMinimumWidth(110); t->setWordWrap(true); l->addWidget(t); for (auto* x : w) l->addWidget(x, qobject_cast<QComboBox*>(x) || qobject_cast<QSlider*>(x) || dynamic_cast<LevelMeter*>(x) ? 1 : 0); return r; }

CableCard::CableCard(EngineLink* link, QString id, bool master, QWidget* p) : QFrame(p), link_(link), id_(std::move(id)), master_(master) {
    setObjectName("card"); auto* v = new QVBoxLayout(this); v->setContentsMargins(16, 13, 16, 13); v->setSpacing(9);
    auto* head = new QHBoxLayout; auto* ico = new QLabel(QChar(master ? 0xE9E9 : 0xE71B)); ico->setFont(iconFont(20)); ico->setStyleSheet("font-family:'Segoe MDL2 Assets';font-size:20px;"); name_ = new QLabel; name_->setObjectName("cardTitle"); badge_ = new QLabel; badge_->setObjectName("badge");
    head->addWidget(ico); head->addWidget(name_, 1); name_->setToolTip(tr("Doppelklick zum Umbenennen")); name_->installEventFilter(this); rename_ = new QLineEdit; rename_->setMaxLength(32); rename_->setAccessibleName(tr("Name")); rename_->installEventFilter(this); rename_->hide(); head->addWidget(rename_, 1); connect(rename_, &QLineEdit::returnPressed, this, &CableCard::applyName); head->addWidget(badge_);
    if (!master_) {
        auto* del = new QPushButton(QString(QChar(0xE74D))); del->setObjectName("iconButton"); del->setStyleSheet("font-family:'Segoe MDL2 Assets';font-size:16px;padding:0;"); del->setFixedSize(34, 32); del->setToolTip(tr("Kabel löschen")); del->setAccessibleName(tr("Kabel löschen")); head->addWidget(del);
        connect(del, &QPushButton::clicked, this, [this] { removeCable(link_, id_, window()); });
    }
    v->addLayout(head);
    hint_ = new QLabel; hint_->setObjectName("muted"); hint_->setWordWrap(true); v->addWidget(hint_);
    pick_ = new QComboBox; pick_->setObjectName("cablePick"); pick_->setAccessibleName(tr("Virtuelles Kabel")); pick_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); pick_->setMinimumContentsLength(14); v->addWidget(pick_);
    connect(pick_, &QComboBox::activated, this, [this] {
        const QStringList d = pick_->currentData().toStringList(); pickKey_.clear();
        if (d.size() == 1) { CableDialog(link_, link_->cable(id_), window()).exec(); refresh(); return; }        // other devices
        QJsonObject m{{"renderId", d.value(0)}, {"captureId", d.value(1)}}; if (d.size() == 2) m["enabled"] = true; set(m);
    });
    sources_ = new QLabel; v->addWidget(sources_); chips_ = new QWidget; chips_->setObjectName("plain"); new FlowLayout(chips_); chips_->layout()->setContentsMargins(0, 0, 0, 0); v->addWidget(chips_);
    meter_ = new LevelMeter; v->addWidget(row(tr("Pegel (Stereo)"), {meter_}));
    gain_ = new QSlider(Qt::Horizontal); gain_->setRange(0, 100); gain_->setAccessibleName(tr("Kabel-Lautstärke")); percent_ = new QLabel; percent_->setMinimumWidth(44); mute_ = new QPushButton(tr("Stumm")); mute_->setCheckable(true); v->addWidget(gainRow_ = row(tr("Lautstärke"), {gain_, percent_, mute_}));
    monitor_ = new Toggle(tr("Lokal mithören")); device_ = new QComboBox; device_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); device_->setMinimumContentsLength(12); device_->setAccessibleName(tr("Ausgabegerät zum Mithören")); v->addWidget(monitorRow_ = row(tr("Lokal mithören"), {monitor_, device_}));
    if (!master_) {
        gaming_ = new Toggle(tr("Spiele automatisch zuweisen")); black_ = new QPushButton(tr("Blacklist")); auto* g = new QHBoxLayout; auto* gt = new QLabel(tr("Spiele automatisch zuweisen")); gt->setWordWrap(true); g->addWidget(gt, 1); g->addWidget(black_); g->addWidget(gaming_); v->addLayout(g);
        send_ = new Toggle(tr("An Master senden")); auto* m = new QHBoxLayout; m->addWidget(new QLabel(tr("An Master senden")), 1); m->addWidget(send_); v->addLayout(m);
        connect(gaming_, &Toggle::clicked, this, [this](bool on) { link_->send({{"cmd", "cableSet"}, {"cable", id_}, {"autoGaming", on}}, [this](const QJsonObject& r) {
            if (r["ok"].toBool()) return; if (r["code"] == "gamingTargetExists") { if (QMessageBox::question(this, tr("Gaming-Standardziel wechseln?"), tr("Ein anderes Kabel ist bereits das Gaming-Standardziel. Spiele künftig diesem Kabel zuweisen?")) == QMessageBox::Yes) { set({{"autoGaming", true}, {"replaceGaming", true}}); return; } } else QMessageBox::warning(this, "NuaSync", EngineLink::errorText(r)); refresh(); }); });
        connect(black_, &QPushButton::clicked, this, [this] { editBlacklist(link_, id_, this); }); connect(send_, &Toggle::clicked, this, [this](bool on) { set({{"masterSend", on}}); });
    }
    endpoint_ = new QLabel; endpoint_->setTextInteractionFlags(Qt::TextSelectableByMouse); endpoint_->setWordWrap(true); v->addWidget(row(tr("Aufnahme-Endpunkt"), {endpoint_})); static_cast<QHBoxLayout*>(endpoint_->parentWidget()->layout())->setStretchFactor(endpoint_, 1);
    gainTimer_.setSingleShot(true); gainTimer_.setInterval(40); connect(&gainTimer_, &QTimer::timeout, this, [this] { set({{"gainDb", dbFromPercent(gain_->value())}}); });
    connect(gain_, &QSlider::valueChanged, this, [this](int x) { percent_->setText(QStringLiteral("%1 %").arg(x)); if (!gainTimer_.isActive()) gainTimer_.start(); });
    connect(mute_, &QPushButton::clicked, this, [this](bool on) { set({{"mute", on}}); }); connect(monitor_, &Toggle::clicked, this, [this](bool on) { set({{"monitor", on}}); }); connect(device_, &QComboBox::activated, this, [this] { set({{"monitorDevice", device_->currentData().toString()}}); });
}
void CableCard::set(QJsonObject p) { p["cmd"] = "cableSet"; p["cable"] = id_; link_->send(p, [this](const QJsonObject& r) { if (!r["ok"].toBool()) { QMessageBox::warning(this, "NuaSync", EngineLink::errorText(r)); refresh(); } }); }
// Double click on the name: edit in place. Enter saves, Esc or a click elsewhere keeps the old name.
bool CableCard::eventFilter(QObject* o, QEvent* e) {
    if (o == name_ && e->type() == QEvent::MouseButtonDblClick) { rename_->setText(link_->cable(id_)["name"].toString()); name_->hide(); rename_->show(); rename_->setFocus(); rename_->selectAll(); return true; }
    if (o == rename_ && ((e->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(e)->key() == Qt::Key_Escape) || (e->type() == QEvent::FocusOut && static_cast<QFocusEvent*>(e)->reason() != Qt::PopupFocusReason && !saving_))) { endRename(); if (e->type() == QEvent::KeyPress) return true; }
    return QFrame::eventFilter(o, e);
}
void CableCard::endRename() { rename_->hide(); name_->show(); }
void CableCard::applyName() {
    const QString n = rename_->text().trimmed(); if (n == link_->cable(id_)["name"].toString()) { endRename(); return; }
    saving_ = true;
    link_->send({{"cmd", "cableSet"}, {"cable", id_}, {"name", n}}, [this, n](const QJsonObject& r) {
        if (r["ok"].toBool()) name_->setText(n); else QMessageBox::warning(this, "NuaSync", EngineLink::errorText(r));
        saving_ = false; if (r["ok"].toBool()) endRename(); else { rename_->setFocus(); rename_->selectAll(); }
    });
}
void CableCard::level(float l, float r) { meter_->set(l, r); }
void CableCard::refresh() {
    const QJsonObject c = link_->cable(id_); if (c.isEmpty()) return; const QString st = c["status"].toString(); const bool on = st == "active";
    name_->setText(c["name"].toString()); const bool blocked = on && c["through"] == "blocked"; badge_->setText(blocked ? tr("Kein Ton am Ausgang") : cableStatusText(st)); badge_->setProperty("kind", blocked ? "warn" : on ? "ok" : st == "disabled" ? "" : "warn"); if (property("active").toBool() != on) { setProperty("active", on); style()->unpolish(this); style()->polish(this); } badge_->style()->unpolish(badge_); badge_->style()->polish(badge_);
    QString hint; const QString mon = c["monitorStatus"].toString();
    if (blocked) hint = tr("NuaSync spielt auf „%1“, aber an „%2“ kommt nichts an. Verbinde beide im Programm des Kabels (z. B. VB-Matrix) oder wähle ein anderes Kabel.").arg(c["renderName"].toString(), c["captureName"].toString());
    else if (on && mon == "suppressed") hint = tr("Mithören pausiert: Das Original ist auf diesem Gerät bereits zu hören."); else if (on && mon == "deviceMissing") hint = tr("Das gewählte Ausgabegerät ist nicht verfügbar. Es wird kein anderes verwendet."); else if (on && mon == "feedback") hint = tr("Dieses Ausgabegerät ist selbst ein Kabel. Mithören würde eine Rückkopplung erzeugen.");
    else if (c["overlap"].toBool()) hint = tr("Kabel und Master werden beide mitgehört. Du hörst dieses Signal doppelt.");
    for (auto* r : {gainRow_, monitorRow_, endpoint_->parentWidget()}) r->setVisible(on);           // nothing to control without a device
    pickKey_ = fillCables(pick_, link_, id_, true, pickKey_);
    hint_->setText(hint); hint_->setVisible(!hint.isEmpty());
    // chips: applications, or for the master the cables that are mixed in
    QList<std::tuple<QString, QString, QString>> chips; if (master_) { for (const auto& v : link_->state()["cables"].toArray()) { const auto k = v.toObject(); if (k["masterSend"].toBool()) chips.append({k["id"].toString(), k["name"].toString(), {}}); } } else for (const auto& v : link_->state()["apps"].toArray()) { const auto a = v.toObject(); if (a["cable"] == id_) chips.append({a["id"].toString(), a["title"].toString(), a["path"].toString()}); }
    sources_->setText(master_ ? tr("Enthaltene Kabel (%1)").arg(chips.size()) : tr("Zugewiesene Anwendungen (%1)").arg(chips.size())); QString key; for (auto& [i, n, p] : chips) key += i + '|' + n + '\n';
    if (key != chipKey_) { chipKey_ = key; while (auto* i = chips_->layout()->takeAt(0)) { i->widget()->deleteLater(); delete i; }
        for (const auto& [i, n, p] : chips) { auto* b = new QPushButton(n.left(26) + QStringLiteral("   ✕")); b->setObjectName("chip"); if (!p.isEmpty()) b->setIcon(appIcon(p, b, [b, p = p] { b->setIcon(appIcon(p, b, [] {})); })); b->setToolTip(master_ ? tr("%1 nicht mehr an den Master senden").arg(n) : tr("%1 zurück auf Standard").arg(n));
            connect(b, &QPushButton::clicked, this, [this, i = i] { if (master_) link_->request(this, {{"cmd", "cableSet"}, {"cable", i}, {"masterSend", false}}); else link_->request(this, {{"cmd", "route"}, {"apps", QJsonArray{i}}, {"target", ""}}); }); chips_->layout()->addWidget(b); b->show(); } chips_->setVisible(!chips.isEmpty()); chips_->updateGeometry(); }
    if (!gain_->isSliderDown() && !gainTimer_.isActive()) { const QSignalBlocker b(gain_); gain_->setValue(percentFromDb(c["gainDb"].toDouble())); percent_->setText(QStringLiteral("%1 %").arg(gain_->value())); }
    mute_->setChecked(c["mute"].toBool()); monitor_->setChecked(c["monitor"].toBool()); if (gaming_) { gaming_->setChecked(c["autoGaming"].toBool()); send_->setChecked(c["masterSend"].toBool()); black_->setText(tr("Blacklist (%1)").arg(c["blacklist"].toArray().size())); }
    QList<QPair<QString, QString>> dev{{tr("Windows-Standardgerät"), {}}}; const QString cur = c["monitorDevice"].toString(); bool found = cur.isEmpty(); QSet<QString> own; for (const auto& v : link_->state()["cables"].toArray()) own << v.toObject()["renderId"].toString();
    for (const auto& v : link_->state()["devices"].toArray()) { const auto d = v.toObject(); if (d["capture"].toBool() || own.contains(d["id"].toString())) continue; dev.append({d["name"].toString(), d["id"].toString()}); found |= d["id"] == cur; } if (!found) dev.append({tr("Nicht verfügbares Gerät"), cur});
    QString dk = cur; for (auto& d : dev) dk += d.first + d.second; if (dk != deviceKey_ && !device_->view()->isVisible()) { deviceKey_ = dk; device_->clear(); for (auto& d : dev) device_->addItem(d.first, d.second); device_->setCurrentIndex(std::max(0, device_->findData(cur))); }
    endpoint_->setText(c["captureName"].toString().isEmpty() ? QStringLiteral("–") : c["captureName"].toString());
}

void removeCable(EngineLink* link, const QString& id, QWidget* parent) {
    const auto c = link->cable(id); int n = 0; for (const auto& v : link->state()["apps"].toArray()) n += v.toObject()["cable"] == id && v.toObject()["origin"] == "manual";
    if (QMessageBox::question(parent, CableDialog::tr("Kabel löschen?"), CableDialog::tr("„%1“ löschen?").arg(c["name"].toString()) + (n ? CableDialog::tr("\n%1 zugewiesene Programme gehen zurück auf Standard.").arg(n) : QString())) != QMessageBox::Yes) return;
    link->request(parent, {{"cmd", "cableRemove"}, {"cable", id}, {"force", true}});
}

CableDialog::CableDialog(EngineLink* link, const QJsonObject& c, QWidget* p) : QDialog(p), link_(link), cable_(c) {
    setWindowTitle(c.isEmpty() ? tr("Kabel hinzufügen") : tr("Kabel bearbeiten")); setMinimumWidth(520); auto* f = new QFormLayout(this); f->setContentsMargins(20, 20, 20, 20); f->setSpacing(12);
    name_ = new QLineEdit(c["name"].toString()); name_->setMaxLength(32); name_->setPlaceholderText(tr("z. B. Gaming")); f->addRow(tr("Name"), name_); error_ = new QLabel; error_->setObjectName("muted"); error_->setWordWrap(true); f->addRow(error_);
    render_ = new QComboBox; capture_ = new QComboBox; for (auto* b : {render_, capture_}) b->addItem(tr("Kein Gerät"), QString());
    for (auto* b : {render_, capture_}) { b->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); b->setMinimumContentsLength(28); } for (const auto& v : link->state()["devices"].toArray()) { const auto d = v.toObject(); (d["capture"].toBool() ? capture_ : render_)->addItem(d["name"].toString(), d["id"].toString()); }
    for (auto [b, key] : {std::pair{render_, "renderId"}, std::pair{capture_, "captureId"}}) { const QString cur = c[QLatin1String(key)].toString(); if (!cur.isEmpty() && b->findData(cur) < 0) b->addItem(tr("Nicht verfügbares Gerät"), cur); b->setCurrentIndex(std::max(0, b->findData(cur))); }
    f->addRow(tr("Wiedergabe"), render_); f->addRow(tr("Aufnahme"), capture_); pick_ = new QComboBox; pick_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); pick_->setMinimumContentsLength(28); f->addRow(tr("Virtuelles Kabel"), pick_); if (c.isEmpty()) { fillCables(pick_, link, {}, false, {}); f->setRowVisible(render_, false); f->setRowVisible(capture_, false); } else f->setRowVisible(pick_, false);
    auto* note = new QLabel(c.isEmpty() ? tr("Du kannst das virtuelle Kabel auch später auf der Karte wählen.") : tr("NuaSync spielt auf der Wiedergabeseite ein. OBS und andere Programme nehmen die Aufnahmeseite auf.")); note->setObjectName("muted"); note->setWordWrap(true); f->addRow(note);
    auto* bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel); bb->button(QDialogButtonBox::Ok)->setText(tr("Speichern")); bb->button(QDialogButtonBox::Cancel)->setText(tr("Abbrechen")); f->addRow(bb);
    connect(bb, &QDialogButtonBox::accepted, this, &CableDialog::save); connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject); if (c["isMaster"].toBool()) setWindowTitle(tr("Master bearbeiten")); applyTitleBar(this);
}
void CableDialog::save() {
    ns::Settings s; for (const auto& v : link_->state()["cables"].toArray()) { ns::Cable k; k.id = v.toObject()["id"].toString(); k.name = v.toObject()["name"].toString(); s.cables << k; }
    if (const QString e = ns::validateCableName(name_->text(), s, cable_["id"].toString()); !e.isEmpty()) { error_->setText(e); name_->setFocus(); return; }
    if (render_->currentData().toString().isEmpty() != capture_->currentData().toString().isEmpty()) { error_->setText(tr("Bitte einen Wiedergabe- und einen Aufnahme-Endpunkt wählen.")); return; }
    if (cable_.isEmpty()) link_->request(this, {{"cmd", "cableAdd"}, {"name", name_->text()}}, [this](const QJsonObject& r) { cable_ = {{"id", r["cable"]}}; bind(r["cable"].toString()); }); else bind(cable_["id"].toString());
}
void CableDialog::bind(const QString& id) {
    const QStringList d = pick_->currentData().toStringList(); const bool list = d.size() == 2; const QString r = list ? d[0] : render_->currentData().toString(), k = list ? d[1] : capture_->currentData().toString();
    QJsonObject m{{"cmd", "cableSet"}, {"cable", id}, {"name", name_->text()}};
    if (r != cable_["renderId"].toString() || k != cable_["captureId"].toString()) { m["renderId"] = r; m["captureId"] = k; m["enabled"] = !r.isEmpty(); }
    link_->request(this, m, [this](const QJsonObject&) { accept(); });
}
void editBlacklist(EngineLink* link, const QString& id, QWidget* parent) {
    QDialog d(parent); d.setWindowTitle(CableDialog::tr("Gaming-Blacklist")); d.resize(560, 420); applyTitleBar(&d); auto* v = new QVBoxLayout(&d); auto* t = new QLabel(CableDialog::tr("Diese Programme werden dem Kabel nie automatisch zugewiesen.")); t->setWordWrap(true); v->addWidget(t); auto* list = new QListWidget; v->addWidget(list, 1);
    auto fill = [&] { list->clear(); for (const auto& e : link->cable(id)["blacklist"].toArray()) { const auto a = link->app(e.toString()); auto* i = new QListWidgetItem(a.isEmpty() ? e.toString() : a["title"].toString() + "  –  " + e.toString(), list); i->setData(Qt::UserRole, e.toString()); } }; fill();
    auto* h = new QHBoxLayout; auto* box = new QComboBox; box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); box->setMinimumContentsLength(20); for (const auto& e : link->state()["apps"].toArray()) { const auto a = e.toObject(); if (a["window"].toBool() || a["hasSession"].toBool() || a["game"] == "game") box->addItem(a["title"].toString(), a["id"].toString()); }
    auto* add = new QPushButton(CableDialog::tr("Hinzufügen")); auto* del = new QPushButton(CableDialog::tr("Entfernen")); auto* close = new QPushButton(CableDialog::tr("Schließen")); h->addWidget(box, 1); h->addWidget(add); h->addWidget(del); h->addWidget(close); v->addLayout(h); QObject::connect(link, &EngineLink::stateChanged, &d, fill); QObject::connect(close, &QPushButton::clicked, &d, &QDialog::accept);
    QObject::connect(add, &QPushButton::clicked, &d, [&] { if (box->currentIndex() >= 0) link->request(&d, {{"cmd", "blacklist"}, {"cable", id}, {"app", box->currentData().toString()}, {"add", true}}); }); QObject::connect(del, &QPushButton::clicked, &d, [&] { if (auto* i = list->currentItem()) link->request(&d, {{"cmd", "blacklist"}, {"cable", id}, {"app", i->data(Qt::UserRole).toString()}, {"add", false}}); }); d.exec();
}
} // namespace ns::ui

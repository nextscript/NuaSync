#include "app_table.h"
#include "language.h"
#include "theme.h"
#include "widgets.h"
#include <QCoreApplication>
#include <QIcon>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

namespace ns::ui {
namespace { struct Status { Q_DECLARE_TR_FUNCTIONS(Status) }; }
QString statusText(const QJsonObject& a) {
    static const QHash<QString, const char*> m{{"noAudio", QT_TRANSLATE_NOOP("Status", "Kein Audio")}, {"default", QT_TRANSLATE_NOOP("Status", "Standard")}, {"excluded", QT_TRANSLATE_NOOP("Status", "Systemprozess")}, {"cableUnavailable", QT_TRANSLATE_NOOP("Status", "Kabel nicht verfügbar")},
        {"directActive", QT_TRANSLATE_NOOP("Status", "Direkt aktiv")}, {"directPartial", QT_TRANSLATE_NOOP("Status", "Teilweise direkt")}, {"manualRequired", QT_TRANSLATE_NOOP("Status", "Manuell zuweisen")}, {"waiting", QT_TRANSLATE_NOOP("Status", "Wartet auf Audio")}, {"pending", QT_TRANSLATE_NOOP("Status", "Wird verbunden …")},
        {"restartRequired", QT_TRANSLATE_NOOP("Status", "App neu starten")}, {"mirrorActive", QT_TRANSLATE_NOOP("Status", "Kopie aktiv")}, {"treeConflict", QT_TRANSLATE_NOOP("Status", "Nicht trennbar")}, {"error", QT_TRANSLATE_NOOP("Status", "Fehler")}, {"notRunning", QT_TRANSLATE_NOOP("Status", "Nicht gestartet")},
        {"windowsDirect", QT_TRANSLATE_NOOP("Status", "In Windows zugewiesen")}, {"windowsConflict", QT_TRANSLATE_NOOP("Status", "Konflikt mit Blacklist")}};
    const char* t = m.value(a["status"].toString()); return t ? Status::tr(t) : a["status"].toString();
}
QString statusHelp(const QJsonObject& a) {
    const QString s = a["status"].toString();
    if (s == "mirrorActive") return Status::tr("Das Kabel erhält eine Kopie. Das Original läuft unverändert auf dem bisherigen Ausgabegerät weiter.");
    if (s == "directActive") return Status::tr("Das Programm gibt direkt auf dem Kabel aus. Zu hören ist es nur über „Lokal mithören“.");
    if (s == "manualRequired") return Status::tr("Wähle in den Windows-Soundeinstellungen unter „App-Lautstärke und Geräteeinstellungen“ das Kabel als Ausgabe dieses Programms.");
    if (s == "restartRequired") return Status::tr("Windows hat die Zuweisung übernommen, das Programm hält aber noch das alte Gerät geöffnet.");
    if (s == "cableUnavailable") return Status::tr("Für dieses Ziel ist kein Kabel gewählt oder das Gerät fehlt. Wähle es rechts auf der Karte.");
    if (s == "treeConflict") return Status::tr("Ein Unterprozess gehört zu einer anderen Audioquelle. Windows kann beide nicht getrennt aufnehmen.");
    if (s == "windowsConflict") return Status::tr("Das Programm steht auf der Blacklist, wurde aber in Windows selbst auf dieses Kabel gestellt. Ändere dort die Ausgabe.");
    if (s == "windowsDirect") return Status::tr("Das Programm wurde in Windows selbst auf dieses Kabel gestellt: ") + a["detail"].toString();
    return engineText(a["detail"].toString());
}

AppModel::AppModel(EngineLink* l, QObject* p) : QAbstractTableModel(p), link_(l) { connect(l, &EngineLink::stateChanged, this, &AppModel::sync); connect(l, &EngineLink::metersChanged, this, [this](const QJsonObject& a, const QJsonObject&) { meters(a); }); }
QString AppModel::cableName(const QString& id) const { return id.isEmpty() ? tr("Standard") : link_->cable(id)["name"].toString(); }
void AppModel::sync() {
    QHash<QString, QJsonObject> in; QStringList order; for (const auto& v : link_->state()["apps"].toArray()) { const auto o = v.toObject(); if (o["origin"] == "excluded") continue; const QString id = o["id"].toString(); in.insert(id, o); order << id; }
    for (int r = int(rows_.size()) - 1; r >= 0; --r) { const QString id = rows_[r]["id"].toString(); if (in.contains(id)) continue; beginRemoveRows({}, r, r); rows_.removeAt(r); checked_.remove(id); endRemoveRows(); }
    index_.clear(); for (int r = 0; r < rows_.size(); ++r) index_[rows_[r]["id"].toString()] = r;
    for (const QString& id : order) { const auto it = index_.constFind(id); if (it == index_.cend()) { const int n = int(rows_.size()); beginInsertRows({}, n, n); rows_ << in[id]; index_[id] = n; endInsertRows(); } else if (rows_[*it] != in[id]) { rows_[*it] = in[id]; Q_EMIT dataChanged(index(*it, 0), index(*it, Count - 1)); } }
    Q_EMIT checkedChanged();
}
void AppModel::meters(const QJsonObject& a) {
    for (int r = 0; r < rows_.size(); ++r) { const QString id = rows_[r]["id"].toString(); const auto v = a[id].toArray(); auto& l = levels_[id]; const std::pair<float, float> n{std::max(float(v.at(0).toDouble()), l.first * 0.8f), std::max(float(v.at(1).toDouble()), l.second * 0.8f)};
        if (n.first < 0.001f && n.second < 0.001f && l.first < 0.001f && l.second < 0.001f) { l = {}; continue; } l = n; const auto i = index(r, Level); Q_EMIT dataChanged(i, i, {Qt::DisplayRole}); }
}
void AppModel::clearChecked() { checked_.clear(); if (!rows_.isEmpty()) Q_EMIT dataChanged(index(0, 0), index(int(rows_.size()) - 1, 0), {Qt::CheckStateRole}); Q_EMIT checkedChanged(); }
Qt::ItemFlags AppModel::flags(const QModelIndex& i) const { auto f = Qt::ItemIsEnabled | Qt::ItemIsSelectable; if (i.column() == Select) f |= Qt::ItemIsUserCheckable; return f; }
bool AppModel::setData(const QModelIndex& i, const QVariant& v, int role) { if (role != Qt::CheckStateRole || i.column() != Select) return false; const QString id = rows_[i.row()]["id"].toString(); if (v.toInt() == Qt::Checked) checked_ << id; else checked_.remove(id); Q_EMIT dataChanged(i, i, {role}); Q_EMIT checkedChanged(); return true; }
QVariant AppModel::headerData(int s, Qt::Orientation o, int role) const {
    if (o != Qt::Horizontal) return {}; if (role == Qt::TextAlignmentRole) return int(Qt::AlignLeft | Qt::AlignVCenter); if (role != Qt::DisplayRole) return {};
    const QString h[] = {"", tr("Anwendung"), tr("PID"), tr("Typ"), tr("Pegel"), tr("Lautstärke"), tr("Ausgabe"), tr("Status")}; return h[s];
}
QVariant AppModel::data(const QModelIndex& i, int role) const {
    if (!i.isValid()) return {}; const QJsonObject& a = rows_[i.row()]; const QString id = a["id"].toString();
    if (role == Json) return a; const QString game = a["game"].toString();
    if (role == Qt::CheckStateRole && i.column() == Select) return checked_.contains(id) ? Qt::Checked : Qt::Unchecked;
    if (role == Qt::AccessibleTextRole && i.column() == Select) return tr("%1 auswählen").arg(a["title"].toString());
    if (role == SortKey) switch (i.column()) { case Select: return checked_.contains(id) ? 0 : 1; case Name: return a["title"].toString().toLower(); case Pid: return a["pids"].toArray().at(0).toDouble(); case Type: return game == "game" ? 0 : game == "suggested" ? 1 : 2; case Level: return a["active"].toBool() ? 0 : a["hasSession"].toBool() ? 1 : 2; case Volume: return a["gainDb"].toDouble(); case Output: return cableName(a["cable"].toString()); default: return statusText(a); }
    if (role == Qt::DecorationRole && i.column() == Name) return appIcon(a["path"].toString(), const_cast<AppModel*>(this), [this] { if (!rows_.isEmpty()) Q_EMIT const_cast<AppModel*>(this)->dataChanged(index(0, Name), index(int(rows_.size()) - 1, Name), {Qt::DecorationRole}); });
    if (role == Qt::ForegroundRole) { if (!a["running"].toBool()) return theme().muted; if (i.column() == Status) { const QString s = a["status"].toString(); if (s == "mirrorActive" || s == "directActive") return theme().good; if (s == "error" || s == "cableUnavailable") return theme().bad; if (s == "manualRequired" || s == "restartRequired" || s == "treeConflict" || s == "windowsConflict" || s == "directPartial") return theme().warn; return theme().muted; } if (i.column() == Type && game == "game") return theme().accent; if (i.column() == Pid || i.column() == Type) return theme().muted; }
    if (role == Qt::ToolTipRole) switch (i.column()) { case Name: return a["path"].toString(); case Type: return engineText(a["gameReason"].toString()); case Status: return statusHelp(a); case Volume: return tr("Lautstärke der Kopie im Kabel (0–200 %). Das Original bleibt unverändert."); case Output: return a["output"].toString().isEmpty() ? QString() : tr("Aktuelles Windows-Gerät: %1").arg(a["output"].toString()); default: return {}; }
    if (role == Qt::DisplayRole) switch (i.column()) {
        case Name: return a["title"].toString(); case Pid: { const auto p = a["pids"].toArray(); return p.isEmpty() ? QString() : p.size() == 1 ? QString::number(p[0].toInteger()) : QStringLiteral("%1 +%2").arg(p[0].toInteger()).arg(p.size() - 1); }
        case Type: return game == "game" ? tr("Spiel") : game == "suggested" ? tr("Spiel?") : game == "excluded" ? tr("Kein Spiel") : tr("App"); case Output: return cableName(a["cable"].toString()); case Status: return statusText(a); default: return {}; }
    return {};
}
bool AppFilter::filterAcceptsRow(int r, const QModelIndex&) const {
    const auto& a = static_cast<AppModel*>(sourceModel())->row(r); if (!text_.isEmpty() && !a["title"].toString().contains(text_, Qt::CaseInsensitive) && !a["exe"].toString().contains(text_, Qt::CaseInsensitive)) return false;
    const QString g = a["game"].toString(); return mode_ == All || (mode_ == Audio && (a["hasSession"].toBool() || !a["cable"].toString().isEmpty())) || (mode_ == Games && (g == "game" || g == "suggested"));
}
static QRect sliderRect(const QRect& r) { return r.adjusted(34, 0, -46, 0); }
void AppDelegate::paint(QPainter* p, const QStyleOptionViewItem& o, const QModelIndex& i) const {
    const int c = i.column(); if (c != AppModel::Level && c != AppModel::Volume && c != AppModel::Output) { QStyledItemDelegate::paint(p, o, i); return; }
    QStyleOptionViewItem bg = o; initStyleOption(&bg, i); bg.text.clear(); o.widget->style()->drawControl(QStyle::CE_ItemViewItem, &bg, p, o.widget);
    const QJsonObject a = i.data(AppModel::Json).toJsonObject(); const QString id = a["id"].toString(); const Theme& t = theme(); p->save(); p->setRenderHint(QPainter::Antialiasing);
    if (c == AppModel::Level) { p->setRenderHint(QPainter::Antialiasing, false); const auto l = model_->level(id); const QRect r(o.rect.left() + 4, o.rect.center().y() - 13, o.rect.width() - 14, 26); paintMeter(*p, r, l.first, l.second, std::max(8, r.width() / 11)); }
    else if (c == AppModel::Output) { const QRect r = o.rect.adjusted(4, (o.rect.height() - 30) / 2, -8, -(o.rect.height() - 30) / 2); p->setPen(t.border); p->setBrush(t.panel2); p->drawRoundedRect(r, 6, 6); p->setPen(t.text); p->setFont(o.font); p->drawText(r.adjusted(9, 0, -24, 0), Qt::AlignVCenter, o.fontMetrics.elidedText(i.data().toString(), Qt::ElideRight, r.width() - 33)); p->setPen(QPen(t.muted, 1.6)); const QPointF m(r.right() - 13, r.center().y() + 1); p->drawPolyline(QPolygonF({m + QPointF(-4, -2), m + QPointF(0, 2), m + QPointF(4, -2)})); }
    else if (!a["cable"].toString().isEmpty()) {
        const int pc = dragApp_ == id ? dragPercent_ : percentFromDb(a["gainDb"].toDouble()); const bool mute = a["mute"].toBool(); const QRect s = sliderRect(o.rect); const double y = s.center().y() + 0.5, x = s.left() + s.width() * pc / 200.0;
        p->setFont(iconFont(15)); p->setPen(mute ? t.bad : t.muted); p->drawText(QRect(o.rect.left() + 6, o.rect.top(), 24, o.rect.height()), Qt::AlignCenter, mute ? QChar(0xE74F) : QChar(0xE767));
        p->setPen(Qt::NoPen); p->setBrush(t.segOff); p->drawRoundedRect(QRectF(s.left(), y - 2, s.width(), 4), 2, 2); p->setBrush(mute ? t.muted : t.accent); p->drawRoundedRect(QRectF(s.left(), y - 2, x - s.left(), 4), 2, 2); p->setBrush(t.dark ? QColor(Qt::white) : t.accent); p->drawEllipse(QPointF(x, y), 6, 6);
        p->setPen(t.muted); QFont f = o.font; f.setPixelSize(12); p->setFont(f); p->drawText(QRect(s.right() + 8, o.rect.top(), 40, o.rect.height()), Qt::AlignVCenter, QStringLiteral("%1 %").arg(pc)); }
    p->restore();
}
bool AppDelegate::editorEvent(QEvent* e, QAbstractItemModel* m, const QStyleOptionViewItem& o, const QModelIndex& i) {
    const QJsonObject a = i.data(AppModel::Json).toJsonObject(); const QString id = a["id"].toString();
    if (i.column() == AppModel::Output && e->type() == QEvent::MouseButtonRelease && static_cast<QMouseEvent*>(e)->button() == Qt::LeftButton) { Q_EMIT outputClicked(id, o.widget->mapToGlobal(o.rect.bottomLeft()) + QPoint(4, 26)); return true; }
    if (i.column() == AppModel::Volume && !a["cable"].toString().isEmpty() && (e->type() == QEvent::MouseButtonPress || e->type() == QEvent::MouseMove || e->type() == QEvent::MouseButtonRelease || e->type() == QEvent::MouseButtonDblClick)) {
        auto* me = static_cast<QMouseEvent*>(e); const QRect s = sliderRect(o.rect); const int x = int(me->position().x());
        if (x < o.rect.left() + 32 && dragApp_.isEmpty()) { if (e->type() == QEvent::MouseButtonRelease) Q_EMIT muteClicked(id, !a["mute"].toBool()); return true; }
        if (e->type() != QEvent::MouseButtonRelease && (me->buttons() & Qt::LeftButton)) { int pc = std::clamp((x - s.left()) * 200 / std::max(1, s.width()), 0, 200); if (std::abs(pc - 100) < 5) pc = 100; dragApp_ = id; dragPercent_ = pc; Q_EMIT volumeChanged(id, pc); const_cast<QWidget*>(o.widget)->update(); }
        else if (e->type() == QEvent::MouseButtonRelease) dragApp_.clear(); return true; }
    return QStyledItemDelegate::editorEvent(e, m, o, i);
}
} // namespace ns::ui

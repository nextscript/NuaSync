#include "controller.h"
#include "devices/virtual_cables.h"
#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>
#include <QSet>
#include <QUuid>

namespace ns {
static QString key(const ProcInfo& p) { return QStringLiteral("p:%1:%2").arg(p.pid).arg(p.start); }

Controller::Controller(QString path, QObject* parent)
    : QObject(parent), store_(std::move(path)), devices_([this] { devicesDirty_ = true; wake(); }), sessions_([this] { wake(); }) {
    SettingsStore::Source src; s_ = store_.load(&src, &notice_);
    if (src == SettingsStore::Source::Defaults && notice_.isEmpty()) save();
    loopback_ = CaptureNode::probeProcessLoopback();
    debounce_.setSingleShot(true); debounce_.setInterval(60); connect(&debounce_, &QTimer::timeout, this, &Controller::reconcile);
    tick_.setInterval(2000); connect(&tick_, &QTimer::timeout, this, &Controller::reconcile); tick_.start();
    debounce_.start();
}
Controller::~Controller() {
    tick_.stop(); debounce_.stop();
    for (const auto& id : direct_.keys()) releaseDirect(id);         // never leave apps pointing at a cable nobody serves
    for (auto& [k, r] : renders_) r->bus.inputs.publish({});
    for (auto& [k, c] : captures_) c->outputs.publish({});
}
void Controller::wake() { if (!wakePending_.exchange(true)) QMetaObject::invokeMethod(this, [this] { wakePending_ = false; debounce_.start(); }, Qt::QueuedConnection); }
void Controller::save() { QString e; if (!store_.save(s_, &e)) notice_ = QStringLiteral("Einstellungen konnten nicht gespeichert werden: ") + e; }

void Controller::reconcile() {
    if (devicesDirty_.exchange(false)) { devices_.refresh(); }
    sessions_.refresh(devices_); procs_.refresh();
    if (!gamesScan_.isValid() || gamesScan_.elapsed() > 60000) { QList<GameInstall> l; for (auto& p : systemGameProviders()) l += p->scan(); games_.setInstalls(l); gamesScan_.start(); }
    want_ = {};
    collectApps(); resolveCables(); routeApps(); checkThrough(); applyGraph();
    Q_EMIT changed();
}

void Controller::collectApps() {
    apps_.clear();
    for (const auto& p : procs_.all()) {
        if (p.appId.isEmpty()) continue;
        App& a = apps_[p.appId];
        if (a.id.isEmpty()) { a.id = p.appId; a.title = p.title; a.path = p.path; a.exe = p.exe; }
        a.pids << p.pid; a.window |= p.window; a.fullscreen |= p.fullscreen;
        if (!a.game.score && a.game.verdict == GameVerdict::None) {
            ProcessFacts f{p.path, p.appId, {}, p.window, p.fullscreen};
            const ProcInfo* x = &p; for (int i = 0; i < 8 && (x = procs_.parentOf(*x)); ++i) f.parentExeNames << x->exe.toLower();
            a.game = games_.classify(f, s_);
        }
    }
    for (int i = 0; i < sessions_.sessions().size(); ++i) {
        const auto& s = sessions_.sessions()[i]; if (s.systemSounds || !s.pid) continue;
        const auto p = procs_.all().constFind(s.pid); if (p == procs_.all().cend()) continue;
        if (auto it = apps_.find(p->appId); it != apps_.end()) { it->second.sessions << i; it->second.active |= s.active; }
    }
}

void Controller::resolveCables() {
    cables_.clear();
    for (const auto& c : s_.cables) {
        CableRt rt; rt.render = c.renderId; rt.capture = c.captureId;
        const Endpoint *r = devices_.find(rt.render), *k = devices_.find(rt.capture);
        if (rt.render.isEmpty() || rt.capture.isEmpty()) { rt.status = "notConnected"; rt.detail = "Noch kein virtuelles Kabel gewählt."; }
        else if (!c.enabled) rt.status = "disabled";
        else if (!r || r->capture || !k || !k->capture) { rt.status = "endpointMissing"; rt.detail = "Wiedergabe- oder Aufnahme-Endpunkt ist nicht aktiv."; }
        else { rt.status = "active"; rt.available = true; }
        cables_[c.id] = rt;
    }
}

QString Controller::checkMonitorDevice(const QString& ep) const {
    for (const auto& c : s_.cables) if (!ep.isEmpty() && ep == c.renderId) return QStringLiteral("Mithören auf einem virtuellen Kabel würde eine Rückkopplung erzeugen.");
    return {};
}

void Controller::link(const QString& from, const QString& to, float gain) { want_.links[from + '>' + to] = Link{nullptr, from, to, gain}; }

void Controller::releaseDirect(const QString& app) {
    const auto it = direct_.find(app); if (it == direct_.end()) return;
    for (auto p = it->previous.cbegin(); p != it->previous.cend(); ++p) policy_.setRenderEndpoint(p.key(), p.value());
    direct_.erase(it);
}

void Controller::routeApps() {
    QList<ProcNode> tree; for (const auto& p : procs_.all()) tree << ProcNode{p.pid, p.parent, p.start, p.appId};
    QHash<QString, QSet<QString>> mirrorOutputs;                          // cable -> endpoints where originals are audible
    for (auto& [id, a] : apps_) {
        a.route = resolveRoute(id, a.game.verdict, isSafetyExcluded(a.exe), s_);
        const Rule* rule = s_.rule(id); const QString cid = a.route.cableId;
        if (a.route.origin == RouteOrigin::SafetyExcluded) { a.status = "excluded"; continue; }
        if (cid.isEmpty()) {
            releaseDirect(id); a.status = a.sessions.isEmpty() ? "noAudio" : "default";
            // The user may have pointed the app at a cable in Windows itself.
            for (int i : a.sessions) for (const auto& c : s_.cables) if (cables_[c.id].available && cables_[c.id].render == sessions_.sessions()[i].endpointId) {
                a.status = a.route.blacklisted && c.autoGaming ? "windowsConflict" : "windowsDirect"; a.detail = c.name; ++cables_[c.id].sources; }
            continue;
        }
        CableRt& c = cables_[cid]; const Cable& cfg = *s_.cable(cid); ++c.sources;
        if (!c.available) { releaseDirect(id); a.status = "cableUnavailable"; a.detail = c.detail; continue; }
        QList<quint32> onCable, elsewhere;
        for (int i : a.sessions) { const auto& s = sessions_.sessions()[i]; (s.endpointId == c.render ? onCable : elsewhere) << s.pid; }
        Backend b = rule ? rule->backend : Backend::Auto;
        if (b == Backend::Auto) b = SUCCEEDED(loopback_) ? Backend::Mirror : Backend::Direct;
        // Never capture an app that already plays into this cable: the samples would arrive twice.
        if (!onCable.isEmpty()) {
            a.backend = "direct"; a.status = elsewhere.isEmpty() ? "directActive" : "directPartial";
            continue;
        }
        if (b == Backend::Direct) {
            a.backend = "direct";
            if (!s_.experimentalDirect || !policy_.available()) { releaseDirect(id); a.status = "manualRequired"; a.detail = "In den Windows-Soundeinstellungen das Kabel als Ausgabe der App wählen."; continue; }
            auto& d = direct_[id];
            if (d.cableId != cid) { if (!d.cableId.isEmpty()) { releaseDirect(id); } auto& n = direct_[id]; n.cableId = cid; n.since.start(); }
            auto& n = direct_[id];
            for (quint32 pid : elsewhere) if (!n.previous.contains(pid)) { QString prev; policy_.renderEndpoint(pid, prev); n.hr = policy_.setRenderEndpoint(pid, c.render); if (SUCCEEDED(n.hr)) n.previous[pid] = prev; }
            if (FAILED(n.hr)) { a.status = "error"; a.detail = "Windows hat die Zuweisung abgelehnt (" + hrText(n.hr) + ")."; }
            else if (a.sessions.isEmpty()) a.status = "waiting";
            else a.status = n.since.elapsed() < 6000 ? "pending" : "restartRequired";
            continue;
        }
        releaseDirect(id); a.backend = "mirror";
        if (FAILED(loopback_)) { a.status = "error"; a.detail = "Prozess-Aufnahme wird von diesem Windows nicht unterstützt (" + hrText(loopback_) + ")."; continue; }
        if (elsewhere.isEmpty()) { a.status = "waiting"; continue; }
        QList<quint32> foreign{quint32(QCoreApplication::applicationPid())};
        for (const auto& s : sessions_.sessions()) if (s.pid && procs_.all().value(s.pid).appId != id) foreign << s.pid;
        QList<quint32> conflicts; const auto roots = disjointRoots(tree, elsewhere, foreign, &conflicts);
        const float g = rule ? (rule->mute ? 0.0f : dbToLinear(rule->gainDb)) : 1.0f;
        bool running = !roots.isEmpty(); HRESULT hr = S_OK;
        for (quint32 pid : roots) {
            const QString k = key(procs_.all()[pid]); want_.procs[k] = pid; link(k, "r:" + cid, g);
            const auto n = captures_.find(k); if (n == captures_.end() || n->second->state() != NodeState::Running) running = false; if (n != captures_.end() && n->second->state() == NodeState::Waiting) hr = n->second->lastError();
        }
        if (!roots.isEmpty()) { want_.renders["r:" + cid] = c.render; want_.busGain["r:" + cid] = cfg.mute ? 0.0f : dbToLinear(cfg.gainDb); }
        for (int i : a.sessions) mirrorOutputs[cid] << sessions_.sessions()[i].endpointId;
        if (!conflicts.isEmpty()) { a.status = "treeConflict"; a.detail = "Ein Unterprozess gehört zu einer anderen Audioquelle und lässt sich nicht trennen."; }
        else if (FAILED(hr)) { a.status = "error"; a.detail = "Aufnahme fehlgeschlagen (" + hrText(hr) + ")."; }
        else a.status = running ? "mirrorActive" : "pending";
    }
    for (const auto& id : direct_.keys()) if (!apps_.contains(id)) direct_.remove(id);      // process ended

    const Cable* master = s_.master(); const bool masterOn = master && cables_[master->id].available;
    const Endpoint* def = devices_.defaultRender();
    for (const auto& c : s_.cables) {
        CableRt& rt = cables_[c.id]; if (!rt.available) continue;
        const QString src = "e:" + rt.capture;
        if (!c.isMaster && c.masterSend && masterOn && cables_[master->id].render != rt.render && cables_[master->id].capture != rt.capture) {
            const QString bus = "r:" + master->id; want_.endpoints[src] = rt.capture; link(src, bus, dbToLinear(c.masterSendGainDb)); want_.renders[bus] = cables_[master->id].render;
            want_.busGain[bus] = master->mute ? 0.0f : dbToLinear(master->gainDb);
        }
        if (!c.monitor) { rt.monitorStatus = "off"; continue; }
        const QString out = c.monitorDevice.isEmpty() ? (def ? def->id : QString()) : c.monitorDevice;
        if (out.isEmpty() || !devices_.find(out)) { rt.monitorStatus = "deviceMissing"; continue; }       // no silent fallback to another device
        if (!checkMonitorDevice(out).isEmpty()) { rt.monitorStatus = "feedback"; continue; }
        bool audible = mirrorOutputs[c.id].contains(out);
        if (c.isMaster) for (const auto& k : s_.cables) if (!k.isMaster && k.masterSend && mirrorOutputs[k.id].contains(out)) audible = true;
        if (audible) { rt.monitorStatus = "suppressed"; continue; }                                       // original is already audible there
        if (!c.isMaster && c.masterSend && masterOn && master->monitor) rt.overlap = true;
        const QString bus = "r:mon:" + c.id; want_.endpoints[src] = rt.capture; link(src, bus, 1.0f); want_.renders[bus] = out; want_.busGain[bus] = 1.0f; rt.monitorStatus = "on";
    }
}

// Does the sound that goes into a cable come out on its recording side? Virtual mixers (VB-Matrix, Voicemeeter)
// only pass it on if the user connected both there. Compares levels while something plays; no test tones, nothing
// is stored. The recording side stays open only until the answer is yes.
void Controller::checkThrough() {
    QSet<QString> valid;
    for (const auto& c : s_.cables) {
        CableRt& rt = cables_[c.id]; if (!rt.available) continue;
        const QString pair = rt.render + '|' + rt.capture, src = "e:" + rt.capture; valid << pair;
        Through& t = through_[pair]; if (t.ok) { rt.through = "ok"; continue; }
        if (!t.since.isValid()) t.since.start();
        if (t.since.elapsed() >= 1500) {                    // peaks accumulate in the audio threads between two looks
            t.since.restart(); float in[2] = {0, 0}, out = 0; devices_.peak(rt.render, in); float sent = std::max(in[0], in[1]);
            if (const auto r = renders_.find("r:" + c.id); r != renders_.end()) sent = std::max({sent, r->second->bus.meter.takePeak(0), r->second->bus.meter.takePeak(1)});
            const auto k = captures_.find(src); const bool listening = k != captures_.end() && k->second->state() == NodeState::Running;
            if (listening) out = std::max(k->second->meter.takePeak(0), k->second->meter.takePeak(1));
            t.signal = sent > 0.0005f;
            if (listening && t.signal) { if (out > sent * 0.01f) { t.ok = true; t.silent = 0; } else ++t.silent; }
        }
        if (t.ok) { rt.through = "ok"; continue; }
        if (t.silent >= 3) { rt.through = "blocked"; const auto* e = devices_.find(rt.capture); rt.detail = "Am Ausgang „" + (e ? e->name : QString()) + "“ kommt kein Ton an."; }
        if (t.signal || t.silent) want_.endpoints[src] = rt.capture;
    }
    through_.removeIf([&](const auto& it) { return !valid.contains(it.key()); });
}

void Controller::applyGraph() {
    // Remove first (old path stops before a new one starts), then create, then publish the input lists.
    QSet<QString> touchedOut, touchedIn;
    for (auto it = links_.begin(); it != links_.end();) if (!want_.links.contains(it->first) || !want_.renders.contains(it->second.to)) { touchedOut << it->second.from; touchedIn << it->second.to; it = links_.erase(it); } else ++it;
    for (auto& [k, r] : renders_) { const auto w = want_.renders.find(k); if (w == want_.renders.end() || w->second != r->device()) for (auto& [lk, l] : links_) if (l.to == k) touchedIn << k; }
    for (auto it = renders_.begin(); it != renders_.end();) { const auto w = want_.renders.find(it->first); if (w == want_.renders.end() || w->second != it->second->device()) { it->second->stop(); touchedIn << it->first; it = renders_.erase(it); } else ++it; }
    for (auto& [k, dev] : want_.renders) { auto& r = renders_[k]; if (!r) { r = std::make_shared<RenderNode>(dev); r->bus.gain.setTarget(want_.busGain[k]); r->bus.gain.snap(); touchedIn << k; } else r->bus.gain.setTarget(want_.busGain[k]); }
    for (auto& [k, pid] : want_.procs) if (!captures_.contains(k)) captures_[k] = CaptureNode::process(pid);
    for (auto& [k, ep] : want_.endpoints) if (!captures_.contains(k)) captures_[k] = CaptureNode::endpoint(ep);
    for (auto& [k, w] : want_.links) {
        auto& l = links_[k];
        if (!l.in) { l = w; l.in = std::make_shared<MixInput>(); l.in->gain.setTarget(w.gain); l.in->gain.snap(); touchedOut << w.from; touchedIn << w.to; }
        l.gain = w.gain; l.in->gain.setTarget(w.gain);
    }
    for (const auto& k : touchedIn) if (const auto r = renders_.find(k); r != renders_.end()) { RcuList<MixInput>::Vec v; for (auto& [lk, l] : links_) if (l.to == k) v.push_back(l.in); r->second->bus.inputs.publish(std::move(v)); }
    for (const auto& k : touchedOut) if (const auto c = captures_.find(k); c != captures_.end()) { RcuList<MixInput>::Vec v; for (auto& [lk, l] : links_) if (l.from == k) v.push_back(l.in); c->second->outputs.publish(std::move(v)); }
    for (auto it = captures_.begin(); it != captures_.end();) if (!want_.procs.contains(it->first) && !want_.endpoints.contains(it->first)) { it->second->stop(); it = captures_.erase(it); } else ++it;
    bool fresh = false;
    for (auto& [k, r] : renders_) { fresh |= r->state() == NodeState::Stopped; r->start(); }
    for (auto& [k, c] : captures_) { fresh |= c->state() == NodeState::Stopped; c->start(); }
    if (fresh) QTimer::singleShot(400, this, [this] { debounce_.start(); });                               // report "active" only once audio threads run
}

// ---------------------------------------------------------------------------------------------- commands
void Controller::setRule(const QString& app, const std::optional<Rule>& r) { s_.rules.removeIf([&](const Rule& x) { return x.appId == app; }); if (r) s_.rules << *r; }

QJsonObject Controller::handle(const QJsonObject& m) {
    const QString cmd = m["cmd"].toString(); const QJsonObject ok{{"ok", true}};
    auto title = [&](const QString& app) { const auto it = apps_.find(app); return it != apps_.end() ? it->second.title : app.section('\\', -1); };
    auto ruleOf = [&](const QString& app) { if (const Rule* r = s_.rule(app)) return *r; Rule r; r.appId = app; r.displayName = title(app); if (const auto it = apps_.find(app); it != apps_.end()) r.cableId = it->second.route.cableId; return r; };
    auto done = [&] { save(); debounce_.start(); return ok; };
    Cable* c = s_.cable(m["cable"].toString()); const QString app = m["app"].toString();

    if (cmd == "route") {                      // apps[], target: cable id | "" (Windows default)
        const QString target = m["target"].toString(); const Cable* t = s_.cable(target);
        if (!target.isEmpty() && !t) return err("unknownCable", "Unbekanntes Kabel.");
        QStringList list; for (const auto& v : m["apps"].toArray()) list << v.toString(); if (list.isEmpty() || list.size() > 500) return err("invalid", "Keine Programme ausgewählt.");
        QStringList black; if (t) for (const auto& a : list) if (t->blacklist.contains(a)) black << title(a);
        if (!black.isEmpty() && !m["removeFromBlacklist"].toBool()) return err("blacklisted", black.join(", ") + " steht auf der Blacklist dieses Kabels.");
        QList<QPair<QString, std::optional<Rule>>> undo; QJsonArray results;
        for (const auto& a : list) {
            const auto it = apps_.find(a); const bool bad = a.isEmpty() || a.size() > 1024 || (it != apps_.end() && isSafetyExcluded(it->second.exe)) || (it == apps_.end() && !s_.rule(a));
            results << QJsonObject{{"app", a}, {"ok", !bad}, {"error", bad ? "Dieses Programm kann nicht zugewiesen werden." : ""}}; if (bad) continue;
            const Rule* old = s_.rule(a); undo.append({a, old ? std::optional<Rule>(*old) : std::nullopt});
            if (t) s_.cable(target)->blacklist.removeAll(a);
            // "Standard" needs an explicit rule only where the gaming automatic would take over again.
            if (target.isEmpty() && !(it != apps_.end() && it->second.game.verdict == GameVerdict::Game)) setRule(a, std::nullopt);
            else { Rule r = ruleOf(a); r.cableId = target; setRule(a, r); }
        }
        if (!undo.isEmpty()) undo_ = undo;
        auto r = done(); r["results"] = results; return r;
    }
    if (cmd == "undo") { if (undo_.isEmpty()) return err("nothing", "Nichts rückgängig zu machen."); for (const auto& [a, r] : std::exchange(undo_, {})) setRule(a, r && (r->cableId.isEmpty() || s_.cable(r->cableId)) ? r : std::nullopt); return done(); }
    if (cmd == "source") {                     // app + gainDb / mute / backend
        if (app.isEmpty() || (!s_.rule(app) && !apps_.contains(app))) return err("unknownApp", "Unbekanntes Programm.");
        Rule r = ruleOf(app); if (r.cableId.isEmpty()) return err("notRouted", "Die Lautstärke gilt für die Kopie im Kabel. Weise das Programm zuerst einem Kabel zu.");
        if (m.contains("gainDb")) r.gainDb = std::clamp(m["gainDb"].toDouble(), -60.0, 12.0);
        if (m.contains("mute")) r.mute = m["mute"].toBool();
        if (m.contains("backend")) r.backend = Backend(std::clamp(m["backend"].toInt(), 0, 2));
        setRule(app, r); return done();
    }
    if (cmd == "markGame") {
        const QString mode = m["mode"].toString(); if (app.isEmpty() || (mode != "allow" && mode != "deny" && mode != "clear")) return err("invalid", "Ungültiger Aufruf.");
        s_.gameAllow.removeAll(app); s_.gameDeny.removeAll(app); if (mode == "allow") s_.gameAllow << app; else if (mode == "deny") s_.gameDeny << app; return done();
    }
    if (cmd == "blacklist") {
        if (!c || c->isMaster) return err("unknownCable", "Unbekanntes Kabel."); if (app.isEmpty() || app.size() > 1024) return err("invalid", "Ungültiger Eintrag.");
        c->blacklist.removeAll(app); if (m["add"].toBool()) c->blacklist << app; return done();
    }
    if (cmd == "cableAdd") {
        const QString name = m["name"].toString(); if (const QString e = validateCableName(name, s_); !e.isEmpty()) return err("name", e); if (s_.cables.size() >= 17) return err("limit", "Höchstens 16 Kabel sind möglich.");
        Cable n; n.id = QUuid::createUuid().toString(QUuid::WithoutBraces); n.name = name; const auto at = std::find_if(s_.cables.begin(), s_.cables.end(), [](const Cable& x) { return x.isMaster; }); s_.cables.insert(at, n);
        auto r = done(); r["cable"] = n.id; return r;
    }
    if (cmd == "cableRemove") {
        if (!c || c->isMaster) return err("unknownCable", "Dieses Kabel kann nicht gelöscht werden.");
        const int used = int(std::count_if(s_.rules.begin(), s_.rules.end(), [&](const Rule& r) { return r.cableId == c->id; }));
        if (used && !m["force"].toBool()) return err("hasAssignments", QString("Diesem Kabel sind noch %1 Programme zugewiesen. Sie gehen zurück auf Standard.").arg(used));
        const QString id = c->id; s_.rules.removeIf([&](const Rule& r) { return r.cableId == id; }); s_.cables.removeIf([&](const Cable& x) { return x.id == id; }); undo_.clear(); return done();
    }
    if (cmd == "cableSet") {
        if (!c) return err("unknownCable", "Unbekanntes Kabel."); Cable n = *c;
        if (m.contains("name")) { n.name = m["name"].toString(); if (const QString e = validateCableName(n.name, s_, n.id); !e.isEmpty()) return err("name", e); }
        if (m.contains("enabled")) n.enabled = m["enabled"].toBool();
        if (m.contains("gainDb")) n.gainDb = std::clamp(m["gainDb"].toDouble(), -60.0, 0.0);
        if (m.contains("mute")) n.mute = m["mute"].toBool();
        if (m.contains("monitorDevice")) { n.monitorDevice = m["monitorDevice"].toString(); if (const QString e = checkMonitorDevice(n.monitorDevice); !e.isEmpty()) return err("feedback", e); }
        if (m.contains("monitor")) n.monitor = m["monitor"].toBool();
        if (m.contains("masterSend")) { if (n.isMaster && m["masterSend"].toBool()) return err("feedback", "Der Master kann nicht seine eigene Quelle sein."); n.masterSend = m["masterSend"].toBool(); }
        if (m.contains("masterSendGainDb")) n.masterSendGainDb = std::clamp(m["masterSendGainDb"].toDouble(), -60.0, 12.0);
        if (m.contains("renderId") || m.contains("captureId")) {      // both empty: disconnect
            n.renderId = m["renderId"].toString(); n.captureId = m["captureId"].toString(); const Endpoint *r = devices_.find(n.renderId), *k = devices_.find(n.captureId);
            if (!n.renderId.isEmpty() || !n.captureId.isEmpty()) {
                if (!r || r->capture || !k || !k->capture) return err("endpoint", "Bitte einen Wiedergabe- und einen Aufnahme-Endpunkt wählen.");
                for (const auto& o : s_.cables) if (o.id != n.id && (o.renderId == n.renderId || o.captureId == n.captureId || o.monitorDevice == n.renderId)) return err("feedback", "Dieser Endpunkt wird bereits von „" + o.name + "“ verwendet.");
            }
        }
        if (m.contains("autoGaming")) {
            n.autoGaming = m["autoGaming"].toBool(); if (n.autoGaming && n.isMaster) return err("invalid", "Der Master kann kein Gaming-Ziel sein.");
            if (n.autoGaming) for (auto& o : s_.cables) if (o.id != n.id && o.autoGaming) { if (!m["replaceGaming"].toBool()) return err("gamingTargetExists", "„" + o.name + "“ ist bereits das Gaming-Standardziel."); o.autoGaming = false; }
        }
        *s_.cable(n.id) = n; return done();
    }
    if (cmd == "options") { if (m.contains("experimentalDirect")) s_.experimentalDirect = m["experimentalDirect"].toBool(); if (m.contains("backgroundEngine")) s_.backgroundEngine = m["backgroundEngine"].toBool(); if (!s_.experimentalDirect) for (const auto& a : direct_.keys()) releaseDirect(a); return done(); }
    if (cmd == "refresh") { devicesDirty_ = true; gamesScan_.invalidate(); debounce_.start(); return ok; }
    if (cmd == "clearNotice") { notice_.clear(); return ok; }
    if (cmd == "diagnostics") return {{"ok", true}, {"report", diagnostics()}};
    if (cmd == "shutdown") { QTimer::singleShot(0, this, &Controller::quitRequested); return ok; }
    return err("unknownCommand", "Unbekannter Befehl.");
}

// ---------------------------------------------------------------------------------------------- state
QJsonObject Controller::state() const {
    static const char* verdicts[] = {"none", "suggested", "game", "excluded"}; static const char* origins[] = {"default", "manual", "gaming", "excluded"};
    QJsonArray apps, cables, devs; QSet<QString> seen;
    for (const auto& [id, a] : apps_) {
        seen << id; const Rule* r = s_.rule(id); QJsonArray pids; for (auto p : a.pids) pids << double(p);
        QString out; for (int i : a.sessions) if (const auto* e = devices_.find(sessions_.sessions()[i].endpointId)) { out = e->name; if (sessions_.sessions()[i].active) break; }
        apps << QJsonObject{{"id", id}, {"title", a.title}, {"exe", a.exe}, {"path", a.path}, {"pids", pids}, {"window", a.window}, {"hasSession", !a.sessions.isEmpty()}, {"active", a.active}, {"output", out},
            {"game", verdicts[int(a.game.verdict)]}, {"gameReason", a.game.reason}, {"gameTitle", a.game.title}, {"score", a.game.score}, {"cable", a.route.cableId}, {"origin", origins[int(a.route.origin)]}, {"blacklisted", a.route.blacklisted},
            {"status", a.status}, {"detail", a.detail}, {"backend", a.backend}, {"backendMode", r ? int(r->backend) : 0}, {"gainDb", r ? r->gainDb : 0.0}, {"mute", r && r->mute}, {"running", true}};
    }
    for (const auto& r : s_.rules) if (!seen.contains(r.appId)) apps << QJsonObject{{"id", r.appId}, {"title", r.displayName}, {"exe", r.appId.section('\\', -1)}, {"cable", r.cableId}, {"origin", "manual"}, {"status", "notRunning"}, {"game", "none"}, {"gainDb", r.gainDb}, {"mute", r.mute}, {"backendMode", int(r.backend)}, {"running", false}};
    for (const auto& c : s_.cables) { auto o = toJson(c); const auto rt = cables_.value(c.id); o["status"] = rt.status; o["detail"] = rt.detail; o["available"] = rt.available; o["sources"] = rt.sources; o["monitorStatus"] = rt.monitorStatus; o["overlap"] = rt.overlap; o["through"] = rt.through;
        const auto name = [&](const QString& id) { const auto* e = devices_.find(id); return e ? e->name : QString(); }; o["renderName"] = name(rt.render); o["captureName"] = name(rt.capture); cables << o; }
    for (const auto& e : devices_.endpoints()) devs << QJsonObject{{"id", e.id}, {"name", e.name}, {"capture", e.capture}, {"default", e.isDefault}};
    QJsonArray avail; for (const auto& v : virtualCables(devices_.endpoints())) avail << QJsonObject{{"renderId", v.render.id}, {"renderName", v.render.name}, {"captureId", v.capture.id}, {"captureName", v.capture.name}};
    return {{"type", "state"}, {"apps", apps}, {"cables", cables}, {"devices", devs}, {"available", avail}, {"notice", notice_}, {"canUndo", !undo_.isEmpty()},
            {"processLoopback", SUCCEEDED(loopback_)}, {"policyAvailable", policy_.available()}, {"experimentalDirect", s_.experimentalDirect}, {"backgroundEngine", s_.backgroundEngine}};
}

QJsonObject Controller::meters() {
    auto r3 = [](float f) { return std::round(double(f) * 1000) / 1000; };
    QJsonObject a, c;
    for (const auto& [id, app] : apps_) { float m[2] = {0, 0}; for (int i : app.sessions) { float p[2]; sessions_.sessions()[i].peak(p); m[0] = std::max(m[0], p[0]); m[1] = std::max(m[1], p[1]); } if (m[0] > 0.0005f || m[1] > 0.0005f) a[id] = QJsonArray{r3(m[0]), r3(m[1])}; }
    for (const auto& cb : s_.cables) { const auto rt = cables_.value(cb.id); if (!rt.available) continue; float p[2]; devices_.peak(rt.render, p);  if (p[0] > 0.0005f || p[1] > 0.0005f) c[cb.id] = QJsonArray{r3(p[0]), r3(p[1])}; }
    return {{"type", "meters"}, {"a", a}, {"c", c}};
}

QJsonObject Controller::diagnostics() const {
    static const char* st[] = {"stopped", "starting", "running", "waiting"}; QJsonArray cap, ren, lnk;
    for (const auto& [k, n] : captures_) cap << QJsonObject{{"key", k}, {"state", st[int(n->state())]}, {"lastError", hrText(n->lastError())}, {"reopens", int(n->reopens())}, {"frames", double(n->frames())}, {"ageMs", n->ageMs()}, {"discontinuities", int(n->discontinuities())}};
    for (const auto& [k, n] : renders_) ren << QJsonObject{{"key", k}, {"device", n->device()}, {"state", st[int(n->state())]}, {"lastError", hrText(n->lastError())}, {"reopens", int(n->reopens())}, {"glitches", int(n->glitches())}, {"delayMs", n->delayMs()}, {"periodFrames", n->periodFrames()}, {"levelFrames", n->levelFrames()}, {"rmsL", n->bus.meter.rms(0)}, {"rmsR", n->bus.meter.rms(1)}};
    for (const auto& [k, l] : links_) lnk << QJsonObject{{"key", k}, {"gain", l.gain}, {"underruns", int(l.in->underruns())}, {"overflowFrames", double(l.in->ring.overflowFrames())}, {"skippedFrames", double(l.in->skippedFrames())}, {"queuedFrames", double(l.in->ring.readable())}, {"ratio", l.in->ratio()}, {"reserveFrames", int(l.in->reserve())}, {"rmsL", l.in->meter.rms(0)}};
    FILETIME c{}, x{}, k{}, u{}; GetProcessTimes(GetCurrentProcess(), &c, &x, &k, &u); auto ms = [](FILETIME f) { return double((quint64(f.dwHighDateTime) << 32) | f.dwLowDateTime) / 10000; };
    return {{"version", NUASYNC_VERSION}, {"os", QSysInfo::prettyProductName()}, {"kernel", QSysInfo::kernelVersion()}, {"processLoopback", hrText(loopback_)}, {"cpuTimeMs", ms(k) + ms(u)}, {"captures", cap}, {"renders", ren}, {"links", lnk}, {"games", games_.installs().size()}, {"state", state()}};
}
} // namespace ns

#pragma once
#include "capture/capture_node.h"
#include "devices/device_manager.h"
#include "game_detection/game_detector.h"
#include "processes/process_catalog.h"
#include "render/render_node.h"
#include "routing/policy_config.h"
#include "sessions/session_manager.h"
#include "settings/settings_store.h"
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <map>
#include <optional>

namespace ns {
// Owns the settings and the audio graph. Runs on the engine's control thread; audio runs on StreamNode threads.
class Controller : public QObject {
    Q_OBJECT
public:
    Controller(QString settingsPath, QObject* parent = nullptr);
    ~Controller() override;
    QJsonObject handle(const QJsonObject& cmd);      // one IPC command -> reply
    QJsonObject state() const;
    QJsonObject meters();
    QJsonObject diagnostics() const;
    bool background() const { return s_.backgroundEngine; }
Q_SIGNALS:
    void changed();
    void quitRequested();
private:
    struct App {                                      // one row: all processes with the same app id
        QString id, title, path, exe; QList<quint32> pids; bool window = false, fullscreen = false;
        GameResult game; RouteDecision route; QList<int> sessions; bool active = false;
        QString status, detail, backend;
    };
    struct CableRt { QString render, capture, status, detail, monitorStatus, through; bool available = false, overlap = false; int sources = 0; };
    struct Link { std::shared_ptr<MixInput> in; QString from, to; float gain = 1; };
    struct Through { QElapsedTimer since; int silent = 0; bool signal = false, ok = false; };
    struct DirectState { QString cableId; QElapsedTimer since; QHash<quint32, QString> previous; HRESULT hr = S_OK; };

    void wake();                                      // thread-safe, coalesced
    void reconcile();
    void collectApps();
    void resolveCables();
    void routeApps();
    void releaseDirect(const QString& appId);
    void link(const QString& from, const QString& to, float gain);
    void checkThrough();
    void applyGraph();
    void save();
    QString checkMonitorDevice(const QString& endpoint) const;
    QJsonObject err(const QString& code, const QString& text) const { return {{"ok", false}, {"code", code}, {"error", text}}; }
    void setRule(const QString& app, const std::optional<Rule>& r);

    SettingsStore store_; Settings s_; QString notice_;
    std::atomic<bool> devicesDirty_{true}, wakePending_{false};
    DeviceManager devices_; SessionManager sessions_; ProcessCatalog procs_; GameDetector games_; PolicyConfig policy_;
    HRESULT loopback_ = E_PENDING; QElapsedTimer gamesScan_;
    std::map<QString, App> apps_; QHash<QString, CableRt> cables_; QHash<QString, DirectState> direct_; QHash<QString, Through> through_;
    // Wanted graph of the current pass and running nodes. Keys: "p:<pid>:<start>", "e:<endpoint>", "r:<bus>"
    struct Want { std::map<QString, quint32> procs; std::map<QString, QString> endpoints; std::map<QString, QString> renders; std::map<QString, float> busGain; std::map<QString, Link> links; } want_;
    std::map<QString, std::shared_ptr<CaptureNode>> captures_; std::map<QString, std::shared_ptr<RenderNode>> renders_; std::map<QString, Link> links_;
    QList<QPair<QString, std::optional<Rule>>> undo_;
    QTimer tick_, debounce_;
};
} // namespace ns

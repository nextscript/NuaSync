#pragma once
#include "routing/model.h"

namespace ns {
// Versioned INI file. Written to a temporary file, validated, then swapped in atomically; the
// previous version is kept as .bak and used if the main file is damaged.
class SettingsStore {
public:
    enum class Source { Main, Backup, Defaults };
    explicit SettingsStore(QString path) : path_(std::move(path)) {}
    Settings load(Source* source = nullptr, QString* message = nullptr) const;
    bool save(const Settings& s, QString* error = nullptr) const;
    const QString& path() const { return path_; }
    static QString defaultPath();        // honours portable mode (file "portable.txt" next to the exe)
    static bool parse(const QString& file, Settings& out, QString* error);
private:
    QString path_;
};
} // namespace ns

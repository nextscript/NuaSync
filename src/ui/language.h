#pragma once
#include <QList>
#include <QString>
#include <QStringList>
class QSettings;
namespace ns::ui {
class EngineLink;
struct Language { const char *code, *name; };            // name in the language itself
const QList<Language>& languages();
QString pickLanguage(const QStringList& wanted);          // first supported one of e.g. {"pt-PT", "en-US"}; English if none
QString currentLanguage(const QSettings& prefs);          // the user's choice or, by default, the Windows display language
void installLanguage(const QString& code);                // replaces the active translation, also for Qt's own dialogs
QString engineText(const QString& german);                // texts that arrive from the engine
// "Kabel A" and "Kabel B" follow the language as long as the user has not renamed them.
void localizeCableNames(EngineLink* link, QSettings* prefs, const QString& code);
} // namespace ns::ui

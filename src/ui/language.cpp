#include "language.h"
#include "engine_link.h"
#include <QApplication>
#include <QLocale>
#include <QRegularExpression>
#include <QSettings>
#include <QTranslator>
#include <memory>

namespace ns::ui {
const QList<Language>& languages() {
    static const QList<Language> l{{"de", "Deutsch"}, {"en", "English"}, {"es", "Español"}, {"fr", "Français"}, {"it", "Italiano"}, {"nl", "Nederlands"},
        {"pl", "Polski"}, {"pt_BR", "Português (Brasil)"}, {"el", "Ελληνικά"}, {"tr", "Türkçe"}, {"ru", "Русский"}, {"ja", "日本語"}, {"zh_CN", "简体中文"}};
    return l;
}
QString pickLanguage(const QStringList& wanted) {
    for (QString w : wanted) {
        w.replace('-', '_'); const QString base = w.section('_', 0, 0).toLower();
        if (base == "zh" && (w.contains("Hant") || w.contains("TW") || w.contains("HK") || w.contains("MO"))) continue;     // only simplified Chinese is available
        for (const auto& l : languages()) if (QString(l.code).section('_', 0, 0) == base) return l.code;
    }
    return "en";
}
QString currentLanguage(const QSettings& p) {
    const QString c = p.value("language", "system").toString(); for (const auto& l : languages()) if (c == l.code) return c;
    return pickLanguage(QLocale::system().uiLanguages());
}
// Qt has no Greek translation: the texts of its standard buttons and text field menus that NuaSync shows.
class GreekQt : public QTranslator {
public:
    bool isEmpty() const override { return false; }
    QString translate(const char* context, const char* s, const char*, int) const override {
        static const QHash<QByteArray, QString> t{{"OK", "OK"}, {"&Yes", "&Ναι"}, {"&No", "Ό&χι"}, {"Cancel", "Άκυρο"}, {"Close", "Κλείσιμο"}, {"Save", "Αποθήκευση"}, {"&Undo", "&Αναίρεση"}, {"&Redo", "Α&κύρωση αναίρεσης"},
            {"Cu&t", "Απο&κοπή"}, {"&Copy", "Αντι&γραφή"}, {"&Paste", "&Επικόλληση"}, {"Delete", "Διαγραφή"}, {"Select All", "Επιλογή όλων"}};
        const QByteArray c(context); return c == "QPlatformTheme" || c == "QLineEdit" || c == "QWidgetTextControl" ? t.value(s) : QString();
    }
};
void installLanguage(const QString& code) {
    // Japanese and Chinese need a matching Windows font; otherwise Windows falls back to an old bitmap font. theme.cpp reads this.
    qApp->setProperty("uiFont", code == "ja" ? "\"Yu Gothic UI\", \"Meiryo UI\", \"Segoe UI\"" : code == "zh_CN" ? "\"Microsoft YaHei UI\", \"Segoe UI\"" : "\"Segoe UI\"");
    static std::unique_ptr<QTranslator> app, qt; app.reset(); qt.reset();            // the destructor also removes them
    if (auto t = std::make_unique<QTranslator>(); t->load("qt_" + code, QCoreApplication::applicationDirPath() + "/translations")) { QCoreApplication::installTranslator(t.get()); qt = std::move(t); }
    else if (code == "el") { qt = std::make_unique<GreekQt>(); QCoreApplication::installTranslator(qt.get()); }
    if (auto t = std::make_unique<QTranslator>(); code != "de" && t->load(":/i18n/nuasync_" + code + ".qm")) { QCoreApplication::installTranslator(t.get()); app = std::move(t); }
}

QString engineText(const QString& s) {
    static const char* const known[] = {
        QT_TRANSLATE_NOOP("Engine", "%1, Vollbild"), QT_TRANSLATE_NOOP("Engine", "%1, gestartet durch %2"), QT_TRANSLATE_NOOP("Engine", "Installationsordner von %1 (ID %2)"), QT_TRANSLATE_NOOP("Engine", "Spieldatei laut %1 (ID %2)"),
        QT_TRANSLATE_NOOP("Engine", "Manuell als „kein Spiel“ markiert"), QT_TRANSLATE_NOOP("Engine", "Manuell als Spiel markiert"), QT_TRANSLATE_NOOP("Engine", "Launcher/Hilfsprogramm"),
        QT_TRANSLATE_NOOP("Engine", "Windows hat die Zuweisung abgelehnt (%1)."), QT_TRANSLATE_NOOP("Engine", "Prozess-Aufnahme wird von diesem Windows nicht unterstützt (%1)."), QT_TRANSLATE_NOOP("Engine", "Aufnahme fehlgeschlagen (%1)."),
        QT_TRANSLATE_NOOP("Engine", "Einstellungen konnten nicht gespeichert werden: %1"), QT_TRANSLATE_NOOP("Engine", "Einstellungen beschädigt (%1), letzter gültiger Stand geladen."), QT_TRANSLATE_NOOP("Engine", "Einstellungen beschädigt (%1), Standardwerte geladen."),
        QT_TRANSLATE_NOOP("Engine", "nicht vorhanden"), QT_TRANSLATE_NOOP("Engine", "Format ungültig"), QT_TRANSLATE_NOOP("Engine", "Schema-Version fehlt"), QT_TRANSLATE_NOOP("Engine", "Schema-Version %1 ist neuer als dieses Programm"), QT_TRANSLATE_NOOP("Engine", "keine gültigen Kabel"),
        QT_TRANSLATE_NOOP("Engine", "Schreiben fehlgeschlagen"), QT_TRANSLATE_NOOP("Engine", "Validierung fehlgeschlagen: %1"), QT_TRANSLATE_NOOP("Engine", "Ersetzen fehlgeschlagen (Fehler %1)")};
    if (s.isEmpty()) return s;
    for (const char* k : known) {
        const QString pattern = QRegularExpression::escape(QString::fromUtf8(k)).replace("\\%1", "(.+)").replace("\\%2", "(.+)");
        const auto m = QRegularExpression("^" + pattern + "$").match(s); if (!m.hasMatch()) continue;
        const QString t = QCoreApplication::translate("Engine", k); const int n = m.lastCapturedIndex();
        return n == 0 ? t : n == 1 ? t.arg(engineText(m.captured(1))) : t.arg(engineText(m.captured(1)), engineText(m.captured(2)));
    }
    return QCoreApplication::translate("Cable", s.toUtf8().constData());          // name checks (routing/model.cpp)
}

void localizeCableNames(EngineLink* link, QSettings* prefs, const QString& code) {
    const QString old = prefs->value("nameLanguage", "de").toString(); if (old == code) return;
    QTranslator from, to; (void)from.load(":/i18n/nuasync_" + old + ".qm"); (void)to.load(":/i18n/nuasync_" + code + ".qm");
    const auto in = [](const QTranslator& t, const char* s) { const QString r = t.translate("Names", s); return r.isEmpty() ? QString::fromUtf8(s) : r; };
    for (const char* n : {QT_TRANSLATE_NOOP("Names", "Kabel A"), QT_TRANSLATE_NOOP("Names", "Kabel B")})
        for (const auto& v : link->state()["cables"].toArray()) if (const auto c = v.toObject(); c["name"].toString() == in(from, n)) link->send({{"cmd", "cableSet"}, {"cable", c["id"]}, {"name", in(to, n)}});
    prefs->setValue("nameLanguage", code);
}
} // namespace ns::ui

// Language detection and switching, and renaming a cable on its card: double click, type, Enter. Uses the real card and the real engine (own pipe and settings).
// Usage: nuasync_uitest <settings file>
#include "language.h"
#include "main_window.h"
#include <QComboBox>
#include <QSettings>
#include <QTemporaryDir>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTest>
using namespace ns::ui;

int main(int argc, char** argv) {
    QApplication app(argc, argv); int fail = 0;
    auto check = [&](const char* n, bool ok) { printf("%s %s\n", ok ? "PASS" : "FAIL", n); fflush(stdout); fail += !ok; };
    EngineLink link(QString("NuaSync.UiTest.%1").arg(QCoreApplication::applicationPid()), QString::fromLocal8Bit(argc > 1 ? argv[1] : "uitest.ini")); link.begin();
    if (!QTest::qWaitFor([&] { return !link.state()["cables"].toArray().isEmpty(); }, 15000)) { check("Engine verbunden", false); return 1; }
    const auto name = [&] { return link.state()["cables"].toArray()[0].toObject()["name"].toString(); };
    CableCard card(&link, link.state()["cables"].toArray()[0].toObject()["id"].toString(), false); QObject::connect(&link, &EngineLink::stateChanged, &card, &CableCard::refresh); card.refresh(); card.resize(400, 400); card.show(); card.activateWindow(); QTest::qWait(300);
    auto* label = card.findChild<QLabel*>("cardTitle"); auto* edit = card.findChild<QLineEdit*>();
    check("Vorher: nur der Name sichtbar", label->isVisible() && !edit->isVisible());
    QTest::mouseDClick(label, Qt::LeftButton); check("Doppelklick oeffnet das Namensfeld", edit->isVisible() && !label->isVisible() && edit->text() == "Kabel A");
    QTest::keyClicks(edit, "Chrome Ton"); QTest::qWait(2500); check("Feld bleibt beim Tippen offen", edit->isVisible() && edit->text() == "Chrome Ton");
    QTest::keyClick(edit, Qt::Key_Return); check("Enter speichert den Namen", QTest::qWaitFor([&] { return name() == "Chrome Ton"; }, 4000) && label->text() == "Chrome Ton" && label->isVisible() && !edit->isVisible());
    QTest::mouseDClick(label, Qt::LeftButton); QTest::keyClicks(edit, "Falsch"); QTest::keyClick(edit, Qt::Key_Escape); QTest::qWait(500); check("Esc behaelt den Namen", name() == "Chrome Ton" && label->isVisible() && !edit->isVisible());
    bool box = false; QTimer t; QObject::connect(&t, &QTimer::timeout, [&] { if (auto* m = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) { box = true; m->accept(); } }); t.start(200);
    QTest::mouseDClick(label, Qt::LeftButton); QTest::keyClicks(edit, "Kabel B"); QTest::keyClick(edit, Qt::Key_Return); QTest::qWait(1500); check("Doppelter Name wird abgelehnt, Feld bleibt offen", box && name() == "Chrome Ton" && edit->isVisible());
    t.stop(); edit->hide();
    check("Windows-Sprache wird erkannt", pickLanguage({"de-AT"}) == "de" && pickLanguage({"el-GR"}) == "el" && pickLanguage({"pt-PT", "en-US"}) == "pt_BR" && pickLanguage({"zh-Hans-CN"}) == "zh_CN" && pickLanguage({"zh-Hant-TW", "ja-JP"}) == "ja" && pickLanguage({"ko-KR", "fr-CA"}) == "fr" && pickLanguage({"ko-KR"}) == "en" && pickLanguage({}) == "en");
    QTemporaryDir dir; QSettings prefs(dir.filePath("ui.ini"), QSettings::IniFormat); prefs.setValue("language", "ru"); check("Eigene Wahl geht vor", currentLanguage(prefs) == "ru"); prefs.setValue("language", "xx"); check("Unbekannte Wahl faellt auf Automatik", currentLanguage(prefs) == pickLanguage(QLocale::system().uiLanguages())); prefs.remove("language");
    bool all = languages().size() == 13; QSet<QString> seen; for (const auto& l : languages()) { installLanguage(l.code); const QString x = CableCard::tr("Virtuelles Kabel wählen …"); all &= !seen.contains(x) && (x == "Virtuelles Kabel wählen …") == (QString(l.code) == "de"); seen << x; } check("13 Sprachen geladen, alle verschieden", all);
    installLanguage("el"); check("Griechische Standardknoepfe", QCoreApplication::translate("QPlatformTheme", "&Yes") == "&Ναι" && CableCard::tr("Name") == "Όνομα");
    installLanguage("en"); printf("  %s | %s | %s\n", qPrintable(engineText("Installationsordner von Steam (ID 10), gestartet durch steam.exe, Vollbild")), qPrintable(engineText("Einstellungen beschädigt (Format ungültig), Standardwerte geladen.")), qPrintable(engineText("Ein Kabel mit diesem Namen existiert bereits."))); check("Texte der Engine uebersetzt", engineText("Installationsordner von Steam (ID 10), gestartet durch steam.exe, Vollbild") == "Installation folder from Steam (ID 10), started by steam.exe, full screen" && engineText("Einstellungen beschädigt (Format ungültig), Standardwerte geladen.") == "Settings damaged (invalid format), defaults loaded." && engineText("Ein Kabel mit diesem Namen existiert bereits.") == "A cable with this name already exists.");
    installLanguage("de"); localizeCableNames(&link, &prefs, "fr"); check("Nur nicht umbenannte Kabel folgen der Sprache", QTest::qWaitFor([&] { return link.state()["cables"].toArray()[1].toObject()["name"] == "Câble B"; }, 4000) && name() == "Chrome Ton");
    { MainWindow w(&link, &prefs); bool changed = false; QObject::connect(&w, &MainWindow::languageChanged, [&] { changed = true; }); auto* list = w.findChild<QComboBox*>("language"); list->setCurrentIndex(list->findData("ja")); Q_EMIT list->activated(list->currentIndex()); check("Umschalten in den Einstellungen", list->count() == 14 && changed && prefs.value("language") == "ja"); }
    link.shutdownEngine(); QTest::qWait(500); printf("%d Fehler\n", fail); return fail;
}

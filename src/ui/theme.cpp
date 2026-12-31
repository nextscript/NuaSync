#include "theme.h"
#include <QApplication>
#include <QFont>
#include <QGuiApplication>
#include <QPalette>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QWidget>
#include <dwmapi.h>

namespace ns::ui {
static const Theme kDark{true, QColor(0x0f1318), QColor(0x171c23), QColor(0x222932), QColor(0x303946), QColor(0xe9eef4), QColor(0x98a4b3), QColor(0x18cdd4), QColor(0x154a50), QColor(0x2a313b), QColor(0x3ee04a), QColor(0xf2b84b), QColor(0xf26d6d)};
static const Theme kLight{false, QColor(0xf1f4f7), QColor(0xffffff), QColor(0xe8edf2), QColor(0xc9d2dc), QColor(0x17202a), QColor(0x566373), QColor(0x07858d), QColor(0xc9ecee), QColor(0xd9e0e7), QColor(0x1c9c2a), QColor(0x9a6200), QColor(0xb92c2c)};
static Theme g = kDark;
const Theme& theme() { return g; }
QFont iconFont(int px) { QFont f(QStringLiteral("Segoe MDL2 Assets")); f.setPixelSize(px); return f; }

void applyTheme(const QString& mode) {
    const bool dark = mode == "dark" || (mode == "system" && QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Light);
    g = dark ? kDark : kLight;
    qApp->setStyle(QStyleFactory::create("Fusion"));
    QPalette p; p.setColor(QPalette::Window, g.window); p.setColor(QPalette::Base, g.panel); p.setColor(QPalette::AlternateBase, g.panel2); p.setColor(QPalette::Button, g.panel2);
    for (auto r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText}) p.setColor(r, g.text);
    p.setColor(QPalette::ToolTipBase, g.panel2); p.setColor(QPalette::Highlight, g.accentDim); p.setColor(QPalette::HighlightedText, g.text); p.setColor(QPalette::PlaceholderText, g.muted); p.setColor(QPalette::Link, g.accent);
    for (auto r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) p.setColor(QPalette::Disabled, r, g.muted);
    qApp->setPalette(p);
    QString s = QStringLiteral(R"(
* { font-family: @font; font-size: 14px; }
QToolTip { background: @p2; color: @t; border: 1px solid @b; padding: 4px; }
#nav { background: @w; } #panel { background: @p; border: 1px solid @b; border-radius: 10px; }
#title { font-size: 23px; font-weight: 600; } #cardTitle { font-size: 19px; font-weight: 600; } #muted { color: @m; } #notice { background: @p2; border: 1px solid @y; border-radius: 6px; padding: 8px; }
#card { background: @p; border: 2px solid @b; border-radius: 10px; } #card[active="true"] { border-color: @a; }
#badge { border-radius: 11px; padding: 3px 11px; font-weight: 600; background: @p2; color: @m; } #badge[kind="ok"] { background: @d; color: @a; } #badge[kind="warn"] { color: @y; } #badge[kind="bad"] { color: @r; }
#navButton { text-align: left; border: none; border-left: 3px solid transparent; border-radius: 5px; padding: 12px 14px; font-size: 16px; background: transparent; } #navButton:hover { background: @p2; } #navButton:checked { background: @d; border-left-color: @a; color: @a; }
QPushButton { background: @p2; border: 1px solid @b; border-radius: 6px; padding: 6px 13px; color: @t; } QPushButton:hover { border-color: @a; } QPushButton:focus, QComboBox:focus, QLineEdit:focus, QTableView:focus { border-color: @a; } QPushButton:disabled { color: @m; } QPushButton:checked { background: @d; border-color: @a; }
#primary { border: 2px solid @a; font-size: 16px; padding: 10px 20px; } #chip { padding: 4px 8px; }
QLineEdit { background: @p; border: 1px solid @b; border-radius: 6px; padding: 8px; }
QComboBox { background: @p2; border: 1px solid @b; border-radius: 6px; padding: 5px 9px; min-height: 20px; } QComboBox::drop-down { border: none; width: 24px; } QComboBox::down-arrow { image: url(:/down.svg); width: 15px; height: 15px; }
QComboBox QAbstractItemView, QMenu { background: @p2; border: 1px solid @b; } QMenu::item { padding: 6px 26px 6px 14px; } QMenu::item:selected { background: @d; } QMenu::item:disabled { color: @m; } QMenu::separator { height: 1px; background: @b; margin: 4px; }
QTableView { background: @p; border: 1px solid transparent; gridline-color: @b; selection-background-color: @d; } QTableView::item { border-bottom: 1px solid @b; }
QHeaderView::section { background: @p2; border: none; padding: 9px 6px; color: @t; } QScrollArea, #plain { background: transparent; border: none; }
QScrollBar:vertical { width: 10px; background: transparent; } QScrollBar::handle:vertical { background: @b; border-radius: 5px; min-height: 30px; } QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; } QScrollBar:horizontal { height: 10px; background: transparent; } QScrollBar::handle:horizontal { background: @b; border-radius: 5px; }
QSlider::groove:horizontal { height: 5px; background: @o; border-radius: 2px; } QSlider::sub-page:horizontal { background: @a; border-radius: 2px; } QSlider::handle:horizontal { width: 16px; margin: -6px 0; border-radius: 8px; background: @h; border: 1px solid @b; } QSlider::handle:horizontal:focus { border: 2px solid @a; }
QCheckBox::indicator, QTableView::indicator { width: 17px; height: 17px; border: 1px solid @m; border-radius: 4px; background: transparent; } QCheckBox::indicator:checked, QTableView::indicator:checked { background: @a; border-color: @a; image: url(:/check.svg); }
QPlainTextEdit { background: @p; border: 1px solid @b; border-radius: 6px; font-family: Consolas; font-size: 12px; } QStatusBar { background: @w; border-top: 1px solid @b; } QStatusBar::item { border: none; } QSplitter::handle { background: transparent; }
)");
    const std::pair<const char*, QColor> map[] = {{"@p2", g.panel2}, {"@p", g.panel}, {"@w", g.window}, {"@b", g.border}, {"@t", g.text}, {"@m", g.muted}, {"@a", g.accent}, {"@d", g.accentDim}, {"@o", g.segOff}, {"@y", g.warn}, {"@r", g.bad}, {"@h", g.dark ? QColor(Qt::white) : g.accent}};
    for (const auto& [k, c] : map) s.replace(QLatin1String(k), c.name());
    s.replace("@font", qApp->property("uiFont").isValid() ? qApp->property("uiFont").toString() : QStringLiteral("\"Segoe UI\"")); qApp->setStyleSheet(s);
    for (auto* w : QApplication::topLevelWidgets()) applyTitleBar(w);
}
void applyTitleBar(QWidget* w) { const BOOL on = g.dark; DwmSetWindowAttribute(HWND(w->winId()), 20, &on, sizeof on); }
} // namespace ns::ui

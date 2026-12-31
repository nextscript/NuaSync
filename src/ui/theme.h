#pragma once
#include <QColor>
#include <QFont>
#include <QString>
class QWidget;
namespace ns::ui {
struct Theme { bool dark; QColor window, panel, panel2, border, text, muted, accent, accentDim, segOff, good, warn, bad; };
const Theme& theme();
void applyTheme(const QString& mode);           // "dark" | "light" | "system"
void applyTitleBar(QWidget* w);
QFont iconFont(int px);                         // Segoe MDL2 Assets, part of Windows 10/11
} // namespace ns::ui

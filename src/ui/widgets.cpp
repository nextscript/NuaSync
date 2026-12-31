#include "widgets.h"
#include "theme.h"
#include <QHash>
#include <QIcon>
#include <QPainter>
#include <QPointer>
#include <QThreadPool>
#include <cmath>
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>

namespace ns::ui {
// Segments are spaced in dB (-60..0), like a usual level meter.
static float scale(float v) { return v <= 0.001f ? 0.0f : std::clamp(1.0f + 20.0f * std::log10(v) / 60.0f, 0.0f, 1.0f); }
void paintMeter(QPainter& p, const QRect& r, float l, float rr, int n) {
    const Theme& t = theme(); const int h = std::max(4, (r.height() - 6) / 2); const float v[2] = {scale(l), scale(rr)};
    p.save(); QFont f = p.font(); f.setPixelSize(std::min(11, h + 2)); p.setFont(f);
    for (int c = 0; c < 2; ++c) {
        const int y = r.top() + c * (h + 6); p.setPen(t.muted); p.drawText(QRect(r.left(), y - 4, 12, h + 8), Qt::AlignVCenter | Qt::AlignLeft, c ? "R" : "L");
        const int x0 = r.left() + 16; const double w = double(r.width() - 16) / n;
        for (int i = 0; i < n; ++i) { const bool on = v[c] * n > i; p.fillRect(QRectF(x0 + i * w, y, w - 2, h), !on ? t.segOff : i >= n - n / 12 - 1 ? t.bad : i >= n * 4 / 5 ? t.warn : t.good); }
    }
    p.restore();
}
LevelMeter::LevelMeter(QWidget* p) : QWidget(p) { setMinimumSize(120, 30); setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed); }
void LevelMeter::set(float l, float r) { const float n[2] = {std::max(l, v_[0] * 0.8f), std::max(r, v_[1] * 0.8f)}; if (std::fabs(n[0] - v_[0]) + std::fabs(n[1] - v_[1]) < 1e-4f) return; v_[0] = n[0]; v_[1] = n[1]; update(); }
void LevelMeter::paintEvent(QPaintEvent*) { QPainter p(this); paintMeter(p, rect().adjusted(0, 3, 0, -3), v_[0], v_[1], std::max(12, width() / 14)); }

Toggle::Toggle(const QString& name, QWidget* p) : QAbstractButton(p) { setCheckable(true); setCursor(Qt::PointingHandCursor); setAccessibleName(name); setToolTip(name); setFocusPolicy(Qt::StrongFocus); setFixedSize(46, 26); }
void Toggle::paintEvent(QPaintEvent*) {
    const Theme& t = theme(); QPainter p(this); p.setRenderHint(QPainter::Antialiasing); const QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);
    p.setPen(hasFocus() ? QPen(t.text, 1.5) : QPen(t.border)); p.setBrush(isChecked() && isEnabled() ? t.accent : t.segOff); p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
    p.setPen(Qt::NoPen); p.setBrush(isEnabled() ? QColor(Qt::white) : t.muted); const double d = r.height() - 6; p.drawEllipse(QRectF(isChecked() ? r.right() - d - 3 : r.left() + 3, r.top() + 3, d, d));
}
int FlowLayout::place(const QRect& r, bool apply) const {
    int x = r.x(), y = r.y(), line = 0;
    for (auto* i : items_) { const QSize s = i->sizeHint().boundedTo({r.width(), 1000}); if (x > r.x() && x + s.width() > r.right() + 1) { x = r.x(); y += line + 6; line = 0; } if (apply) i->setGeometry({QPoint(x, y), s}); x += s.width() + 6; line = std::max(line, s.height()); }
    return y + line - r.y();
}
QIcon appIcon(const QString& path, QObject* receiver, std::function<void()> ready) {
    static QHash<QString, QIcon> cache; static QThreadPool pool; pool.setMaxThreadCount(1); pool.setThreadPriority(QThread::LowPriority);
    if (const auto it = cache.constFind(path); it != cache.cend()) return *it;
    SHSTOCKICONINFO si{}; si.cbSize = sizeof si; static QIcon generic; if (generic.isNull() && SUCCEEDED(SHGetStockIconInfo(SIID_APPLICATION, SHGSI_ICON | SHGSI_LARGEICON, &si))) { generic = QIcon(QPixmap::fromImage(QImage::fromHICON(si.hIcon))); DestroyIcon(si.hIcon); }
    cache.insert(path, generic); if (path.isEmpty()) return generic;
    pool.start([path, rec = QPointer<QObject>(receiver), ready] {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); SHFILEINFOW fi{}; QImage img;
        if (SHGetFileInfoW(reinterpret_cast<LPCWSTR>(path.utf16()), 0, &fi, sizeof fi, SHGFI_ICON | SHGFI_LARGEICON) && fi.hIcon) { img = QImage::fromHICON(fi.hIcon); DestroyIcon(fi.hIcon); }
        if (SUCCEEDED(co)) CoUninitialize();
        if (!img.isNull() && rec) QMetaObject::invokeMethod(rec, [path, img, ready] { cache[path] = QIcon(QPixmap::fromImage(img)); ready(); }, Qt::QueuedConnection);
    });
    return generic;
}
int percentFromDb(double db) { return db <= -60 ? 0 : int(std::lround(100 * std::pow(10.0, db / 20))); }
double dbFromPercent(int p) { return p <= 0 ? -60.0 : std::max(-59.9, 20 * std::log10(p / 100.0)); }
} // namespace ns::ui

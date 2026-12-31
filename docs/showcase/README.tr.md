<img src="../../icon.png" alt="" width="96">

# NuaSync

**Her Windows programının sesini kendi sanal ses kablosuna gönder.**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · **Türkçe** · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ İndir](../../../../releases/latest)**

OBS, Discord ve diğer programlar her kabloyu bir mikrofon gibi kaydeder: müzik, sesli sohbet ve oyun birbirinden ayrı.

![Programlar ve kabloları](img/tr/routing.png)

## Özellikler

- **Bir program, bir kablo:** çalışan programları tek tıklamayla ata, istersen birkaçını birden.
- **Her şeyi duymaya devam edersin:** kablo varsayılan olarak bir kopya alır, orijinal ses çalmayı sürdürür.
- **Var olan kabloları kullanır:** listeden VB-Matrix veya VAudio gibi yüklü bir sanal kablo seç. NuaSync sürücü yüklemez.
- **Oyunları algılar:** Steam, Epic, GOG, Ubisoft, Battle.net ve EA oyunları otomatik olarak bir oyun kablosuna gidebilir.
- **Master karışımı:** birkaç kabloyu birleştir; seviye göstergesi, ses düzeyi, sessize alma ve yerel dinleme ile.
- **Sessizlikte uyarır:** kablonun diğer ucuna ses ulaşmıyorsa kartta görürsün.
- **Gizlilik:** telemetri yok. Ayarlar bilgisayarında kalır.

## Başlarken

1. `NuaSync-Setup.exe` dosyasını çalıştır veya `NuaSync-portable.zip` arşivini açıp `NuaSync.exe` dosyasını başlat.
2. Bir kartta yüklü bir sanal kablo seç.
3. Programın yanındaki “Çıkış” sütununda bu kabloyu seç.
4. OBS veya Discord'da kartta gösterilen kayıt aygıtını mikrofon olarak seç.

## 13 dil

NuaSync, Windows dilini kullanır. **Ayarlar → Dil** bölümünden istediğin zaman, yeniden başlatmadan değiştirebilirsin.

![Dil seçimiyle ayarlar](img/tr/settings.png)

## Gereksinimler

- Windows 10 sürüm 2004 (derleme 19041) veya üzeri, 64 bit. Windows 11 test edilmedi.
- En az bir yüklü sanal ses kablosu.
- Kurulum dosyası henüz dijital olarak imzalı değil, bu yüzden SmartScreen uyarı gösterebilir.

## Bilmekte fayda var

- Kopya gecikmeyle ulaşır: VAudio ile yaklaşık 95 ms, VB-Matrix ile 225 ms ölçüldü. OBS bunu eşitleme kaydırmasıyla dengeleyebilir.
- Korumalı içerik (DRM) sessiz olabilir. ASIO veya özel aygıt erişimi kullanan programlar yakalanamaz.
- Otomatik algılama her oyunu bulmaz; oyunları elle işaretleyebilirsin.

## Daha fazla

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

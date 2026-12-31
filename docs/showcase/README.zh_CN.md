<img src="../../icon.png" alt="" width="96">

# NuaSync

**将每个 Windows 程序的声音发送到各自的虚拟音频线缆。**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · **简体中文**

**[⬇ 下载](../../../../releases/latest)**

OBS、Discord 等程序可以像录制麦克风一样录制每条线缆：音乐、语音聊天和游戏互不混杂。

![程序及其线缆](img/zh_CN/routing.png)

## 功能

- **一个程序，一条线缆：** 单击即可分配正在运行的程序，也可一次分配多个。
- **声音照常听到：** 默认情况下线缆接收副本，原声继续播放。
- **使用已有的线缆：** 从列表中选择已安装的虚拟线缆，如 VB-Matrix 或 VAudio。NuaSync 不安装驱动程序。
- **识别游戏：** 来自 Steam、Epic、GOG、Ubisoft、Battle.net 和 EA 的游戏可自动进入游戏线缆。
- **主控混音：** 合并多条线缆，带电平表、音量、静音和本地监听。
- **无声提醒：** 如果线缆另一端没有收到声音，卡片上会提示。
- **保护隐私：** 无遥测。设置只保存在您的电脑上。

## 快速入门

1. 运行 `NuaSync-Setup.exe`，或解压 `NuaSync-portable.zip` 并启动 `NuaSync.exe`。
2. 在卡片上选择已安装的虚拟线缆。
3. 在程序旁的“输出”列中选择该线缆。
4. 在 OBS 或 Discord 中，将卡片上显示的录音设备设为麦克风。

## 13 种语言

NuaSync 跟随 Windows 语言。可随时在 **设置 → 语言** 中切换，无需重启。

![带语言选择的设置](img/zh_CN/settings.png)

## 系统要求

- Windows 10 版本 2004（内部版本 19041）或更高版本，64 位。尚未在 Windows 11 上测试。
- 至少一条已安装的虚拟音频线缆。
- 安装程序尚无数字签名，SmartScreen 可能会显示警告。

## 须知

- 副本会有延迟：实测 VAudio 约 95 毫秒，VB-Matrix 约 225 毫秒。可在 OBS 中用同步偏移补偿。
- 受保护的内容（DRM）可能没有声音。使用 ASIO 或独占设备访问的程序无法捕获。
- 自动识别无法找到所有游戏；您可以手动标记。

## 更多

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

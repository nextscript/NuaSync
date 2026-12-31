<img src="../../icon.png" alt="" width="96">

# NuaSync

**Windows の各プログラムの音声を、それぞれ専用の仮想オーディオケーブルへ送ります。**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · **日本語** · [简体中文](README.zh_CN.md)

**[⬇ ダウンロード](../../../../releases/latest)**

OBS や Discord などのプログラムは、各ケーブルをマイクのように録音できます。音楽、ボイスチャット、ゲームをきれいに分けられます。

![プログラムとケーブル](img/ja/routing.png)

## 機能

- **プログラムごとに 1 本のケーブル:** 実行中のプログラムをクリックで割り当て。複数まとめての割り当ても可能です。
- **音はそのまま聞こえます:** 既定ではケーブルにコピーが送られ、元の音声は再生され続けます。
- **お持ちのケーブルを使用:** VB-Matrix や VAudio など、インストール済みの仮想ケーブルを一覧から選びます。NuaSync はドライバーをインストールしません。
- **ゲームを検出:** Steam、Epic、GOG、Ubisoft、Battle.net、EA のゲームをゲーム用ケーブルへ自動で送れます。
- **マスターミックス:** 複数のケーブルをまとめられます。レベルメーター、音量、ミュート、ローカル試聴に対応します。
- **無音を警告:** ケーブルの反対側に音が届いていないと、カードに表示されます。
- **プライバシー:** テレメトリはありません。設定は PC 内に保存されます。

## 使い方

1. `NuaSync-Setup.exe` を実行するか、`NuaSync-portable.zip` を展開して `NuaSync.exe` を起動します。
2. カードでインストール済みの仮想ケーブルを選びます。
3. プログラムの横の「出力」列でそのケーブルを選びます。
4. OBS や Discord で、カードに表示された録音デバイスをマイクに設定します。

## 13 言語

NuaSync は Windows の言語に従います。**設定 → 言語** でいつでも再起動なしで切り替えられます。

![言語を選べる設定画面](img/ja/settings.png)

## 動作環境

- Windows 10 バージョン 2004(ビルド 19041)以降、64 ビット。Windows 11 では未確認です。
- インストール済みの仮想オーディオケーブルが 1 本以上。
- セットアップにはまだデジタル署名がないため、SmartScreen の警告が出ることがあります。

## 知っておきたいこと

- コピーは遅れて届きます。実測で VAudio は約 95 ms、VB-Matrix は約 225 ms です。OBS の同期オフセットで補正できます。
- 保護されたコンテンツ(DRM)は無音になることがあります。ASIO や排他モードを使うプログラムは取り込めません。
- 自動検出ですべてのゲームが見つかるわけではありません。手動でゲームに設定できます。

## 詳細情報

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

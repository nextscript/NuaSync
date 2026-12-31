<img src="../../icon.png" alt="" width="96">

# NuaSync

**Wyślij dźwięk każdego programu Windows na osobny wirtualny kabel audio.**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · **Polski** · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Pobierz](../../../../releases/latest)**

OBS, Discord i inne programy nagrywają każdy kabel jak mikrofon: muzyka, czat głosowy i gra są osobno.

![Programy i ich kable](img/pl/routing.png)

## Funkcje

- **Jeden program, jeden kabel:** przypisuj uruchomione programy jednym kliknięciem, także kilka naraz.
- **Nadal wszystko słyszysz:** domyślnie kabel dostaje kopię, a oryginał gra dalej.
- **Korzysta z kabli, które już masz:** wybierz z listy zainstalowany kabel wirtualny, np. VB-Matrix lub VAudio. NuaSync nie instaluje sterownika.
- **Rozpoznaje gry:** gry ze Steam, Epic, GOG, Ubisoft, Battle.net i EA mogą automatycznie trafiać na kabel dla gier.
- **Miks master:** połącz kilka kabli, ze wskaźnikami poziomu, głośnością, wyciszeniem i odsłuchem lokalnym.
- **Ostrzega o ciszy:** jeśli na drugi koniec kabla nie dociera dźwięk, zobaczysz to na karcie.
- **Prywatność:** bez telemetrii. Ustawienia zostają na Twoim komputerze.

## Pierwsze kroki

1. Uruchom `NuaSync-Setup.exe` albo rozpakuj `NuaSync-portable.zip` i uruchom `NuaSync.exe`.
2. Wybierz na karcie zainstalowany kabel wirtualny.
3. Wybierz ten kabel w kolumnie „Wyjście” obok programu.
4. W OBS lub Discordzie ustaw jako mikrofon urządzenie nagrywające pokazane na karcie.

## 13 języków

NuaSync używa języka systemu Windows. W **Ustawienia → Język** możesz go zmienić w każdej chwili, bez ponownego uruchamiania.

![Ustawienia z wyborem języka](img/pl/settings.png)

## Wymagania

- Windows 10 w wersji 2004 (kompilacja 19041) lub nowszy, 64-bitowy. Windows 11 nie był testowany.
- Co najmniej jeden zainstalowany wirtualny kabel audio.
- Instalator nie ma jeszcze podpisu cyfrowego, więc SmartScreen może wyświetlić ostrzeżenie.

## Warto wiedzieć

- Kopia dociera z opóźnieniem: zmierzono około 95 ms z VAudio i 225 ms z VB-Matrix. OBS może to wyrównać przesunięciem synchronizacji.
- Treści chronione (DRM) mogą być nieme. Programów z ASIO lub wyłącznym dostępem do urządzenia nie da się przechwycić.
- Automatyczne rozpoznawanie nie znajdzie każdej gry; gry można oznaczyć ręcznie.

## Więcej

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

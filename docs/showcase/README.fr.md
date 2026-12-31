<img src="../../icon.png" alt="" width="96">

# NuaSync

**Envoyez le son de chaque programme Windows vers son propre câble audio virtuel.**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · **Français** · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Télécharger](../../../../releases/latest)**

OBS, Discord et d'autres programmes enregistrent chaque câble comme un micro : musique, chat vocal et jeu, bien séparés.

![Les programmes et leurs câbles](img/fr/routing.png)

## Fonctions

- **Un programme, un câble :** affectez les programmes en cours d'un clic, même plusieurs à la fois.
- **Vous entendez toujours tout :** par défaut, le câble reçoit une copie et l'original continue.
- **Utilise vos câbles existants :** choisissez dans une liste un câble virtuel installé, comme VB-Matrix ou VAudio. NuaSync n'installe aucun pilote.
- **Détecte les jeux :** les jeux de Steam, Epic, GOG, Ubisoft, Battle.net et EA peuvent aller automatiquement vers un câble de jeu.
- **Mixage master :** réunissez plusieurs câbles, avec niveaux, volume, muet et écoute locale.
- **Signale le silence :** si aucun son n'arrive à l'autre bout du câble, la carte l'indique.
- **Privé :** aucune télémétrie. Les paramètres restent sur votre PC.

## Premiers pas

1. Lancez `NuaSync-Setup.exe`, ou décompressez `NuaSync-portable.zip` et démarrez `NuaSync.exe`.
2. Choisissez sur une carte un câble virtuel installé.
3. Choisissez ce câble dans la colonne « Sortie » à côté d'un programme.
4. Dans OBS ou Discord, sélectionnez comme micro le périphérique d'enregistrement affiché sur la carte.

## 13 langues

NuaSync suit la langue de Windows. Sous **Paramètres → Langue**, vous pouvez changer à tout moment, sans redémarrer.

![Paramètres avec choix de la langue](img/fr/settings.png)

## Configuration requise

- Windows 10 version 2004 (build 19041) ou ultérieure, 64 bits. Windows 11 n'a pas été testé.
- Au moins un câble audio virtuel installé.
- Le programme d'installation n'est pas encore signé, SmartScreen peut donc afficher un avertissement.

## Bon à savoir

- La copie arrive avec un retard : environ 95 ms mesurées avec VAudio et 225 ms avec VB-Matrix. OBS peut compenser avec son décalage de synchronisation.
- Les contenus protégés (DRM) peuvent être muets. Les programmes en ASIO ou en accès exclusif ne peuvent pas être capturés.
- La détection automatique ne trouve pas tous les jeux ; vous pouvez les marquer à la main.

## En savoir plus

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

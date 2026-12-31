<img src="../../icon.png" alt="" width="96">

# NuaSync

**Envía el sonido de cada programa de Windows a su propio cable de audio virtual.**

[English](../../README.md) · [Deutsch](README.de.md) · **Español** · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Descargar](../../../../releases/latest)**

OBS, Discord y otros programas graban cada cable como un micrófono: música, chat de voz y juego, bien separados.

![Los programas y sus cables](img/es/routing.png)

## Funciones

- **Un programa, un cable:** asigna los programas en ejecución con un clic, también varios a la vez.
- **Sigues oyéndolo todo:** de forma predeterminada, el cable recibe una copia y el original sigue sonando.
- **Usa los cables que ya tienes:** elige en una lista un cable virtual instalado, como VB-Matrix o VAudio. NuaSync no instala ningún controlador.
- **Detecta juegos:** los juegos de Steam, Epic, GOG, Ubisoft, Battle.net y EA pueden ir automáticamente a un cable de juegos.
- **Mezcla máster:** combina varios cables, con medidores de nivel, volumen, silencio y escucha local.
- **Avisa del silencio:** si no llega sonido al otro extremo del cable, la tarjeta lo indica.
- **Privado:** sin telemetría. La configuración se queda en tu PC.

## Primeros pasos

1. Ejecuta `NuaSync-Setup.exe`, o descomprime `NuaSync-portable.zip` e inicia `NuaSync.exe`.
2. Elige en una tarjeta un cable virtual instalado.
3. Elige ese cable en la columna «Salida» junto a un programa.
4. En OBS o Discord, selecciona como micrófono el dispositivo de grabación que muestra la tarjeta.

## 13 idiomas

NuaSync usa el idioma de Windows. En **Configuración → Idioma** puedes cambiarlo en cualquier momento, sin reiniciar.

![Configuración con selección de idioma](img/es/settings.png)

## Requisitos

- Windows 10 versión 2004 (compilación 19041) o posterior, 64 bits. Windows 11 no se ha probado.
- Al menos un cable de audio virtual instalado.
- El instalador aún no tiene firma digital, por lo que SmartScreen puede mostrar un aviso.

## Conviene saber

- La copia llega con retraso: unos 95 ms medidos con VAudio y 225 ms con VB-Matrix. OBS puede compensarlo con el desfase de sincronización.
- El contenido protegido (DRM) puede quedar en silencio. No se pueden capturar programas con ASIO o acceso exclusivo al dispositivo.
- La detección automática no encuentra todos los juegos; puedes marcarlos a mano.

## Más información

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

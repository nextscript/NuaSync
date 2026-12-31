<img src="../../icon.png" alt="" width="96">

# NuaSync

**Envie o som de cada programa do Windows para o seu próprio cabo de áudio virtual.**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Italiano](README.it.md) · [Nederlands](README.nl.md) · [Polski](README.pl.md) · **Português (Brasil)** · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Baixar](../../../../releases/latest)**

OBS, Discord e outros programas gravam cada cabo como um microfone: música, chat de voz e jogo, bem separados.

![Os programas e seus cabos](img/pt_BR/routing.png)

## Recursos

- **Um programa, um cabo:** atribua programas em execução com um clique, também vários de uma vez.
- **Você continua ouvindo tudo:** por padrão, o cabo recebe uma cópia e o original continua tocando.
- **Usa os cabos que você já tem:** escolha em uma lista um cabo virtual instalado, como VB-Matrix ou VAudio. O NuaSync não instala driver.
- **Detecta jogos:** jogos da Steam, Epic, GOG, Ubisoft, Battle.net e EA podem ir automaticamente para um cabo de jogos.
- **Mix master:** junte vários cabos, com medidores de nível, volume, mudo e escuta local.
- **Avisa sobre silêncio:** se nenhum som chega à outra ponta do cabo, o cartão mostra.
- **Privado:** sem telemetria. As configurações ficam no seu PC.

## Primeiros passos

1. Execute o `NuaSync-Setup.exe`, ou descompacte o `NuaSync-portable.zip` e inicie o `NuaSync.exe`.
2. Escolha em um cartão um cabo virtual instalado.
3. Escolha esse cabo na coluna “Saída” ao lado de um programa.
4. No OBS ou no Discord, selecione como microfone o dispositivo de gravação mostrado no cartão.

## 13 idiomas

O NuaSync segue o idioma do Windows. Em **Configurações → Idioma** você pode trocar a qualquer momento, sem reiniciar.

![Configurações com escolha de idioma](img/pt_BR/settings.png)

## Requisitos

- Windows 10 versão 2004 (compilação 19041) ou posterior, 64 bits. O Windows 11 não foi testado.
- Pelo menos um cabo de áudio virtual instalado.
- O instalador ainda não tem assinatura digital, por isso o SmartScreen pode mostrar um aviso.

## Bom saber

- A cópia chega com atraso: cerca de 95 ms medidos com VAudio e 225 ms com VB-Matrix. O OBS pode compensar com o deslocamento de sincronização.
- Conteúdo protegido (DRM) pode ficar mudo. Programas com ASIO ou acesso exclusivo ao dispositivo não podem ser capturados.
- A detecção automática não encontra todos os jogos; você pode marcá-los manualmente.

## Mais

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

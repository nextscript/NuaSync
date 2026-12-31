<img src="../../icon.png" alt="" width="96">

# NuaSync

**Invia l'audio di ogni programma Windows al proprio cavo audio virtuale.**

[English](../../README.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · **Italiano** · [Nederlands](README.nl.md) · [Polski](README.pl.md) · [Português (Brasil)](README.pt_BR.md) · [Ελληνικά](README.el.md) · [Türkçe](README.tr.md) · [Русский](README.ru.md) · [日本語](README.ja.md) · [简体中文](README.zh_CN.md)

**[⬇ Scarica](../../../../releases/latest)**

OBS, Discord e altri programmi registrano ogni cavo come un microfono: musica, chat vocale e gioco, ben separati.

![I programmi e i loro cavi](img/it/routing.png)

## Funzioni

- **Un programma, un cavo:** assegna i programmi in esecuzione con un clic, anche più di uno insieme.
- **Continui a sentire tutto:** di norma il cavo riceve una copia e l'originale continua.
- **Usa i cavi che hai già:** scegli da un elenco un cavo virtuale installato, come VB-Matrix o VAudio. NuaSync non installa driver.
- **Rileva i giochi:** i giochi di Steam, Epic, GOG, Ubisoft, Battle.net ed EA possono andare automaticamente a un cavo per i giochi.
- **Mix master:** unisci più cavi, con indicatori di livello, volume, muto e ascolto locale.
- **Segnala il silenzio:** se all'altro capo del cavo non arriva audio, la scheda lo indica.
- **Privato:** nessuna telemetria. Le impostazioni restano sul tuo PC.

## Primi passi

1. Avvia `NuaSync-Setup.exe`, oppure estrai `NuaSync-portable.zip` e avvia `NuaSync.exe`.
2. Scegli su una scheda un cavo virtuale installato.
3. Scegli quel cavo nella colonna «Uscita» accanto a un programma.
4. In OBS o Discord seleziona come microfono il dispositivo di registrazione mostrato sulla scheda.

## 13 lingue

NuaSync segue la lingua di Windows. In **Impostazioni → Lingua** puoi cambiarla in ogni momento, senza riavvio.

![Impostazioni con scelta della lingua](img/it/settings.png)

## Requisiti

- Windows 10 versione 2004 (build 19041) o successiva, 64 bit. Windows 11 non è stato provato.
- Almeno un cavo audio virtuale installato.
- Il programma di installazione non ha ancora una firma digitale, quindi SmartScreen può mostrare un avviso.

## Buono a sapersi

- La copia arriva in ritardo: circa 95 ms misurati con VAudio e 225 ms con VB-Matrix. OBS può compensare con lo scostamento di sincronizzazione.
- I contenuti protetti (DRM) possono risultare muti. I programmi con ASIO o accesso esclusivo non si possono acquisire.
- Il rilevamento automatico non trova tutti i giochi; puoi contrassegnarli a mano.

## Altre informazioni

[Bedienung](../../docs/BEDIENUNG.md) · [Installation](../../docs/INSTALLATION.md) · [Einschränkungen](../../docs/EINSCHRAENKUNGEN.md) (Deutsch) · [Building](../../docs/BUILDING.md) · [Changelog](../../CHANGELOG.md) (English) · [License](../../LICENSE)

; Built by scripts/package.ps1. Defines: VERSION, STAGE, OUT, ROOT; NUASYNC_TEST = per-user test build without elevation.
Unicode true
!include MUI2.nsh
!include x64.nsh
!include WinVer.nsh
!include LogicLib.nsh
!include FileFunc.nsh
!ifdef NUASYNC_TEST
  !define PRODUCT "NuaSync Setuptest"
  !define HIVE HKCU
  RequestExecutionLevel user
  InstallDir "$LOCALAPPDATA\Programs\NuaSync Setuptest"
!else
  !define PRODUCT "NuaSync"
  !define HIVE HKLM
  RequestExecutionLevel admin
  InstallDir "$PROGRAMFILES64\NuaSync"
!endif
!define UNINST "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT}"
Name "${PRODUCT}"
OutFile "${OUT}"
SetCompressor /SOLID lzma
ManifestDPIAware true
ManifestSupportedOS Win10
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "NuaSync"
VIAddVersionKey "FileDescription" "NuaSync Setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "NuaSync"
!define MUI_ICON "${ROOT}\resources\nuasync.ico"
!define MUI_UNICON "${ROOT}\resources\nuasync.ico"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_FUNCTION RunApp
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
; Windows picks the language; the first one is used if none matches.
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "Dutch"
!insertmacro MUI_LANGUAGE "Polish"
!insertmacro MUI_LANGUAGE "PortugueseBR"
!insertmacro MUI_LANGUAGE "Greek"
!insertmacro MUI_LANGUAGE "Turkish"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "Japanese"
!insertmacro MUI_LANGUAGE "SimpChinese"

LangString NeedOs ${LANG_ENGLISH} "NuaSync requires 64-bit Windows 10 version 2004 (build 19041) or later."
LangString NeedOs ${LANG_GERMAN} "NuaSync benötigt Windows 10 Version 2004 (Build 19041) oder neuer, 64 Bit."
LangString NeedOs ${LANG_SPANISH} "NuaSync requiere Windows 10 versión 2004 (compilación 19041) o posterior de 64 bits."
LangString NeedOs ${LANG_FRENCH} "NuaSync nécessite Windows 10 version 2004 (build 19041) ou ultérieure, 64 bits."
LangString NeedOs ${LANG_ITALIAN} "NuaSync richiede Windows 10 versione 2004 (build 19041) o successiva a 64 bit."
LangString NeedOs ${LANG_DUTCH} "NuaSync vereist 64-bits Windows 10 versie 2004 (build 19041) of nieuwer."
LangString NeedOs ${LANG_POLISH} "NuaSync wymaga 64-bitowego systemu Windows 10 w wersji 2004 (kompilacja 19041) lub nowszego."
LangString NeedOs ${LANG_PORTUGUESEBR} "O NuaSync requer o Windows 10 versão 2004 (compilação 19041) ou posterior de 64 bits."
LangString NeedOs ${LANG_GREEK} "Το NuaSync απαιτεί Windows 10 έκδοση 2004 (build 19041) ή νεότερη, 64 bit."
LangString NeedOs ${LANG_TURKISH} "NuaSync için 64 bit Windows 10 sürüm 2004 (derleme 19041) veya üzeri gerekir."
LangString NeedOs ${LANG_RUSSIAN} "Для NuaSync нужна 64-разрядная Windows 10 версии 2004 (сборка 19041) или новее."
LangString NeedOs ${LANG_JAPANESE} "NuaSync には 64 ビット版 Windows 10 バージョン 2004(ビルド 19041)以降が必要です。"
LangString NeedOs ${LANG_SIMPCHINESE} "NuaSync 需要 64 位 Windows 10 版本 2004（内部版本 19041）或更高版本。"
LangString InUse ${LANG_ENGLISH} "NuaSync is still running. Quit it from the notification area and try again."
LangString InUse ${LANG_GERMAN} "NuaSync läuft noch. Beende es über den Infobereich und versuche es erneut."
LangString InUse ${LANG_SPANISH} "NuaSync sigue en ejecución. Ciérralo desde el área de notificación e inténtalo de nuevo."
LangString InUse ${LANG_FRENCH} "NuaSync est encore en cours. Quittez-le depuis la zone de notification, puis réessayez."
LangString InUse ${LANG_ITALIAN} "NuaSync è ancora in esecuzione. Chiudilo dall'area di notifica e riprova."
LangString InUse ${LANG_DUTCH} "NuaSync is nog actief. Sluit het af via het systeemvak en probeer het opnieuw."
LangString InUse ${LANG_POLISH} "NuaSync nadal działa. Zakończ go w obszarze powiadomień i spróbuj ponownie."
LangString InUse ${LANG_PORTUGUESEBR} "O NuaSync ainda está em execução. Feche-o na área de notificação e tente novamente."
LangString InUse ${LANG_GREEK} "Το NuaSync εκτελείται ακόμη. Κλείσε το από την περιοχή ειδοποιήσεων και δοκίμασε ξανά."
LangString InUse ${LANG_TURKISH} "NuaSync hâlâ çalışıyor. Bildirim alanından kapatıp yeniden dene."
LangString InUse ${LANG_RUSSIAN} "NuaSync ещё работает. Закройте его в области уведомлений и повторите попытку."
LangString InUse ${LANG_JAPANESE} "NuaSync がまだ動作しています。通知領域から終了して、もう一度お試しください。"
LangString InUse ${LANG_SIMPCHINESE} "NuaSync 仍在运行。请从通知区域退出后重试。"
LangString NotOurs ${LANG_ENGLISH} "The selected folder already contains other files. Please choose an empty folder."
LangString NotOurs ${LANG_GERMAN} "Der gewählte Ordner enthält bereits andere Dateien. Bitte wähle einen leeren Ordner."
LangString NotOurs ${LANG_SPANISH} "La carpeta elegida ya contiene otros archivos. Elige una carpeta vacía."
LangString NotOurs ${LANG_FRENCH} "Le dossier choisi contient déjà d'autres fichiers. Choisissez un dossier vide."
LangString NotOurs ${LANG_ITALIAN} "La cartella scelta contiene già altri file. Scegli una cartella vuota."
LangString NotOurs ${LANG_DUTCH} "De gekozen map bevat al andere bestanden. Kies een lege map."
LangString NotOurs ${LANG_POLISH} "Wybrany folder zawiera już inne pliki. Wybierz pusty folder."
LangString NotOurs ${LANG_PORTUGUESEBR} "A pasta escolhida já contém outros arquivos. Escolha uma pasta vazia."
LangString NotOurs ${LANG_GREEK} "Ο επιλεγμένος φάκελος περιέχει ήδη άλλα αρχεία. Επίλεξε έναν κενό φάκελο."
LangString NotOurs ${LANG_TURKISH} "Seçilen klasörde zaten başka dosyalar var. Lütfen boş bir klasör seç."
LangString NotOurs ${LANG_RUSSIAN} "В выбранной папке уже есть другие файлы. Выберите пустую папку."
LangString NotOurs ${LANG_JAPANESE} "選択したフォルダーにはすでに他のファイルがあります。空のフォルダーを選んでください。"
LangString NotOurs ${LANG_SIMPCHINESE} "所选文件夹中已有其他文件。请选择空文件夹。"
LangString DelCfg ${LANG_ENGLISH} "Also delete your NuaSync settings (cables and assignments)?"
LangString DelCfg ${LANG_GERMAN} "Auch deine NuaSync-Einstellungen (Kabel und Zuweisungen) löschen?"
LangString DelCfg ${LANG_SPANISH} "¿Eliminar también la configuración de NuaSync (cables y asignaciones)?"
LangString DelCfg ${LANG_FRENCH} "Supprimer aussi vos paramètres NuaSync (câbles et affectations) ?"
LangString DelCfg ${LANG_ITALIAN} "Eliminare anche le impostazioni di NuaSync (cavi e assegnazioni)?"
LangString DelCfg ${LANG_DUTCH} "Ook je NuaSync-instellingen (kabels en toewijzingen) verwijderen?"
LangString DelCfg ${LANG_POLISH} "Usunąć także ustawienia NuaSync (kable i przypisania)?"
LangString DelCfg ${LANG_PORTUGUESEBR} "Excluir também as configurações do NuaSync (cabos e atribuições)?"
LangString DelCfg ${LANG_GREEK} "Να διαγραφούν και οι ρυθμίσεις του NuaSync (καλώδια και αναθέσεις);"
LangString DelCfg ${LANG_TURKISH} "NuaSync ayarların da (kablolar ve atamalar) silinsin mi?"
LangString DelCfg ${LANG_RUSSIAN} "Удалить также настройки NuaSync (кабели и назначения)?"
LangString DelCfg ${LANG_JAPANESE} "NuaSync の設定(ケーブルと割り当て)も削除しますか?"
LangString DelCfg ${LANG_SIMPCHINESE} "是否同时删除 NuaSync 设置（线缆和分配）？"

!macro Init
  SetRegView 64
  !ifdef NUASYNC_TEST
    SetShellVarContext current
  !else
    SetShellVarContext all
  !endif
!macroend

; Ends a running NuaSync cleanly and then waits until its files are free.
!macro CloseApp un
Function ${un}CloseApp
  IfFileExists "$INSTDIR\NuaSync.exe" 0 done
  !ifndef NUASYNC_TEST
  nsExec::Exec '"$INSTDIR\NuaSync.exe" --quit'
  Pop $0
  !endif
  StrCpy $1 0
  again:
    ClearErrors
    FileOpen $0 "$INSTDIR\NuaSync.exe" a
    IfErrors busy
    FileClose $0
    IfFileExists "$INSTDIR\NuaSyncEngine.exe" 0 done
    FileOpen $0 "$INSTDIR\NuaSyncEngine.exe" a
    IfErrors busy
    FileClose $0
    Goto done
  busy:
    IntOp $1 $1 + 1
    Sleep 500
    IntCmp $1 10 0 again
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(InUse)" /SD IDCANCEL IDRETRY retry
    SetErrorLevel 5
    Abort "$(InUse)"
  retry:
    StrCpy $1 0
    Goto again
  done:
FunctionEnd
!macroend
!insertmacro CloseApp ""
!insertmacro CloseApp "un."

Function .onInit
  !insertmacro Init
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastBuild} 19041
    MessageBox MB_ICONSTOP "$(NeedOs)" /SD IDOK
    SetErrorLevel 4
    Quit
  ${EndIf}
  ReadRegStr $0 ${HIVE} "${UNINST}" "InstallLocation"
  ${If} $0 != ""
    StrCpy $INSTDIR $0
  ${EndIf}
FunctionEnd
Function un.onInit
  !insertmacro Init
FunctionEnd
; Start through Explorer: the app must not inherit the administrator rights of the setup.
Function RunApp
  Exec '"$WINDIR\explorer.exe" "$INSTDIR\NuaSync.exe"'
FunctionEnd

Section "NuaSync"
  ; Never install into (and later remove) a folder that belongs to something else.
  ${IfNot} ${FileExists} "$INSTDIR\NuaSync.exe"
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
      MessageBox MB_ICONSTOP "$(NotOurs)" /SD IDOK
      SetErrorLevel 6
      Abort "$(NotOurs)"
    ${EndIf}
  ${EndIf}
  Call CloseApp
  !include "${STAGE}.install.nsh"
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\${PRODUCT}.lnk" "$INSTDIR\NuaSync.exe"
  WriteRegStr ${HIVE} "${UNINST}" "DisplayName" "${PRODUCT}"
  WriteRegStr ${HIVE} "${UNINST}" "DisplayVersion" "${VERSION}"
  WriteRegStr ${HIVE} "${UNINST}" "Publisher" "NuaSync"
  WriteRegStr ${HIVE} "${UNINST}" "DisplayIcon" "$INSTDIR\NuaSync.exe"
  WriteRegStr ${HIVE} "${UNINST}" "InstallLocation" "$INSTDIR"
  WriteRegStr ${HIVE} "${UNINST}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr ${HIVE} "${UNINST}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD ${HIVE} "${UNINST}" "NoModify" 1
  WriteRegDWORD ${HIVE} "${UNINST}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD ${HIVE} "${UNINST}" "EstimatedSize" "$0"
  Delete "$INSTDIR\NuaSyncHelper.exe"       ; from earlier versions
SectionEnd

Section "Uninstall"
  Call un.CloseApp
  !ifndef NUASYNC_TEST
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "NuaSync"
  DeleteRegKey HKCU "Software\NuaSync"
  !endif
  ; Exactly the installed files, no recursive delete.
  !include "${STAGE}.uninstall.nsh"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\${PRODUCT}.lnk"
  DeleteRegKey ${HIVE} "${UNINST}"
  !ifndef NUASYNC_TEST
  SetShellVarContext current
  ${If} ${FileExists} "$LOCALAPPDATA\NuaSync\nuasync.ini"
    MessageBox MB_YESNO|MB_DEFBUTTON2 "$(DelCfg)" /SD IDNO IDNO keep
    Delete "$LOCALAPPDATA\NuaSync\nuasync.ini"
    Delete "$LOCALAPPDATA\NuaSync\nuasync.ini.bak"
    Delete "$LOCALAPPDATA\NuaSync\ui.ini"
    RMDir "$LOCALAPPDATA\NuaSync"
    keep:
  ${EndIf}
  !endif
SectionEnd

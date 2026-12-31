@echo off
rem NuaSync driver build. Usage: build.cmd <wdk-content-dir> <sdk-content-dir>   (both without trailing backslash)
rem Relative paths only, so that the project folder may contain non-ASCII characters.
setlocal
cd /d "%~dp0"
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not defined VCVARS set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
call "%VCVARS%" >nul || exit /b 1
set V=10.0.26100.0
set "INCLUDE=%~1\Include\%V%\km;%~1\Include\%V%\km\crt;%~2\Include\%V%\shared;%~1\Include\%V%\shared;%~2\Include\%V%\um"
if not exist obj mkdir obj
cl /nologo /c /MP4 /kernel /GS /Gz /W4 /WX /wd4100 /wd4127 /wd4189 /wd4201 /wd4324 /wd4595 /wd5040 /O2 /Zi /FS /Zp8 /GR- /guard:cf /Qspectre- /std:c++17 /Foobj\ /Fdobj\ ^
 /D_AMD64_ /DAMD64 /D_WIN64 /D_WIN32 /DUNICODE /D_UNICODE /DNTDDI_VERSION=0x0A000008 /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 ^
 /DPC_IMPLEMENTATION /D_USE_WAVERT_ /D_NEW_DELETE_OPERATORS_ /DDEBUG_LEVEL=DEBUGLVL_TERSE /Icable cable\*.cpp || exit /b 1
link /nologo /DRIVER /SUBSYSTEM:NATIVE,10.00 /MACHINE:X64 /ENTRY:GsDriverEntry /NODEFAULTLIB /INTEGRITYCHECK /RELEASE /DEBUG /OPT:REF /OPT:ICF /guard:cf ^
 /SECTION:INIT,d /MERGE:_TEXT=.text /OUT:obj\nuasynccable.sys /PDB:obj\nuasynccable.pdb /LIBPATH:"%~1\Lib\%V%\km\x64" obj\*.obj ^
 portcls.lib stdunk.lib ks.lib ksguid.lib libcntpr.lib ntoskrnl.lib hal.lib wmilib.lib BufferOverflowFastFailK.lib ntstrsafe.lib || exit /b 1

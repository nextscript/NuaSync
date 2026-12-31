# Building NuaSync

NuaSync runs on Windows only: capturing, playback and program detection use Windows audio interfaces directly.

**Required:** Visual Studio 2022 Build Tools (C++) with a Windows 10/11 SDK, CMake 3.24 or later, Ninja, Qt 6.10.3 (`msvc2022_64`), NSIS for the setup, Python 3 for the checks. Qt is expected in `C:\Qt\6.10.3\msvc2022_64`; set `QT_ROOT_DIR` for another folder.

| Command (PowerShell) | Result |
|---|---|
| `scripts\build.ps1` | programs in `build\release\bin` |
| `scripts\test.ps1` | unit tests; `-Integration` adds tests with real sound devices |
| `scripts\package.ps1` | `dist\NuaSync-Setup.exe` and `dist\NuaSync-portable.zip` |
| `tests\installer.ps1` | checks setup and portable version |
| `python translations\check.py` | checks all languages; `--update` reads new texts from the source |

## GitHub Actions
[`build.yml`](../.github/workflows/build.yml) builds, tests and packages every push to `main`. A tag that matches the version in `CMakeLists.txt`, for example `v1.0.0`, also publishes a release with the text from `CHANGELOG.md`. Tests that need real audio devices (`tests/integration`, most of `tests/ui`) run only on a PC with virtual cables.

## Layout
`src/engine` audio engine process · `src/ui` interface · `translations` languages · `installer` setup · `tests` tests · `driver` archived driver experiment, neither built nor shipped

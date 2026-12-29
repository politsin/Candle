
# Candle — Marlin / CNC fork

Это форк [Denvi/Candle](https://github.com/Denvi/Candle) для нашего стенда с
Marlin, лазером и ЧПУ. Оригинальный Candle остаётся совместимым с GRBL; ниже
сохранена его исходная документация.

## Что изменено в этом форке

- **Marlin и Wi‑Fi.** Выбор протокола Marlin, подключение через Serial или
  ESP32 Wi‑Fi/Telnet, корректные home/jog/stop-команды и понятный статус
  соединения. Подробнее: [MARLIN.md](MARLIN.md).
- **Слой автоматизации.** Локальный HTTP API для диагностики, подключения,
  открытия G-code, чтения состояния и безопасного управления тестовым стендом.
  Он рассчитан на интеграцию с ИИ и машинным зрением; API не доступен из сети.
  Подробнее: [AUTOMATION.md](AUTOMATION.md).
- **Qt 6.12.** Сборка переведена на актуальный Qt 6.12.1 без QtScript/Qt 5;
  пользовательские команды реализованы нативно и настраиваются из интерфейса.

Candle
-----------
GRBL controller application with G-Code visualizer written in Qt.

![screenshot](/screenshots/screenshot_main_window.png)

Supported functions:
* Controlling GRBL-based cnc-machine via console commands, buttons on form, numpad.
* Monitoring cnc-machine state.
* Loading, editing, saving and sending of G-code files to cnc-machine.
* Visualizing G-code files.

System requirements for running "Candle":
-------------------
* Windows/Linux (Ubuntu)/macOS/Raspberry Pi OS (Trixie)
* CPU with SSE2 instruction set support on x86, or an ARM CPU (including Apple silicon on macOS)
* Graphics card with OpenGL 2.0 support
* 120 MB free storage space

Downloads
----------
Latest release versions:

* [Releases](https://github.com/Denvi/Candle/releases)

Nightly build versions:

[![Nightly / Windows (x64)](https://github.com/Denvi/Candle/actions/workflows/nightly-windows.yml/badge.svg)](https://github.com/Denvi/Candle/actions/workflows/nightly-windows.yml)

* [Nightly](https://github.com/Denvi/Candle/releases/tag/nightly)

AI agents automation (MCP)
----------
Candle embeds a minimal MCP (Model Context Protocol) server over HTTP (127.0.0.1 only),
disabled by default. In **Settings → Connection → MCP**, enable the local server
and optionally allow machine control. Click OK to apply both switches immediately.
The server preference is saved globally. Machine control expires when Candle exits.
Command-line options are also available for headless sessions:

```
candle --mcp                # endpoint at http://127.0.0.1:8765/mcp
candle --mcp-port 9000      # custom port
candle --mcp --mcp-allow-motion   # unlock gcode_send/jog/motion_control/job_control
```

Tools exposed: machine_state (with a modalDialog signal when a popup blocks the main
window), console_tail, status_report, grbl_query (print queries only; use status_report
for the '?' real-time report), gcode_send, jog, motion_control,
job_control, file_load, program_summary, program_lines, ui_tree, ui_click (by objectName
or dialog button text), ui_set, message_box (inspect/dismiss blocking message popups),
action_list, action_trigger, screenshot. Motion tools are
locked until machine control is enabled; screenshots include the visualizer and any
open dialogs. The endpoint is plain JSON-RPC, so scripts/CI can use it without an MCP client.

Previous versions:

For GRBL v1.1 firmware

* Windows: [candle_1.1.7.zip](https://github.com/Denvi/Candle/releases/download/v1.1/Candle_1.1.7.zip)
* Linux: [candle_1.1.7.tar.gz](https://github.com/Denvi/Candle/releases/download/v1.1/Candle_1.1.7.tar.gz)

For GRBL v0.9 and below

* Windows: [candle_1.0.11.zip](https://github.com/Denvi/Candle/releases/download/v1.0/Candle_1.0.11.zip)
* Linux: [candle_1.0.11.tar.gz](https://github.com/Denvi/Candle/releases/download/v1.0/Candle_1.0.11.tar.gz)

Build instructions
------------------

Use CMake 3.21 or newer and Qt 6.12.1 with Qt Multimedia, Qt Serial Port,
Qt WebSockets, Qt 5 Compatibility Module and Qt Tools. The Windows preset
uses MSVC 2022 x64. Override the SDK path with `-DCMAKE_PREFIX_PATH` if needed.

```powershell
cmake --preset windows-x64-qt6-release
cmake --build --preset windows-x64-qt6-release --parallel 4
cmake --install build-qt6 --config Release
```

The portable folder `build-qt6/Candle` includes the GUI, console executable,
Qt dependencies, translations and help. Use `candle-cli --mcp` to run headless
with the local HTTP API and MCP. The console starts disconnected by default.

On Linux, set `CMAKE_PREFIX_PATH` to the Qt SDK and use `linux-x64-release`
as the configure and build preset, then run `cmake --install build`.
### macOS 14.4 or later

Use Xcode, CMake, Ninja, Python 3 and the universal Qt 6.12.1 macOS SDK
with Qt5Compat, Multimedia, SerialPort, WebSockets, SVG and Tools.
Set `CMAKE_PREFIX_PATH` to the SDK and add its `bin` directory to `PATH`.

```sh
arch=arm64  # use x64 for Intel
cmake --preset "osx-$arch-release"
cmake --build --preset "osx-$arch-release" --parallel 4
bash deploy/mac/package.sh "$arch"
```

The script generates a locally signed DMG and runs simulator checks when
the target matches the host CPU. Open the image and drag Candle to Applications.
For a disconnected start, run `/Applications/Candle.app/Contents/MacOS/Candle --no-connect`.
The camera preview runs only while its panel is visible.

Before creating new issue
------
Candle works with CNC controlled by GRBL firmware, many problems can be solved by using proper version of GRBL, using proper configuration.

Please read GRBL wiki: 
- GRBL v0.9-: https://github.com/grbl/grbl/wiki
- GRBL v1.1: https://github.com/gnea/grbl/wiki

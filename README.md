# Chat Bot Scenario Editor

Qt Widgets application for creating and editing MAX chatbot scenarios. Scenarios are stored separately as JSON files in the application data directory. Each file contains editable scenario data and a `max_messages` export with MAX inline keyboards.

## Build

Requirements: CMake 3.21+, a C++17 compiler, and Qt 5.15+ or Qt 6 with Widgets, Network, and Test modules.

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Run the application:

```sh
./build/Чат\ Бот/scr/chat_bot
```

## Windows Build

On Windows, install Visual Studio 2022 Build Tools with the C++ workload, CMake, and a Qt 6 MSVC 2022 x64 kit with Widgets, Network, and Test modules. Extract `ChatBotEditor-Windows.zip`, then double-click `build_windows.bat`. It opens a PowerShell build and keeps the result visible. Alternatively, run this in PowerShell from the extracted folder:

```powershell
.\build_windows.ps1
```

The script automatically finds a matching kit under `C:\Qt`, configures and builds the app, runs tests, then uses `windeployqt` to create a runnable folder at `build-windows\package`. If Qt is installed elsewhere, pass its kit path explicitly:

```powershell
.\build_windows.ps1 -QtRoot "D:\Qt\6.12.1\msvc2022_64"
```

## Linux-to-Windows MinGW Cross-Build

On Arch Linux, install the MinGW-w64 compiler and runtime packages. Qt itself must also be built for Windows with the MinGW target; the Linux Qt libraries cannot be linked into a Windows executable. Set `QT_MINGW_ROOT` to that target Qt prefix and run:

```sh
QT_MINGW_ROOT="$HOME/.local/opt/chatbot-cross/qt6-mingw" ./build_windows_mingw.sh
```

The cross-build skips executing tests because the produced Windows test programs cannot run natively on Linux. The resulting app and its Qt/MinGW DLLs are placed in `build-windows-mingw/package`.

The project enables UTF-8 source handling for MSVC and uses Qt file APIs for paths, including Windows user directories containing non-ASCII characters.

## Run A MAX Scenario

1. Create a bot in the MAX business platform and obtain its access token.
2. Start a conversation with the bot or add it to the target chat, then obtain that chat's ID.
3. Select a saved scenario and press the round play button.
4. Enter the bot token and chat ID in the prompts. The token field is masked and the token is not written to disk.

For convenience, the prompts are prefilled from `MAX_BOT_TOKEN` and `MAX_CHAT_ID` environment variables when set.

The runner sends greeting messages, asks each question with an inline keyboard, advances when a callback button is pressed, sends conclusion messages, and accepts `начать` or `/start` to repeat the scenario.

This desktop runner uses MAX Long Polling for development and testing. MAX recommends Webhooks for production, and Long Polling cannot run at the same time as a Webhook for the same bot. The bot must have access to the configured dialog or chat. Requests use `platform-api2.max.ru` with the access token in the `Authorization` header.

## Scenario Files

Each scenario is stored as `<id>.json` under Qt's `AppDataLocation`. Files include the editable `scenario` object and `max_messages`, where question answers are represented as MAX `inline_keyboard` callback buttons. An older `scenarios.json` array is migrated to individual files when the app loads it.
# NetMonitor

An open-source Windows network monitoring application, written in modern C++
with a glassmorphism Qt 6 interface.

NetMonitor is an **original implementation** inspired by the general idea of
desktop network monitoring tools (visibility into processes, connections, and
bandwidth). It does not use or derive from any third-party application's
source code, UI design, branding, or assets.

![Windows 10/11 x64](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-blue)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)
![Qt 6](https://img.shields.io/badge/UI-Qt%206%20Widgets-41cd52)
![License: MIT](https://img.shields.io/badge/license-MIT-green)

![NetMonitor dashboard](docs/screenshot.png)

### Features

- **Live connection monitoring** — every TCP/UDP connection on the machine
  (IPv4/IPv6), refreshed on a configurable interval, with the owning process,
  PID, endpoints, and state.
- **Traffic dashboard** — animated gauge, TCP/UDP counters, WAN/LAN meters,
  live graph, and a world map of remote endpoints by country.
- **Per-application view** — connections grouped by app with real executable
  icons.
- **VirusTotal integration** — one-click hash lookup of any process's
  executable (bring your own free API key; see below).
- **Alerts** — feed of notable events plus desktop notifications.
- **Modern glass UI** — frameless window over the Windows 11 acrylic
  backdrop, light/dark themes, switchable accent colors, animated controls.

## VirusTotal API key

The scanner needs a (free) [VirusTotal API key](https://www.virustotal.com/).
Paste it in **Settings → Integrations** inside the app.

The key is stored **locally on your machine** (per-user via `QSettings`, i.e.
the Windows registry). It is never written to any file in this repository —
cloning or forking this project shares no secrets.

## Administrator rights

`NetMonitorQt` embeds a UAC manifest and asks for elevation at launch.
Connections are visible without admin, but resolving executable paths of
services/SYSTEM processes (for icons, "open file location", and VirusTotal
scans) requires it. A few OS-protected processes (e.g. Defender) never expose
their path — that is Windows by design.

## Architecture

The codebase is split into independent static-library modules, each with a
narrow, explicit responsibility and a clean public header interface. There is
no shared global/mutable state — dependencies are passed explicitly
(constructor injection) between modules.

```
src/
├── Utils/     Generic helpers: JSON value type, string/file utilities.
├── Logger/    Lightweight leveled logger (console + file sinks).
├── Core/      Cross-cutting infrastructure: event bus, config manager,
│              thread manager, exception type.
├── Process/   Process enumeration, PID -> executable path resolution,
│              in-memory process cache (Toolhelp32 + QueryFullProcessImageName).
├── Network/   Connection enumeration (IP Helper API: GetExtendedTcp/UdpTable),
│              adapter enumeration, monitoring interfaces.
├── UI/        Minimal native Win32 shell (always builds, no Qt required).
├── QtUI/      The full Qt 6 frontend: theme / util / widgets / models /
│              controllers / pages / app.
└── App/       Win32 application orchestrator.
```

Dependency direction is one-way: `Utils` ← `Logger` ← `Core` ←
{`Process`, `Network`, `UI`} ← `App`. Lower layers never include headers
from higher layers.

The Qt frontend is theme-driven: every color flows from a central
`ThemeManager` palette (no hardcoded colors in widgets), so light/dark and
accent switching restyle the whole app at once. Icons are SVG, tinted at
render time.

## Building

Requirements:

- Windows 10/11 x64
- Visual Studio 2022 or newer (Desktop development with C++ workload)
- CMake ≥ 3.20
- **Qt 6.5+** (only for the `NetMonitorQt` frontend; the Win32 shell builds
  without it)

```powershell
# Win32 frontend only (no Qt needed):
cmake -S . -B build -A x64
cmake --build build --config Release

# Win32 + Qt frontend: point CMake at your Qt 6 install:
cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/6.7.2/msvc2022_64"
cmake --build build --config Release
```

Executables land in `build\bin\Release\` (`NetMonitor.exe`, and
`NetMonitorQt.exe` when Qt is present). To run the Qt app outside the build
machine, use `windeployqt NetMonitorQt.exe` to copy the Qt DLLs next to it.

## Roadmap

- Per-process bandwidth measurement
- Persistent traffic history (beyond the in-memory rolling window)
- DNS query monitoring
- Firewall rule inspection/management
- Elevated-startup support via Scheduled Task (the Run-key startup toggle
  cannot elevate)

## Contributing

Issues and pull requests are welcome. Keep the module boundaries (see
Architecture) and the no-hardcoded-colors rule for UI work.

## License

[MIT](LICENSE)

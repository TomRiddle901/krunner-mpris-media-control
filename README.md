# MPRIS Media Controller

A standalone Qt Widgets application for controlling MPRIS-compatible media players.

## Features

- Supports multiple MPRIS-compatible players;
- Player selection when multiple players are available;
- Title, artist, playback position and duration;
- Previous, play/pause and next controls;
- Rewind and fast-forward buttons: click to seek 5 seconds or hold to seek
  continuously;
- Shuffle and repeat controls for players that support the MPRIS `Shuffle` and
  `LoopStatus` properties; repeat cycles through off, current track and playlist,
  with distinct icons and a larger `1` badge at the upper right for single-track
  repeat;
- Click the playback track to seek directly or drag the slider; periodic
  updates do not move it while dragging;
- Per-player volume slider and current volume display;
- Dedicated volume down/up buttons adjust the selected player's volume in
  5% increments;
- Icon-only mute toggle is placed at the end of the volume controls;
- Automatic playback information updates;
- Popup hiding when the window loses focus;
- System tray integration;
- `--toggle` support for custom global shortcuts;
- Native Qt light and dark theme support.

## Requirements

- Qt 6
- An MPRIS-compatible media player
- CMake
- C++17 compiler

## Build

Clone the repository:

```bash
git clone https://github.com/TomRiddle901/krunner-mpris-media-control.git
cd krunner-mpris-media-control
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build -j"$(nproc)"
```

## Installation

Install the application locally:

```bash
cmake --install build --prefix "$HOME/.local"
```

The executable is installed as:

```text
~/.local/bin/mpris_media_controller
```

## Usage

Start the controller directly from the build directory:

```bash
./build/mpris_media_controller
```

After local installation, start the controller with:

```bash
mpris_media_controller
```

Toggle the popup:

```bash
mpris_media_controller --toggle
```

The `--toggle` command can be assigned to a KDE custom shortcut, for example:

```text
Alt + M
```

When the controller window is active, the following shortcuts are available:

| Shortcut | Function |
| --- | --- |
| `Ctrl + Q` | Quit the application |
| `Ctrl + R` | Refresh players and metadata |
| `Ctrl + Up` | Increase selected player's volume by 5% |
| `Ctrl + Down` | Decrease selected player's volume by 5% |
| `M` | Mute / restore selected player's previous volume |
| `Ctrl + S` | Stop playback |
| `Space` | Play / pause |
| `Shift + Left` | Rewind 5 seconds |
| `Shift + Right` | Advance 5 seconds |
| `Ctrl + Shift + Left` | Rewind 30 seconds |
| `Ctrl + Shift + Right` | Advance 30 seconds |
| `Ctrl + Right` | Next track |
| `Ctrl + Left` | Previous track |
| `Esc` | Hide the controller |

These shortcuts only work while the controller window is active, not when it is
hidden in the system tray.

`Ctrl + R` forces an immediate refresh; player and metadata information is also
updated automatically every 500 ms.

The volume shortcuts adjust the selected MPRIS player's volume, not the system
volume, and keep it between 0% and 100%.
Volume values reported as 99% or higher are treated and displayed as 100% to
account for players that report a value slightly below maximum after a
maximum-volume request.
Wrapped D-Bus volume values are unwrapped before updating the slider and
percentage or applying volume adjustments.

The controller remains active in the system tray while its popup is hidden.

## MPRIS

The application communicates with players through the standard MPRIS D-Bus interfaces. No player-specific integration is required.

## License

This project is licensed under the GNU General Public License v3.0 or later.
See [LICENSE](LICENSE) for details.

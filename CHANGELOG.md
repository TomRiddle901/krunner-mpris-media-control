# Changelog

All notable changes to this project are documented in this file.

---

## [2.3.4] - 2026-12-04

### Changed

- Add separate theme colors for general, title, artist, and album text.
- Apply the individual theme text colors to the title, artist, and album labels.
- Replace legacy text getter calls in the media controller with `textColor()`.
- Remove the obsolete `primaryText()` and `secondaryText()` getters.
- Remove the redundant initial stylesheet from the artist label.
- Remove the redundant initial stylesheet from the album label.
- Remove the redundant initial stylesheet from the playback time label.
- Remove the redundant initial stylesheet from the duration label.

## [2.3.3] - 2026-12-03

### Changed

- Style the player selector with theme-derived colors while preserving its
  existing geometry.
- Use the primary theme text color for the disabled player selector.
- Apply the theme text palette to the selector and refresh it when the theme
  changes.
- Apply theme colors to the player status badge.
- Use the theme's primary text color for the refresh action icon.
- Refine the themed menu's corner radius and item spacing.
- Add a pointing-hand cursor and inset hover highlighting to menu items.
- Use theme-provided colors for the artwork placeholder and border.
- Remove the redundant initial stylesheet from the technical metadata label.
- Remove the redundant initial stylesheet from the track title label.

## [2.3.1] - 2026-12-02

### Added

- Define the `ThemeManager` interface for theme modes and palette access.
- Load and validate theme palettes from JSON and expose colors for selected
  modes.
- Use Qt's `ApplicationPaletteChange` event to refresh System mode without
  relying on the deprecated palette-change signal.

### Changed

- Add a `ThemeManager` pointer to `MediaController` to prepare theme wiring.
- Load the theme JSON during controller initialization and refresh styles and
  icons when the selected theme changes.
- Read the controller's primary text color from `ThemeManager`.
- Read the controller's accent color from `ThemeManager`.
- Use `ThemeManager` colors for the controller's dynamic icons.
- Style the controller card with the selected theme's surface and border colors.
- Apply the secondary theme color to album and technical metadata text, with
  the technical label background derived from the theme border color.
- Use the primary text color for title, artist, volume percentage and time
  labels, and the theme border color for the unplayed slider track.
- Apply the window theme color to the controller's central wrapper.
- Keep the wrapper translucent and remove its stylesheet border.
- Style both sliders with transparent backgrounds and explicit themed track,
  progress and handle colors.
- Derive the Play/Pause button's neutral background and border from the theme.
- Use theme-derived hover and pressed colors for transport, Repeat and Shuffle
  buttons.
- Use theme-derived hover and pressed colors for the volume adjustment buttons.
- Theme the Mute button's neutral, hover and pressed states while preserving
  its disabled-state treatment and mute icon.
- Use theme-derived hover and pressed colors for the Hide and More header
  actions.
- Derive the Quit button's normal background, border and text color from the
  active theme.
- Store the More actions menu as a controller member for theme styling while
  preserving the refresh action's progress feedback.
- Apply theme colors to the More actions menu and its selected items.

## [2.3.0] - 2026-12-02

### Added

- Add placeholder settings-dialog and theme-manager files to the CMake target.
- Add JSON defaults for theme palettes, startup and general preferences, and
  the controller's existing shortcuts.
- Add test fixtures mirroring the default settings and theme JSON files.

## [2.2.6] - 2026-12-01

### Added

- Add shuffle and repeat controls using the MPRIS `Shuffle` and `LoopStatus`
  properties, with active-state icons and repeat modes for the current track
  or playlist.
- Disable shuffle or repeat controls when the selected player does not expose
  the corresponding MPRIS property.
- Add volume down/up buttons that adjust the selected player's volume by 5%;
  disable them when the player does not expose MPRIS `Volume`.

### Changed

- Make the mute control icon-only and place it after the volume slider and
  adjustment buttons.
- Redesign the repeat icons with larger two-way arrows and a prominent `1` for
  single-track repeat, positioned at the upper right.
- Enlarge the single-track repeat `1` to improve its visibility.

### Fixed

- Unwrap D-Bus-wrapped MPRIS volume values before displaying or adjusting them.

## [2.1.5] - 2026-11-30

### Added

- Add an audio toggle button beside the volume slider, with an icon and label
  that reflect whether the player is muted.
- Add a manual action to detect active players and refresh playback metadata,
  with temporary progress feedback.
- Add a button to hide the controller window without quitting the application.
- Add rewind and fast-forward buttons that seek 5 seconds on click and
  continuously while held.

### Changed

- Redesign the controller as a rounded, shadowed card with theme-aware vector
  controls, rounded artwork, and a live playback-status badge.
- Set the controller to a 486x376 landscape window with 124 px artwork.
- Refresh artwork and custom icons when the system theme changes.
- Derive secondary text, footer controls, status badges and muted icons from
  the active window-text palette color.
- Style the play/pause button with a theme-accent outline and icon.
- Center the full transport group in the order Rewind, Previous, Play/Pause,
  Next and Fast Forward.
- Arrange the top-right controls as overflow menu, Hide and Quit, with Refresh
  inside the clickable three-dot menu.
- Add a 12 px top margin to the playback progress layout.
- Apply consistent flat styling to the footer buttons and show visible feedback
  while refreshing players.
- Hide the player selector when no MPRIS players are available and wrap long
  track titles to keep the controller layout compact.

## [2.1.4] - 2026-11-28

### Changed

- Style the player selector as a theme-aware pill and enable its dropdown only
  when multiple players are available.

## [2.1.3] - 2026-11-28

### Added

- `M` shortcut to mute and restore the selected player's previous volume.
- `Ctrl+Shift+Left` and `Ctrl+Shift+Right` shortcuts to seek backward or
  forward by 30 seconds.

### Changed

- Clicking the progress track now seeks directly to the selected position,
  while periodic updates leave the slider untouched during a drag.

### Fixed

- Treat player volume values of 0.99 or higher as 100% to handle players that
  report a slightly reduced value after receiving a maximum-volume request.
- Disable seeking when the player does not support it, and report invalid
  MPRIS track IDs and `SetPosition` errors.

## [2.1.2] - 2026-11-27

### Added

- `Ctrl+S` shortcut to stop playback; MPRIS command errors are logged when a
  player cannot execute the requested command.
- `Shift+Left` to rewind and `Shift+Right` to advance 5 seconds when the player
  supports seeking.
- `Ctrl+Up` and `Ctrl+Down` shortcuts to adjust the selected player's
  volume in 5% increments, bounded between 0% and 100%.
- A per-player volume slider and percentage label.

### Changed

- Volume slider changes are sent to the player when dragging ends, while the
  label updates immediately and periodic refreshes do not move the slider
  during a drag.

## [2.1.1] - 2026-11-13

### Added

- Window-local keyboard shortcuts:
  - `Ctrl+Q` to quit the application.
  - `Ctrl+R` to refresh players and metadata.
  - `Space` to toggle play/pause.
  - `Ctrl+Right` to play the next track.
  - `Ctrl+Left` to play the previous track.
  - `Esc` to hide the controller.

### Changed

- Playback shortcuts are handled at window level, independently of which
  controller widget has focus.
- Documented that these shortcuts work only while the controller window is
  active; `Alt+M` remains the KDE custom shortcut for showing it.

## [2.1.0](https://github.com/TomRiddle901/krunner-mpris-media-control/releases/tag/MPRISMediaControl_2.1.0) - 2026-11-13

### Added

- Improved MPRIS metadata handling through the standard `GetAll` D-Bus call.
- Fallback metadata extraction from local media files when player metadata is incomplete.

### Changed

- Prefer Elisa when multiple MPRIS players are available and no player is selected.
- Refresh player data immediately when the controller window is activated.
- Preserve the tray-resident background behavior when the controller loses focus.
- Improved artist and album label readability with theme-aware text color and wrapping.

### Fixed

- Restored player selector signals after refreshing the available players.
- Preserved the selected player across periodic player list refreshes.

## [2.0.0] - 2026-11-06

### Changed

- Replaced the KRunner plugin with a standalone Qt Widgets application.
- Removed the KRunner, Milou and Plasma environment integration.
- Added a tray-resident controller with `--toggle` support.

### Added

- Player selection for multiple MPRIS-compatible media players.
- Previous, play/pause and next playback controls.
- Clickable and draggable playback position slider.
- Automatic playback information updates.

## [1.0.1](https://github.com/TomRiddle901/krunner-mpris-media-control/releases/tag/MPRISMediaControl_1.0.1) - 2026-11-06

### Added
- Standalone Qt Widgets media controller.
- Player selection for multiple MPRIS-compatible media players.
- Previous, play/pause and next playback controls.
- Clickable and draggable playback position slider.
- Automatic playback information updates.
- System tray integration.
- Popup hiding when focus is lost.
- `--toggle` command for showing or hiding the controller.
- Support for building and installing the standalone media controller with CMake.

## [1.0.0](https://github.com/TomRiddle901/krunner-mpris-media-control/releases/tag/MPRISKrunnerMaster) - 2026-10-05

### Added

- Initial public release of KRunner MPRIS Media Control.
- Support for generic MPRIS-compatible media players through D-Bus.
- Support for the `player`, `media` and `mpris` KRunner queries.
- Support for searches using `player <query>`, `media <query>` and `mpris <query>`.
- Automatic selection of the currently playing MPRIS player.
- Fallback to paused or available players when no player is currently playing.
- Display of the media player icon.
- Display of the current track title and artist.
- Playback progress bar.
- Previous track control.
- Play/pause control.
- Next track control.
- Custom Milou QML layout for the MPRIS media-control panel.
- Support for local user installation through CMake.
- Plasma environment configuration for loading the custom KRunner and Milou components.
- GPL-3.0-or-later licensing.

### Technical

- C++17 implementation.
- Qt 6.
- KDE Frameworks 6.
- KRunner.
- MPRIS over D-Bus.
- CMake build system.
- Custom QML/Milou result delegate.
<p align="center">
  <img src="./assets/images/zerotrola.png" alt="Zerotrola" width="140" />
</p>

<div align="center">
  <h1>Zerotrola</h1>
  <p>A faithful, battery-friendly music player for the M5Stack Cardputer Zero.</p>
</div>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Cardputer%20Zero-5A5A5A?style=flat-square" alt="Cardputer Zero" />
  <img src="https://img.shields.io/badge/Linux-ARM64-A22846?style=flat-square&logo=linux&logoColor=white" alt="Linux ARM64" />
  <img src="https://img.shields.io/badge/LVGL-9.5-2A9FD6?style=flat-square" alt="LVGL" />
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++17" />
  <img src="https://img.shields.io/badge/License-MIT-green?style=flat-square" alt="MIT" />
</p>

## Screens

<div align="center">
<table>
  <tr>
    <td align="center"><img src="./screenshot/zerotrola_nowplaying.png" width="260" alt="Now Playing" /><br><sub><b>Now Playing</b></sub></td>
    <td align="center"><img src="./screenshot/zerotrola_home.png" width="260" alt="Home" /><br><sub><b>Home</b></sub></td>
    <td align="center"><img src="./screenshot/zerotrola_queue.png" width="260" alt="Up Next" /><br><sub><b>Up Next</b></sub></td>
  </tr>
  <tr>
    <td align="center"><img src="./screenshot/zerotrola_library.png" width="260" alt="Library" /><br><sub><b>Library</b></sub></td>
    <td align="center"><img src="./screenshot/zerotrola_playlists.png" width="260" alt="Playlists" /><br><sub><b>Playlists</b></sub></td>
    <td align="center"><img src="./screenshot/zerotrola_settings.png" width="260" alt="Settings" /><br><sub><b>Settings</b></sub></td>
  </tr>
  <tr>
    <td align="center"><img src="./screenshot/zerotrola_help.png" width="260" alt="Help" /><br><sub><b>Help</b></sub></td>
    <td align="center"><img src="./screenshot/zerotrola_about.png" width="260" alt="About" /><br><sub><b>About</b></sub></td>
  </tr>
</table>
</div>

---

## Why

The music players that ship on the Cardputer Zero are frustrating: the native one
can't turn the screen off (so it drains the battery just to show a paused track),
and the alternatives shuffle an album out of its real running order. Zerotrola is a
no-nonsense local player built to fix exactly that:

- **It plays with the screen fully off.** Press a key and the backlight comes back.
- **It keeps albums in their original track order** — tracks play in the natural
  order of their filenames (`01, 02, ... 10, 11`, never `1, 10, 11, 2`), so a record
  plays the way it was meant to.

> The Cardputer Zero is a **Linux ARM64** handheld (Raspberry Pi OS based), not an
> ESP32 device. Zerotrola is a native Linux app drawing to the framebuffer with LVGL.

## Features

- **Folder-based library** — one folder is one album; browse and play FLAC / MP3 / WAV.
- **Original track order** preserved by natural filename sort.
- **Screen-off playback** — the backlight blanks after an idle timeout (configurable)
  to save battery; playback keeps going. Any key wakes the screen without skipping.
- **Now Playing** — large cover art with a bright edge, a yellow track title and
  teal artist/album, a two-tone (elapsed/remaining) progress bar, elapsed/total
  time with the active repeat / shuffle / favorite modes, and a discreet row of
  bracketed shortcut buttons.
- **Up Next queue** — press `Enter` (or `8`) in the player to see the upcoming
  tracks in play order (honoring shuffle); jump straight to any of them.
- **Number-row shortcuts** — keys `4`–`8` map to prev / play / next / favorite /
  Up Next, with a discreet strip in Now Playing lined up over the physical keys.
- **Status bar** — the fixed **Zerotrola** brand, a clock, Wi-Fi and battery, plus
  a now-playing indicator (play/pause and volume) visible on every screen.
- **Playlists** — build your own playlists as `.m3u` files: add a whole album or a
  single song from the library, or the current track from Now Playing. Pick an
  existing playlist or type a new name on the device.
- **Favorites** — one key favorites the playing track into an auto-managed
  **Favorites** playlist.
- **Repeat & shuffle** — repeat off / all / one, and shuffle that keeps the current
  track and reorders the rest.
- **Surprise me** — plays a random track from anywhere in the library.
- **On-screen feedback** — quick toasts confirm favorites and playlist additions.
- **Tags & cover art** read straight from the files (FLAC Vorbis comments + PICTURE
  blocks; MP3 ID3v2 `TIT2`/`TPE1`/`TALB` + `APIC`).
- **Home menu** with Music Library, Playlists, Surprise me, Settings, Help and About,
  in a retro themed menu (orange title, icons, highlighted selection).
- **Settings** — dark/light theme, screen-off timeout, screen brightness, and a
  built-in **folder browser** to pick the music library directory.
- **Help screen** — a full on-device reference of every key.

## Controls

The Cardputer Zero has no arrow keys, so directions are mapped to letter keys:

| Key | Action |
| --- | --- |
| `F` / `X` | Move up / down |
| `Z` / `C` | Left / right (back / open, or seek in the player) |
| `Enter` | Open / select |
| `Space` / `Q` | Play / pause |
| `W` / `E` | Previous / next track |
| `A` | Mute |
| `S` / `D` | Volume down / up |
| `R` | Repeat: off / all / one |
| `T` | Shuffle on / off |
| `4` / `5` / `6` | Previous / play / next (number-row shortcuts) |
| `7` / `8` | Favorite / open the Up Next queue |
| `P` | Add song / album to a playlist |
| `G` | Favorite the current track |
| `Enter` (player) | Open the Up Next queue |
| `Tab` | Toggle Now Playing |
| `Backspace` | Screen on / off |
| `ESC` (hold) | Quit |
| `PrtSc` | Screenshot |
| `Help` | Open the Help screen |

## Build

Zerotrola cross-compiles on macOS to an `arm64` Debian package, and also runs in a
desktop simulator for quick UI iteration.

### Desktop simulator (fastest iteration)

```bash
cmake --build --preset darwin-arm64-dbg
ZEROTROLA_MUSIC_DIR=/path/to/music ./build/darwin-arm64/Debug/zerotrola
```

### Device package (Cardputer Zero)

Cross toolchain (once):

```bash
brew tap messense/macos-cross-toolchains
brew install aarch64-unknown-linux-gnu dpkg
```

Configure, build and package:

```bash
cmake --workflow --preset cp0-cross-package
# -> dist/Zerotrola_<version>_rev1_arm64.deb
```

## Install on the device

Copy the package over and install it:

```bash
scp dist/Zerotrola_*_arm64.deb <user>@<cardputer-ip>:/tmp/
ssh <user>@<cardputer-ip> 'sudo dpkg -i /tmp/Zerotrola_*_arm64.deb'
```

Or use the helper (set the remote first):

```bash
REMOTE_USER=<user> REMOTE_HOST=<cardputer-ip> ./deploy.sh
```

Configuration lives at `~/.config/zerotrola/zerotrola.conf` on the device; with no
`music_dir` set it defaults to `~/Music`. Playlists are stored as `.m3u` files under
`~/.config/zerotrola/playlists/`.

## Architecture

Model–View–ViewModel on top of LVGL:

- **Model** — folder library and the audio engine.
- **ViewModel** (`BaseViewModel`) — owns playback and navigation state, exposes it
  as reactive LVGL subjects, and holds the actions the screens and key controller call.
- **View** — one screen per page (Home, Library, Now Playing, Up Next, Playlists,
  Add to Playlist, Text Entry, Settings, Folder Picker, Help, About), driven by a
  `ScreenManager`.

```
src/
├── app/         # entry point, screen manager, key controller, config
├── model/       # library, audio engine, metadata parsing
├── viewmodel/   # BaseViewModel: state + actions
├── view/        # screens and widgets
├── reactive/    # LVGL subject bindings
└── platform/    # framebuffer, input, backlight, screenshots
```

### Tech stack

- [LVGL 9.5](https://lvgl.io/) for the UI
- [miniaudio](https://miniaud.io/) for playback (PulseAudio on device, CoreAudio on macOS)
- [stb_image](https://github.com/nothings/stb) for cover-art decoding
- CMake + a cross toolchain, packaged with CPack (DEB)

## License

MIT — see [LICENSE](./LICENSE).

Developed by Julio Mauro.

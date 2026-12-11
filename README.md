# EchoPodRe

[![firmware](https://github.com/zoeysmith37/EchoPodRe/actions/workflows/firmware.yml/badge.svg)](https://github.com/zoeysmith37/EchoPodRe/actions/workflows/firmware.yml)

Replacement firmware for the Snowsky (FiiO) Echo Mini 8 GB music player. It's a fork of [EchoPod](https://github.com/BasilSkyWalk/echopod), restyled after RECHO, trimmed down to what gets used, and tuned for battery life and Bluetooth listening. It isn't made or supported by FiiO.

**Use it at your own risk.** It comes with no warranty (see `LICENSE`). Replacing a player's firmware can leave it unable to start; `docs/device-recovery.md` covers bringing one back through maskrom.

## Screenshots

| | |
|---|---|
| ![Cover Flow](docs/screenshots/cover-flow.png) | ![Now Playing](docs/screenshots/now-playing.png) |
| **Cover Flow** | **Now Playing** |
| ![A 24-bit, 96 kHz album with Japanese tags](docs/screenshots/now-playing-hi-res.png) | ![Now Playing Options](docs/screenshots/options.png) |
| **Hi-res, with Japanese in the pixel font** | **Options: hold ≡ on Now Playing** |
| ![Spectrum visualiser](docs/screenshots/visualiser.png) | ![An album with no cover art](docs/screenshots/no-cover.png) |
| **Visualiser** | **Albums without art get a placeholder** |
| ![Recently Played](docs/screenshots/recently-played.png) | ![Settings](docs/screenshots/settings.png) |
| **Recently Played** | **Settings** |

Taken in the simulator with a made-up library; the covers are generated, not real albums.

## Install

1. Download `HIFIEC90.IMG` from the [latest release](https://github.com/zoeysmith37/EchoPodRe/releases/latest), and check it against `SHA256SUMS.txt`.
2. Connect the player. Copy `HIFIEC90.IMG` to the top level of the ECHO MINI drive, deleting any other `HIFIECnn.IMG` there first.
3. Eject, unplug and take the microSD card out.
4. Switch the player off and on again. It shows "Updating" for a minute or two. When it says the update is installed, press any key: the player turns itself off. Hold Power to start EchoPodRe.
5. Put the card back. The first start builds the library and covers.

Delete `HIFIEC90.IMG` from the player once it has installed. `docs/user-guide.md` has the full guide. Each release also has `HIFIEC90-developer.zip`, the same firmware with the Diagnostics menu and frame overlay.

## What it does

- **Plays** FLAC, ALAC, MP3, AAC, Opus and WAV up to 192 kHz, gapless, with **ReplayGain** (track or album) read from tags.
- **Cover Flow** and **Now Playing** in a RECHO-style look with a choice of accent colours. Albums without art get a drawn placeholder.
- **Now Playing Options**: hold ≡ for Shuffle, Repeat, Visualiser and Equaliser.
- **A library built on the player**: Artists, Album Artists, Albums, Genres, Folders, All Songs, Playlists, Favorites and **Recently Played**.
- **Up Next and endless shuffle**, with the queue, position and track format remembered across power-off.
- **Equaliser**: FiiO's presets and a 7-band Custom EQ, with headroom so boosts get louder rather than clipping.
- **Bluetooth headphones**: pairing and up to six remembered. The player waits for paired headphones to connect to it instead of chasing them.
- **English and Japanese**, with Chinese, Japanese and Korean titles drawn in a pixel font.
- **USB** mass storage or USB DAC, and updates itself from a file copy.

## What's different from EchoPod

**Added or changed**

- RECHO-style interface, accent colours, pixel CJK font, title-bar clock and volume.
- ReplayGain, Recently Played, the Now Playing Options menu, a spectrum visualiser and a no-cover placeholder.
- Battery work: the display panel sleeps with the screen off, light tracks (MP3, WAV, FLAC up to 44.1 kHz) play with the chip at 96 MHz, and the second core rests between blocks.
- Playback fixes: no crunch on manual skips or sample-rate changes, no short repeats on hi-res FLAC, no freeze when skipping between hi-res and light tracks.
- Bluetooth: headphones that connect themselves are adopted, with no automatic outgoing reconnects.
- A 2-second Power hold escapes the crash screen; the player switches itself off after installing an update.

**Removed**

- Languages other than English and Japanese, portrait orientation, the DAC filter choice, AutoEQ files and the sleep timer.

`docs/release-notes.md` lists every change.

## Build

On Ubuntu 24.04:

```sh
sudo apt-get install cmake ninja-build clang libclang-rt-18-dev libsdl2-dev gcc-arm-none-eabi libnewlib-arm-none-eabi
pip install -r tools/requirements.txt
```

Firmware:

```sh
cmake --preset release && cmake --build --preset release   # build/release/HIFIEC90.IMG
cmake --preset device && cmake --build --preset device     # build/device/HIFIEC90.IMG, with Diagnostics
```

Simulator and tests:

```sh
CC=clang cmake --preset dev
cmake --build --preset dev
ctest --preset dev -E '^format$'
./build/dev/platform/sim/echo_sim
```

The device build must fit a 157,292-byte code window, so keep an eye on the `code` figure the build prints. Project rules for contributors: no code comments (`python3 tools/check_no_comments.py .`), and `clang-format` on the files you change.

## Releases

Every push builds and tests the firmware on GitHub Actions. To publish a release, open Actions → firmware → Run workflow and enter a version such as `v1.0.1` (pushing a `v*` tag does the same). The release gets `HIFIEC90.IMG`, `HIFIEC90-developer.zip` and `SHA256SUMS.txt`.

## Credits

EchoPodRe stands on [EchoPod](https://github.com/BasilSkyWalk/echopod) by BasilSkyWalk, whose hardware knowledge comes largely from the [ReChord](https://github.com/brnomt/ReChord) project. `CREDITS.md` has the full list. Licensed under the GNU GPL v3, like EchoPod.

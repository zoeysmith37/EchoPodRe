# EchoPodRe

[![firmware](https://github.com/zoeysmith37/EchoPodRe/actions/workflows/firmware.yml/badge.svg)](https://github.com/zoeysmith37/EchoPodRe/actions/workflows/firmware.yml)

Replacement firmware for the Snowsky (FiiO) Echo Mini 8 GB music player. It's a fork of [EchoPod](https://github.com/BasilSkyWalk/echopod) with a RECHO-style makeover. The bits nobody used have been binned, and the rest is tuned for battery life and listening over Bluetooth. It's a personal project and has nothing to do with FiiO.

**Use it at your own risk.** There's no warranty (see `LICENSE`). Swapping a player's firmware can leave it unable to start. If that happens, `docs/device-recovery.md` explains how to bring it back through maskrom.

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

These come from the simulator with a made-up library. The covers are generated, not real albums.

## Install

1. Grab `HIFIEC90.IMG` from the [latest release](https://github.com/zoeysmith37/EchoPodRe/releases/latest) and check it against `SHA256SUMS.txt`.
2. Plug the player in. Delete any old `HIFIECnn.IMG` from the ECHO MINI drive, then copy `HIFIEC90.IMG` to the top level of it.
3. Eject it, unplug it and take the microSD card out.
4. Turn the player off and on again. It shows "Updating" for a minute or two. Once it says the update is installed, press any button and it switches itself off. Hold Power to start EchoPodRe.
5. Pop the card back in. The first start builds the library and covers, which takes a minute or two.

Delete `HIFIEC90.IMG` from the player afterwards, or it'll install again. The full guide is in `docs/user-guide.md`. Each release also comes with `HIFIEC90-developer.zip`, which is the same firmware plus the Diagnostics menu and the frame overlay.

## What it does

- **Plays** FLAC, ALAC, MP3, AAC, Opus and WAV up to 192 kHz, gapless, with **ReplayGain** (track or album) read from tags.
- **Cover Flow** and **Now Playing** in a RECHO-style look, with a choice of accent colours. Albums without art get a placeholder instead of a gap.
- **Now Playing Options**: hold ≡ for Shuffle, Repeat, Visualiser and Equaliser.
- **A library built on the player**: Artists, Album Artists, Albums, Genres, Folders, All Songs, Playlists, Favourites and **Recently Played**.
- **Up Next and endless shuffle.** The queue, your place in the track and its format are all remembered when you switch off.
- **Equaliser**: FiiO's presets and a 7-band custom EQ, with enough headroom that boosts get louder instead of distorting.
- **Bluetooth headphones**: pair up to six. The player waits for your headphones to connect to it rather than chasing after them.
- **English and Japanese**, with Chinese, Japanese and Korean titles drawn in a pixel font.
- **USB**: use it as a drive or as a USB DAC. Updates are just a file copy.

## What's different from EchoPod

**Added or changed**

- RECHO-style interface, accent colours, pixel CJK font, title-bar clock and volume.
- ReplayGain, Recently Played, the Now Playing Options menu, a spectrum visualiser and a no-cover placeholder.
- Better battery life. The screen properly sleeps when it's off. Lighter tracks (MP3, WAV and FLAC up to 44.1 kHz) play with the chip at 96 MHz. The second core has a kip between blocks.
- Playback fixes. No more crunch when you skip or the sample rate changes, no stuttering repeats on hi-res FLAC, and no freezing when you skip between hi-res and lighter tracks.
- Bluetooth: headphones that connect on their own get picked up properly, and the player no longer keeps trying to reconnect by itself.
- Holding Power for 2 seconds gets you off the crash screen, and the player switches itself off after installing an update.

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

The firmware has to fit in a 157,292-byte code window, so keep an eye on the `code` figure the build prints. House rules: no code comments (`python3 tools/check_no_comments.py .` checks), and run `clang-format` on the files you change.

## Releases

Every push gets built and tested on GitHub Actions. To put out a release, go to Actions → firmware → Run workflow and enter a version such as `v1.0.1`. Pushing a `v*` tag does the same. Each release comes with `HIFIEC90.IMG`, `HIFIEC90-developer.zip` and `SHA256SUMS.txt`.

## Credits

EchoPodRe is built on [EchoPod](https://github.com/BasilSkyWalk/echopod) by BasilSkyWalk. Most of EchoPod's hardware know-how comes from the [ReChord](https://github.com/brnomt/ReChord) project. The full list is in `CREDITS.md`. Like EchoPod, it's licensed under the GNU GPL v3.

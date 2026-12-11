Firmware for the Snowsky (FiiO) Echo Mini 8 GB. Not made or supported by FiiO; use at your own risk.

![Now Playing](https://github.com/zoeysmith37/EchoPodRe/raw/main/docs/screenshots/now-playing.png) ![Cover Flow](https://github.com/zoeysmith37/EchoPodRe/raw/main/docs/screenshots/cover-flow.png)

**Files**

- `HIFIEC90.IMG`: the firmware to install.
- `HIFIEC90-developer.zip`: the same firmware with the Diagnostics menu and frame overlay. Unzip it; the file inside is also called `HIFIEC90.IMG`.
- `SHA256SUMS.txt`: checksums for both.

**Install**

1. Copy `HIFIEC90.IMG` to the top level of the player's ECHO MINI drive, deleting any other `HIFIECnn.IMG` first.
2. Eject, unplug, take the microSD card out and restart the player. It shows "Updating" for a minute or two.
3. When it says the update is installed, press any key: the player turns off. Hold Power to start.
4. Put the card back, and delete `HIFIEC90.IMG` from the player.

What's new is in [docs/release-notes.md](https://github.com/zoeysmith37/EchoPodRe/blob/main/docs/release-notes.md).

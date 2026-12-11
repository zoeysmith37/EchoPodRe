Firmware for the Snowsky (FiiO) Echo Mini 8 GB. It's a personal project with nothing to do with FiiO, so use it at your own risk.

![Now Playing](https://github.com/zoeysmith37/EchoPodRe/raw/main/docs/screenshots/now-playing.png) ![Cover Flow](https://github.com/zoeysmith37/EchoPodRe/raw/main/docs/screenshots/cover-flow.png)

**Files**

- `HIFIEC90.IMG`: the firmware to install.
- `HIFIEC90-developer.zip`: the same firmware plus the Diagnostics menu and the frame overlay. Unzip it first. The file inside is also called `HIFIEC90.IMG`.
- `SHA256SUMS.txt`: checksums for both.

**Install**

1. Plug the player in. Delete any old `HIFIECnn.IMG` from the ECHO MINI drive, then copy `HIFIEC90.IMG` to the top level of it.
2. Eject it, unplug it, take the microSD card out and turn the player off and on again. It shows "Updating" for a minute or two.
3. Once it says the update is installed, press any button and it switches itself off. Hold Power to start.
4. Pop the card back in and delete `HIFIEC90.IMG` from the player, or it'll install again.

What's new is in [docs/release-notes.md](https://github.com/zoeysmith37/EchoPodRe/blob/main/docs/release-notes.md).

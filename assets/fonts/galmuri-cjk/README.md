# Galmuri (full)

The pixel Chinese, Japanese and Korean glyph packs (`src/fonts/packs/galmuri_11_cjk.bin` and `galmuri_9_cjk.bin`) are rendered from Galmuri11 and Galmuri9, version 2.40.3, by `tools/glyph_pack.py`. Galmuri is licensed under the SIL Open Font License 1.1 (`OFL.txt`), and so are the packs made from it. Characters Galmuri doesn't have (mostly simplified hanzi from GB 2312) are copied from the Noto pack, `cjk_12.bin` (`fallback_pack_file` in `glyph_pack.json`).

The full font files are about 10 MB together, so they aren't in the repository: the packs are (the Latin-only subsets in `assets/fonts/galmuri` are). To rebuild the packs, take the two files from the `galmuri` npm package, version 2.40.3 (`package/dist/Galmuri11.ttf` and `package/dist/Galmuri9.ttf`):

- `Galmuri11.ttf`: 5,376,428 bytes, SHA-256 `2c709890595668f7bdb6df408420fda957dde0288e95b31a1cc17a2ab98b4b4f`
- `Galmuri9.ttf`: 4,649,144 bytes, SHA-256 `5cb68052ee0a15571747e91c20f145e24b51bb459c6cd58226fafee78d9c0b16`

```sh
npm pack galmuri@2.40.3 && tar xzf galmuri-2.40.3.tgz
cp package/dist/Galmuri11.ttf package/dist/Galmuri9.ttf assets/fonts/galmuri-cjk/
python3 tools/glyph_pack.py --config assets/fonts/glyph_pack.json --output src/fonts/packs
```

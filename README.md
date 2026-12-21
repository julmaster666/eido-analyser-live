# Eido Analyser

[Download Eido Analyser 0.4 beta · Windows x64](https://github.com/julmaster666/eido-analyser-live/raw/refs/heads/main/downloads/Eido-Analyser-0.4-Windows-x64.zip)

Extract the ZIP and open `Eido Analyser.exe`. Portable, unsigned beta. No administrator rights required.

- **Solo** follows `%LOCALAPPDATA%\Warframe\EE.log` read-only. No upload.
- **Create code** generates a session code locally and publishes the latest window of up to 16 runs over HTTPS. Anyone with the code can view it.
- **Join session** → **Paste code** → **Confirm**. No game files required.
- **Overlay** toggles the floating window. Drag the text to move it. Lock or hide the clock in Settings.

A time sample from the Plains anchors the Cetus estimate when available. Use **Copy code** in the host window. No browser required.

Local history lasts until stop, log rotation or exit. Squad names stay local. A question mark means an inferred frame.

## Build

Linux x86-64, GCC, GNU ld with i386pep, Python 3, Node 24 for relay tests only.

```sh
make test build
```

Run `node site/server.mjs` for the standalone viewer at http://127.0.0.1:3097/live.
Sharing requires the matching relay at the HTTPS host in `windows/net.h`.

## Timing

Integer milliseconds. Limb offset 17186. Capshot offset 48109 or 48099. Negative splits are preserved.

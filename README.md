# Eido Analyser

Windows x64 · Eidolon splits from Warframe's EE.log.

- **Solo** follows `%LOCALAPPDATA%\Warframe\EE.log` read-only. No upload.
- **Create code** generates a session code locally and publishes the latest window of up to 16 runs over HTTPS. Anyone with the code can view it.
- **Join** reads snapshots from the relay. No game files required.
- **Overlay** toggles the floating window. Drag the text to move it. Lock or hide the clock in Settings.

A time sample from the Plains anchors the Cetus estimate when available. Copy a code or a viewer link from the host window.

Local history lasts until stop, log rotation or exit. Squad names stay local. A question mark means an inferred frame.

## Build

Linux x86-64, GCC, GNU ld with i386pep, Python 3, Node 22+.

```sh
make test build
```

Run `node site/server.mjs` for the standalone viewer at http://127.0.0.1:3097/live.
Sharing requires the matching relay at the HTTPS host in `windows/net.h`.

## Timing

Integer milliseconds. Limb offset 17186. Capshot offset 48109 or 48099. Negative splits are preserved.

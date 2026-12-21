# Eido Analyser

Windows x64 · Eidolon splits from Warframe's EE.log.

- **Solo** follows `%LOCALAPPDATA%\Warframe\EE.log` read-only. No upload.
- **Create code** generates a session code locally and publishes the latest window of up to 16 runs over HTTPS. Anyone with the code can view it.
- **Join** reads snapshots from the relay. No game files required.
- **Overlay** toggles the floating window. Drag to move, lock for click-through.

The Cetus countdown uses an offline estimate. Copy a code or a viewer link from the host window.

Local history lasts until stop, log rotation or exit. Squad names stay local. A question mark means an inferred frame. Codes are independent of YATE.

## Build

Linux x86-64, GCC, GNU ld with i386pep, Python 3, Node 22+.

```sh
make test build
```

Run `node site/server.mjs` for the standalone viewer at http://127.0.0.1:3097/live.
Sharing requires the matching relay at the HTTPS host in `windows/net.h`.

## Timing

Integer milliseconds. Limb offset 17186. Capshot offset 48109 (YATE) or 48099 (Eido Analyser). Negative splits are preserved.

Timing reference: [YATE](https://github.com/palindromiq/YATE).

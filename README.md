# Eido Analyser

[Download Eido Analyser 0.12 · Windows x64](https://github.com/julmaster666/eido-analyser-live/raw/refs/heads/main/downloads/Eido-Analyser-0.12-Windows-x64.zip) · [Changelog](CHANGELOG.md)

Extract the ZIP and open `Eido Analyser.exe`. Portable, unsigned executable. No administrator rights required.

- **Automatic solo** starts on launch and follows `%LOCALAPPDATA%\Warframe\EE.log` read-only. No upload.
- **Create session** immediately generates a session code locally and publishes the latest window of up to 16 runs over HTTPS. Share the same code with all three teammates. Anyone with the code can view the timings. Leaving returns to automatic solo.
- **Join session** → **Paste code** → **Confirm**. Local reading stops once the client joins.
- **Auto overlay** is on by default. **Before hunt** shows status and the Cetus countdown between hunts, including on the desktop. Green means the local log or live link is available. Amber means waiting. An estimated timer starts with ~. Disable it in Settings → General. Drag the text to move it. Unlock in Settings before moving or resetting the overlay.

A time sample from the Plains anchors the Cetus estimate when available. Use **Copy code** in the host window. No browser required.

- **Last Limb** and **Shrine** share a row. Toggle either in General. Shrine appears for Gantulyst and Hydrolyst when they spawn. Last Limb measures time from run start.
- **Size** in General cycles through 100%, 120%, 140% and 80%. Use Place on screen to see the actual size.
- **2/4** means a host and one active viewer. The count includes current desktop clients and web tabs, not Warframe squad members. Older clients without a temporary ID are invisible to the counter. IDs expire after 10 seconds without a poll, plus relay refresh time. Solo needs no session.
- A single tricap counts immediately, even when starting halfway through the night. Open Statistics → Night summary after the run.

Local history lasts until stop, log rotation or exit. Squad names stay local. A question mark means an inferred frame.

## Desktop

- **Settings → General → Place on screen** displays movable sample timings on the desktop. Drag and save the position.
- **Settings → Options → Choose folder** enables optional CSV backups for solo and host runs. Each observed extraction saves timings in milliseconds without player names or log lines. **Open folder** shows the files in Explorer. Disabling backups keeps existing files.

- **Statistics → Night summary** shows captures, full runs and best/mean real time. Teralyst-only runs are counted after exiting the Plains. Their times run from run start to capture, separate from tricap real times. Local history holds 48 attempts, and live sharing sends the most recent 16. Runs are grouped within 50 minutes of the latest encounter.
- **Settings → Options** controls the summary at dawn, minimize to tray, diagnostics and update checks. **Check for updates** shows the installed and published versions, including betas. Startup checks are off by default. Checks use downloads/version.json on raw.githubusercontent.com, then api.github.com if needed. No log or session code is sent.
- **Download** fetches the portable EXE from raw.githubusercontent.com from the matching branch or release tag. The app checks SHA-256 against the manifest or release notes. Both come from the same repository. This detects corruption but is not a publisher signature.
- **Install** is available outside hunts after leaving the session. Use a writable local folder. The app keeps the previous EXE alongside the new one with a versioned .bak suffix. Select Restart after verification or reopen manually. From 0.11, close and reopen manually once. No elevation. If interrupted during replacement, restore the backup by renaming it to the original filename.
- **Settings → General** previews the overlay without Warframe. Each Eidolon replaces the previous one. Water, limb breaks and capshot stay visible together with the run number and optional dawn timer. Reconnection stays in the main window.
- **Settings → Privacy & Security** lists the local log path, active connection, data sharing, app version and source link. The reader requires a local fixed drive and rejects reparse points on the Warframe folder and EE.log.
- On network failure, retries back off from 0.5 to 8 seconds. Clients request the full available window after a disconnect. The host must still have the data.
- Display preferences use HKCU\\Software\\EidoAnalyser. Diagnostics retain eight connection events in memory only. No account, admin rights, injection or input automation. The relay sees connection metadata and numeric records. Keep the session code private.

Unofficial tool. No endorsement or guarantee against sanctions.

## Build

Linux x86-64, GCC, GNU ld with i386pep, Python 3, Node 24 for relay tests only.

```sh
make test build
python3 windows/package.py
```

For identical bytes use the same toolchain (Debian x86-64, GCC 14.2.0-19, GNU ld 2.44, Python 3.12.16). CI compares two builds on its own runner.

Run `node site/server.mjs` for the standalone viewer at http://127.0.0.1:3097/live.
Sharing requires the matching relay at the HTTPS host in `windows/net.h`.

## Timing

Integer milliseconds. Limb offset 17186. Capshot uses 48099 ms, matching the website. Negative splits are preserved.

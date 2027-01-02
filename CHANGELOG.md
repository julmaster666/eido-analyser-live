# Changelog

## 0.17.1

### A new look for Cetus
- Smoother text, icons, controls and scenery when shrinking the window.
- Home now shows a larger countdown and the website’s sunrise, moonlit lake and walking Eidolon. The animation pauses during hunts and when Home is hidden or minimized.
- Session controls stay together beneath the timer. Compact mode remains available.
- Refined typography, Windows icons, button states and sidebar selection. Settings use lighter separators and aligned switches.
- All eleven themes and both languages remain available. No changes to the in-game overlay or hunt timings.

## 0.17

### A roomier Home screen
- Larger Create Session and Join buttons, a wider Cetus countdown and a centered day/night marker.
- Switching tabs keeps the window size, position and zoom unchanged. Compact mode remains available.
- Sharper text and controls when resizing, with less flicker and no white button edges at fractional zoom levels.

### Easier navigation
- Open Privacy, switch languages and preview all eleven themes from the sidebar. Home and Statistics stay accessible while you preview a theme.
- Read recent release notes in English or French inside the app. Settings now include clearer descriptions and aligned switches.
- Your unfinished join code stays in memory while you navigate. Cancel clears it.

### Before the hunt
- Open Statistics before the first run, even in Compact mode. Check the EE.log path there and see timings appear as the hunt starts.
- Existing overlay settings, custom colors and themes carry over from v0.16.0. In-game timing and PNG dimensions are unchanged.

## 0.16

**Interface redesign · Same in-game overlay**

- Resize the window from the bottom-right corner or switch to Compact mode. Hover over controls for tips in English or French.
- Check EE.log status at a glance and see connection progress in the app. Short messages replace pop-up errors.
- Preview themes on hover before choosing one. Play a simulated timing sequence in Settings without affecting a live hunt.
- Compare runs with a consistency graph, podium markers, highlighted best splits and distinct Eidolon silhouettes. Tricaps and Teralyst-only runs are ranked separately by night type.
- Expand runs smoothly or copy the full recap as an image to paste into Discord. No automatic uploads.
- The update keeps your language, theme, overlay position, size, opacity, lock and custom colors.

- Choose from 11 themes in the new dropdown. Midnight, Amethyst, Sakura, Arctic, Crimson and OLED join the original palettes, with a refreshed black-and-gold Orokin.
- Your theme is saved locally and carries over to the night PNG. Custom overlay colors stay separate.
- A new crescent and Eidolon icon, subtle gradients, rounded cards, button icons and short menu transitions refresh the dashboard.
- The sun or moon moves along the Cetus progress bar. Session codes have a dedicated frame and copy icon.

## 0.15.2

- Pick overlay colors directly from a spectrum or grayscale strip. Live preview, hex input and saved preferences are preserved.
- Click the orange update notice to open Settings. Choose **Update now** once to download, verify and restart automatically.
- Track downloaded bytes and percentage when the total size is available.
- After startup, the updater removes its own temporary backup where Windows allows it. Existing backups stay untouched.
- French night exports now include localized limb labels, kill results and a French default filename.

## 0.15.1

- A red **KILL** appears next to the run number when an Eidolon dies. Captures stay silent.
- Shared hunts show a small sync dot. Green means a recent relay reply, amber means connecting or delayed, red means the host is offline. No extra polling.
- A gold star marks the fastest completed tricap, or the fastest Teralyst-only run if there are no completed tricaps. Ties go to the first run.
- Night PNGs include the local export date and time, capture and kill totals, and the best run. All runs stay expanded.
- The orange update notice now appears whenever a newer version is detected. Installation still requires confirmation.

## 0.15

- Choose overlay colors in Settings with RGB sliders or hex codes. Preview changes instantly and keep them between sessions.
- Expand runs in the night summary to compare individual Eidolon timings. Scroll through the night without switching pages.
- Export all runs in the current night summary as one PNG, including collapsed runs. No player names or session codes.
- Kept the Cetus countdown and progress bar, removed the percentage.
- Thanks to Ban for beta testing.

## 0.14.1

- Fixed white blocks obscuring switch labels in Settings.
- A small download arrow appears in the title bar when a newer build is available. No pop-ups or automatic installation.
- New installs check on startup. Existing preferences are preserved. Enable **Settings → On startup** if needed.
- Open the project directly from the GitHub button on the home screen. Added Rainbow to the credits.

## 0.14

- Manage overlay, backups and updates on one settings page with animated switches.
- See clipboard confirmation and the percentage of the current Cetus phase.
- Hosts can replace or revoke a code without clearing the current hunt.
- Clients can see a measured round trip through the relay to a compatible host.
- Fewer idle timer wakeups while waiting for EE.log.

## 0.13.1

- Update checks and downloads now follow the repository ID, even when the GitHub username changes.
- The GitHub source button now resolves the current repository address.
- Timings, overlay settings and local history are unchanged.

**Upgrading from 0.13.0 or earlier?** Close Eido Analyser and replace your executable with the Windows x64 ZIP from [Rinybow/eido-analyser-live](https://github.com/Rinybow/eido-analyser-live). Older builds still check the former account address. Use the direct download for this upgrade.

## 0.13

- Browse up to 200 recent local CSV backups in Settings → Options → History. Compare best and average times separately for tricaps and Teralyst-only runs.
- New backups include Last Limb and Shrine. Older files still open with missing fields left blank.
- Faster live updates on compatible relays, with automatic fallback for older hosts and relays.
- EE.log changes can wake the reader between periodic checks. Live timings and the overlay layout are unchanged.
- Choose Update now after checking the version. The app verifies the download, saves a backup and offers a restart.

## 0.12

- Locked overlays ignore mouse input. Unlock before moving or resetting the overlay.
- Teralyst-only captures now have separate counts, best times and averages. They no longer count as incomplete tricaps.
- Empty trips through the gates no longer add runs. Missing extraction times stay blank. CSV backups handle multiple runs received together.
- The updater checks the installed file, preserves existing backups and offers a Restart button after installation.

## 0.11

- Last Limb and Shrine now share one overlay row. Switch either off in General. Water and Capshot share the other row.
- See active connections including the host before hunts and in the main window. Update all clients for accurate counts.
- Adjust overlay size from 80% to 140% in General. Your choice is saved.
- Solo stays automatic. A single tricap counts in the summary even if you start mid-night.

## 0.10.1

- See connection status and the Cetus countdown at your saved overlay position before each hunt.
- Hide the standby line in Settings → General → Before hunt. In-hunt timings are unchanged.

## 0.10

- Drag a sample overlay on your desktop before launching Warframe.
- Capshot timings now match the website automatically.
- Choose a local folder for optional CSV backups of solo and host runs.
- Clearer French settings. The disclaimer stays in Privacy & Security.
- Removed the host upload shortcut. Live sharing still works.
- Update checks have a fallback and show error codes when the connection fails.

## 0.9

- Hosts can open the website import form with **Upload run**. Choose the log and confirm publication on the website.
- No upload prompts at the gates. The same squad code stays active between tricaps.
- Nothing new on the overlay. Live timing sharing stays separate from publishing a run.

## 0.8

- Solo tracking starts automatically. The overlay appears during hunts and hides after extraction.
- One click creates a session. Share one code with up to three teammates.
- Leaving a shared session returns you to solo tracking.

## 0.7

- Water, limb breaks and capshot now appear together for the current Eidolon.
- Preview the overlay in Settings before launching Warframe.
- See the log path, connection and shared data under **Privacy & Security**.

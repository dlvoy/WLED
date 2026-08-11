# ClapControl usermod

Detects a burst of *N* claps and dispatches a configurable action: toggle power,
apply a preset (or playlist — presets and playlists both go through
`applyPreset()`), turn on, or turn off. Reads audio data published by the
`audioreactive` usermod; does not touch or fork audioreactive itself.

Built for a specific device (GLEDOPTO GL-C-310WL, PDM mic, no serial console —
see the `lamp` PlatformIO environment in `platformio_override.ini`), but nothing
here is hardware-specific beyond the `audioreactive` I2S mic configuration.

## Installation

Add `audioreactive clap_control` to `custom_usermods` in your PlatformIO
environment (order doesn't matter; `library.json` declares the dependency).
Configure `audioreactive` for your microphone as usual, **with AGC turned off**
(`soundAgc = 0` / `SR_AGC=0`) — with AGC on, the gain drops after the first
clap, so claps #2 and #3 in a burst arrive smaller than the first and
amplitude-threshold detection becomes unreliable.

## Setup

1. Flash and enable **ClapControl** on the Usermod Settings page.
2. Watch `Clap audio` on the Info page (or `/json/info`) — it must read `ok`.
   If it says "no data / AudioReactive disabled", fix that first; nothing else
   will work.
3. Open the **calibration wizard** at `http://<device-ip>/clap` (also linked
   from the Usermod Settings page) and work through its four steps — it
   measures your room's ambient noise, your clap level, and your slowest and
   fastest inter-clap timing, then derives `thrFactor`, `thrOffset`,
   `refractory`, `maxGap`, `windowMax`, `cooldown`, `useSpectral` and
   `brightPct` from those measurements instead of asking you to guess them.
   Nothing is written to the device until you press Save on the results step.
   See "Calibration wizard" below for what each step does.
4. Create your target presets (e.g. an "off-look" preset at brightness 1 with
   all pixels black, and your normal-use preset) and enter their preset IDs
   into `preset2` / `preset3` / `preset4` for the clap counts you want to use,
   on the Usermod Settings page — the wizard doesn't touch action mapping.
5. Test the action path without making noise:
   `curl -X POST -d "{\"ClapControl\":{\"sim\":3}}" http://<device-ip>/json/state`
   fires the 3-clap action immediately, bypassing detection — useful for
   confirming a preset ID is right. The wizard's results step also has a
   live test widget with the same "fire for real" option, plus a running
   level meter and a hit/miss view of clap timing against the saved config.

## Calibration wizard (`/clap`)

A guided 4-step page, served directly by the usermod (no filesystem upload,
no build-pipeline involvement — see `clap_page.h`):

1. **Background noise** — Start, stay quiet (or let the room be as it
   normally is) for at least 5 seconds, Stop. Measures the ambient level
   distribution (a live histogram) that the dynamic threshold has to clear.
2. **Clap level** — Start, clap normally 5–8 times with pauses, Stop. This
   step deliberately does **not** try to detect and count individual claps —
   a clap's audible decay (plus room reverb) routinely outlasts any onset
   debounce, so an early version of this step mis-measured 4 real claps as
   ~26 events. Instead it just watches the level continuously: a dot lights
   up red when the level is close to the loudest sample seen so far, gray
   otherwise, alongside a scrolling level graph. After Stop, the device's
   loudest sample and its typical background-while-clapping level (the
   session's median — claps are a small minority of total samples) derive a
   trigger level, shown as a mark on a loudness bar and a line on the graph;
   clapping should keep lighting the dot using that real trigger, so you can
   sanity-check it immediately, before moving on.
3. **Slow claps** — Start, wait out a 3-second countdown (mic input is
   ignored during it, so the click of pressing Start or fumbling to get
   ready doesn't register), then clap a 3-clap burst as slowly as you'd ever
   want counted as one burst, repeat ~3 times, Stop. A three-hand indicator
   fills as claps are detected in the current burst; the widest gap seen
   across all bursts becomes the basis for `maxGap`/`windowMax`. Onset
   detection in this step (and step 4) uses a threshold computed once from
   step 1's already-settled noise measurement — not a live floor that
   hasn't had time to converge in a short timing step.
4. **Fast claps** — same, including the 3-second countdown, but as fast as
   you can clap. The narrowest gap seen becomes the basis for `refractory`.

Pressing Start on any step always resets that step's counters, even when
redoing it without navigating away.

The results step shows suggested values next to the current ones (each
editable before saving) and flags the one case the wizard can't fix for you:
if your loudest ambient noise sample and your loudest clap are too close
together, no threshold will reliably tell them apart — increase `SR_GAIN`,
move the mic, or clap harder. `useSpectral`/`brightPct` are carried over
unchanged rather than guessed — step 2 no longer captures the per-clap
spectral data the old estimate needed — but stay hand-editable there.

While any wizard step is active, real dispatch is suppressed (the device
records what *would* have fired but doesn't toggle power or apply presets),
so you can calibrate and test repeatedly without side effects. If the wizard
tab is closed or loses connectivity, the device falls back to normal
detection automatically after 2 minutes rather than staying suppressed
indefinitely — there's no serial console here to notice if it didn't.

## Why presets, not power toggle, by default

The shipped defaults (`act2`/`act3` = "Apply preset", `act4` = "None") map claps
to presets rather than `ACT_TOGGLE`. On hardware with a relay that cuts power to
the LED output on full off (as the target device does), every off→on cycle
clicks the relay and re-initializes the strip — audible, with a brief delay
before pixels respond, and it's wear on the relay if toggled several times a
day. An "off-look" preset (brightness 1, all black) looks off without ever
tripping the relay. `ACT_TOGGLE`/`ACT_ON`/`ACT_OFF` are still available in the
action dropdowns if your hardware doesn't have this concern.

## Config reference

| key | default | meaning |
|---|---|---|
| `enabled` | false | master switch |
| `thrFactor` | 3.5 | dynamic threshold = `noiseFloor * thrFactor + thrOffset` |
| `thrOffset` | 20 | absolute floor added on top |
| `refractory` | 120 ms | minimum spacing between raw-level onsets (debounce) |
| `maxGap` | 700 ms | silence gap that ends/settles a burst |
| `windowMax` | 2500 ms | hard cap on total burst duration |
| `cooldown` | 1500 ms | audio ignored for this long after a dispatch, to avoid the room's acoustic tail starting a phantom burst |
| `useSpectral` | false | require a high-frequency-energy majority (see `brightPct`) in addition to the amplitude threshold |
| `brightPct` | 35 | % of (low+high band) energy that must be in the high bands for the spectral gate to pass |
| `fireOnSettle` | true | wait for `maxGap` of silence before dispatching on the final count (supports mapping 2/3/4 claps to different actions); if false, dispatch the instant a mapped count is reached (lower latency, but only the first count reached in a burst can ever fire) |
| `act2` / `act3` / `act4` | preset / preset / none | action for a 2-, 3-, 4-clap burst: none / toggle power / apply preset / turn on / turn off |
| `preset2` / `preset3` / `preset4` | 0 | preset ID used when the corresponding action is "apply preset" (0 = none configured) |

## Telemetry (`/json/info`, no serial console needed)

- `Clap audio` — `ok` / `disabled` / `no data / AudioReactive disabled`
- `Clap level` — peak-held raw level (decays over ~2s so a slow poll still
  catches clap peaks) and the current dynamic threshold
- `Clap floor` — the tracked ambient noise floor
- `Clap count` — claps counted in the burst currently in progress
- `Clap last` — clap count and time since the last dispatch
- `Clap total` — lifetime dispatch counter, useful for spotting false
  positives (e.g. left running overnight)

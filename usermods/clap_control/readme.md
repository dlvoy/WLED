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
3. Watch `Clap level` (`peakHold / threshold`) while clapping and while
   talking/typing normally, for a minute or two of ambient noise. Set
   `thrFactor` / `thrOffset` so claps clear the threshold and background noise
   doesn't.
4. Create your target presets (e.g. an "off-look" preset at brightness 1 with
   all pixels black, and your normal-use preset) and enter their preset IDs
   into `preset2` / `preset3` / `preset4` for the clap counts you want to use.
5. Test the action path without making noise:
   `curl -X POST -d "{\"ClapControl\":{\"sim\":3}}" http://<device-ip>/json/state`
   fires the 3-clap action immediately, bypassing detection — useful for
   confirming a preset ID is right before you tune the audio side.
6. Only once amplitude detection is reliable, consider enabling `useSpectral`
   (a high-frequency-energy gate that further rejects bass-heavy false
   positives) and tune `brightPct` from its default of 35.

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

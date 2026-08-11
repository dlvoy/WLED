# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Read AGENTS.md first

This repo has a detailed `AGENTS.md` covering WLED build commands, C++ style, usermod
patterns, and CI/CD. **Read it before making changes** — this file only adds context
specific to the active work in this checkout: the `clap_control` usermod. It does not
repeat anything already in `AGENTS.md`.

## Current work: `clap_control` usermod

This checkout (branch `clap-lamp`) is building a new usermod, `usermods/clap_control/`,
that detects a burst of *N* claps (via the `audioreactive` usermod's published audio
data) and dispatches a configurable action (toggle power / apply preset / apply
playlist). It targets one specific physical device, not general distribution.

The full design — algorithm, config schema, milestones, and rationale — lives outside
this repo at:

```
c:\DEVEL\Electronics\projects\clap-control-project\01-clap-usermod-implementation-plan.md
```

Read that plan before implementing any part of the detection/dispatch logic. Key
points from it, condensed:

- **`audioreactive` stays untouched.** `clap_control` only reads its published
  `um_data_t` block (via `UsermodManager::getUMData(&um_data, USERMOD_ID_AUDIOREACTIVE)`);
  it never forks or edits audioreactive code, so upstream WLED merges stay clean.
- **`um_data->u_data[]` layout is a verified-but-internal contract**, not a stable API —
  re-check it against `usermods/audioreactive/audio_reactive.cpp` (`u_data[...]`
  assignments, ~line 1359) after any WLED/audioreactive upgrade. Current layout:
  `[0] volumeSmth (float)`, `[1] volumeRaw (uint16)`, `[2] fftResult[16] (byte[])`,
  `[3] samplePeak (uint8)`, `[4] FFT_MajorPeak (float)`, `[5] my_magnitude (float)`,
  `[6] maxVol (uint8, effect-owned)`, `[7] binNum (uint8, effect-owned)`. Don't rely on
  indices 6/7 — running effects can rewrite them.
- **No serial console on the target device** (GLEDOPTO GL-C-310WL, no USB port) —
  `Serial.println`/`WLED_DEBUG` are useless for this usermod. All telemetry must go
  through `addToJsonInfo()` (readable via `curl http://192.168.5.25/json/info`) and a
  synthetic `sim` trigger via `readFromJsonState()` for testing dispatch without
  clapping.
- **Design is fire-on-settle**, not fire-on-count: the state machine waits for a
  silence gap (`maxGap`) before dispatching on the final clap count, so different
  counts (2/3/4 claps) can map to different actions. This is a deliberate latency
  tradeoff (~700 ms) — don't "optimize" it into fire-on-count without checking the plan.
- The device's relay (GPIO18, inverted) power-cycles the strip on every off→on toggle.
  Clap-to-power actions should generally target preset pairs (e.g. a near-black
  "off-look" preset) rather than `toggleOnOff()`, to avoid excessive relay cycling —
  see plan §5 "Relay interaction".
- This device also runs Claude Code session-lifecycle hooks that drive a status lamp.
  Per the plan, **hooks always win** over clap state — clap actions are a convenience
  for when no session is running, not a persistent override. Don't build a
  clap-overrides-hooks precedence without being asked.

### Current implementation status

`usermods/clap_control/clap_control.cpp` implements the full detection/dispatch pipeline
described above (noise-floor tracking, onset detection, burst state machine, dispatch —
milestones M0–M5 in the plan's §9 table are done). `usermods/clap_control/library.json`
declares the `audioreactive` dependency and is in place.

On top of detection, the usermod also serves a guided calibration wizard at
`GET /clap` (registered at runtime via WLED's global `server` object in `setup()`,
page HTML/CSS/JS embedded in `usermods/clap_control/clap_page.h` — no core WLED files
touched, no build-pipeline involvement). The wizard walks through four measurement
steps (background noise, clap level, slow-clap timing, fast-clap timing), then derives
`thrFactor`/`thrOffset`/`refractory`/`maxGap`/`windowMax`/`cooldown`/`brightPct`/
`useSpectral` from those measurements — instead of requiring them to be hand-tuned via
`/settings/um` and a poll loop against `/json/info` — and finishes with a live
"hit/miss" test widget against the saved values. Telemetry for the wizard is served by
two additional usermod-owned
routes, `GET /clap/d` (5 Hz poll) and `GET /clap/c` (commands/save) — deliberately kept
off WLED's shared JSON document (`pDoc`), which is protected by a 250 ms mutex shared
with every `/json` request and websocket broadcast. `readme.md` in the usermod
directory documents the wizard's steps and the full config reference in detail.

The `minGap` config key that appeared in early plan drafts was removed — `refractory`
already enforces onset spacing, and it was never read anywhere in `loop()`.

### Build environment for this device

A custom PlatformIO env `lamp` (in `platformio_override.ini`, gitignored — not part of
upstream WLED) targets this hardware:

```ini
[env:lamp]
extends = env:esp32dev
custom_usermods = audioreactive clap_control
build_flags = ... -D SR_DMTYPE=5 -D I2S_SDPIN=32 -D I2S_WSPIN=15 -D SR_SQUELCH=4 -D SR_GAIN=60 -D SR_AGC=0
```

Build/flash this target with:

```bash
pio run -e lamp                 # compile
pio run -e lamp -t upload       # OTA upload (device has no USB — OTA only)
```

`SR_AGC=0` (AGC off) is intentional and load-bearing for this usermod — see plan §3.
Do not "fix" it to re-enable AGC; that breaks amplitude-threshold clap detection by
making each subsequent clap register smaller than the first.

As with any usermod change, run `npm ci && npm run build` before `pio run` (per
`AGENTS.md`), and validate with `pio run -e lamp` — there are no C++ unit tests for
usermod logic, so compilation plus the JSON `sim` trigger (§7 of the plan) is the
validation path.

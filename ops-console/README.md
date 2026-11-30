# Ops Console

A "movie command center" screensaver for Windows. Each monitor runs its own console of animated panels in a blue, green, amber or red theme. Every value, map target and log line is randomly generated and means nothing.

![Ops Console lab screen](../screenshots/ops-console-lab.png)

## What it does

- Every 25 to 40 seconds each monitor closes its panels and opens a new arrangement: 10 landscape layouts (randomly mirrored) and 4 portrait layouts for monitors turned on end. Panels avoid landing where they were last time.
- The header and the scrolling ticker switch between top and bottom, and the whole display slowly drifts a few pixels, so nothing stays in one spot.
- 21 panel types in three groups:
  - **Operations:** globe that zooms to random targets, city pursuit map, radar, system log, node status grid, task progress bars, throughput bars
  - **Lab:** brain scans, particle cluster cloud, DNA helix, vital signs (ECG, pleth, respiration), fingerprint match, data table, spectrum waterfall
  - **Engineering:** accelerator ring with collisions, network graph, gauges, calibration sliders, trend chart, waveforms, memory dump
- Monitors are detected automatically:
  - 1 monitor: cycles through all 21 panel types.
  - 2 monitors: the main monitor gets Operations plus half of Engineering; the second gets Lab plus the other half.
  - 3 monitors: one group per monitor. A fourth or later monitor reuses a group.
  - The header title follows the main panel on each screen.

![Engineering screen](../screenshots/ops-console-engineering.png)

![A regular monitor next to one turned on end](../screenshots/ops-console-portrait.png)

## Settings

In the Screen Saver Settings dialog, choose **Ops Console** and click **Settings...**

- **Color theme:** Blue (classic), Green (terminal), Amber (vintage), Red (alert)
- **Animation speed:** Slow, Normal, Fast (also changes how often layouts change)
- **Show on all monitors:** when unchecked, only the main monitor runs (with all 21 panel types) and the others go black

Settings are stored in `HKEY_CURRENT_USER\Software\OpsConsoleScreensaver`.

## Source files

| File | Contents |
|---|---|
| `opsconsole.c` | Windows glue: monitor detection, window, settings dialog, entry point |
| `layout.h` | layout templates, panel assignment, transitions, header, ticker, rendering |
| `mods_ops.h` | Operations panels |
| `mods_bio.h` | Lab panels |
| `mods_eng.h` | Engineering panels |
| `common.h` | colours, drawing helpers, panel table, shared state |
| `coast.h` | rough hand-made world coastline outlines for the globe |
| `resource.h`, `opsconsole.rc`, `opsconsole.manifest` | settings dialog, screensaver name, version info, DPI awareness |

Build instructions are in the [main README](../README.md#building-from-source).

# Ops Console

A "movie command center" screensaver for Windows. Each monitor runs its own console of animated panels in a blue, green, amber or red theme. Every value, map target and log line is randomly generated and means nothing.

![Ops Console lab screen](../screenshots/ops-console-lab.png)

## What it does

- Every 25 to 40 seconds each monitor closes its panels and opens a new arrangement: 10 landscape layouts (randomly mirrored) and 4 portrait layouts for monitors turned on end. Panels avoid landing where they were last time.
- The header and the scrolling ticker switch between top and bottom, and the whole display slowly drifts a few pixels, so nothing stays in one spot.
- 36 panel types in three groups:
  - **Operations (14):** globe that zooms to random targets, city pursuit map, radar, system log, node status grid, task progress bars, throughput bars, phone call trace (digits lock in while cell towers narrow the search; numbers use the 555-01xx range reserved for fiction), thermal floor plan with heat signatures moving room to room, orbital ground track map with a GO / NO-GO poll, Doppler weather radar with a rotating storm cell, 6502 machine-code trace that follows the program through jumps and subroutine calls with a register readout, JavaScript source scrolling past with line numbers and a minimap, COBOL batch job with its job log and record counters
  - **Lab (9):** particle cluster cloud, DNA helix, vital signs (ECG, pleth, respiration), fingerprint match, data table, spectrum waterfall, rotating molecule that refolds, Fortran 77 card deck read in one card at a time with a column ruler and fixed-form column guides, Lisp listener that types expressions and prints the results
  - **Engineering (13):** accelerator ring with collisions, network graph, gauges, calibration sliders, trend chart, waveforms, memory dump, access-code cracker, passive sonar waterfall with contacts, damage-control schematic of a vessel, four-channel seismograph with P and S wave picks, Pascal editor that types out a program and then compiles it, C patch review that steps through diff hunks
- The source code on the code panels was written for this project; the 6502 listing is assembled when the screensaver starts, so its addresses and opcode bytes are correct.
- Monitors are detected automatically. Each panel type belongs to one monitor only, so the same panel never shows on two screens at once:
  - 1 monitor: cycles through all 36 panel types.
  - 2 monitors: the main monitor gets Operations plus half of Engineering; the second gets Lab plus the other half.
  - 3 monitors: one group per monitor.
  - 4 or more monitors: the 36 panel types are split evenly across the monitors. With 7 or more, a monitor can have fewer panel types than a layout has slots, so a slot may show "AWAITING SIGNAL".
  - The header title follows the main panel on each screen.

![Engineering screen](../screenshots/ops-console-engineering.png)

![A regular monitor next to one turned on end](../screenshots/ops-console-portrait.png)

## Settings

In the Screen Saver Settings dialog, choose **Ops Console** and click **Settings...**

- **Color theme:** Blue (classic), Green (terminal), Amber (vintage), Red (alert)
- **Animation speed:** Slow, Normal, Fast (also changes how often layouts change)
- **Show on all monitors:** when unchecked, only the main monitor runs (with all 36 panel types) and the others go black

Settings are stored in `HKEY_CURRENT_USER\Software\OpsConsoleScreensaver`.

## Source files

| File | Contents |
|---|---|
| `opsconsole.c` | Windows glue: monitor detection, window, settings dialog, entry point |
| `layout.h` | layout templates, panel assignment, transitions, header, ticker, rendering |
| `mods_ops.h` | Operations panels |
| `mods_bio.h` | Lab panels |
| `mods_eng.h` | Engineering panels |
| `mods_code.h` | the seven code panels (6502, JavaScript, COBOL, Fortran, Lisp, Pascal, C diff) and their syntax colouring |
| `common.h` | colours, drawing helpers, panel table, shared state |
| `coast.h` | rough hand-made world coastline outlines for the globe |
| `resource.h`, `opsconsole.rc`, `opsconsole.manifest` | settings dialog, screensaver name, version info, DPI awareness |

QTerm Workstation (`../qterm`) compiles these same panel files with its own software renderer and terminal-style frames, so a panel added here shows up in QTerm too.

Build instructions are in the [main README](../README.md#building-from-source).

# QTerm Workstation

The Ops Console panels as a 1980s monochrome terminal would have shown them: green, amber or white phosphor on black, the IBM 8x8 character set, double-line text-mode boxes, and a low-resolution "Hercules" picture with tall pixels, a soft glow around every letter and line, a short phosphor afterglow and optional scan lines. Every number, map target and log line is randomly generated.

![QTerm in green phosphor](../screenshots/qterm-green.png)

## What it does

- Each monitor is drawn into its own low-resolution frame buffer of about 360 lines (on a 1080p monitor, 960 x 360 pixels shown as 2 x 3 screen pixels, the same tall shape as a Hercules card's 720 x 348 on a 4:3 tube). Graphics are reduced to the few brightness levels a monochrome adapter had (off, dim, normal, bright); darker shades are ordered-dithered, the way Hercules software faked grey.
- The picture is then turned into phosphor light: lit pixels fade out over a few hundredths of a second instead of switching off at once, a blurred copy is added back as a halo, and the result is coloured green (P1), amber (P3) or white (P4) and scaled up with optional dark gaps between scan lines.
- All 36 Ops Console panel types: the globe, city pursuit map, call trace, thermal floor plan, orbital ground track, storm radar, molecule model, code scrolling past in 6502 assembly, JavaScript, COBOL, Fortran, Lisp, Pascal and C, DNA helix, vital signs, fingerprint match, accelerator ring, code cracker, sonar, damage control, seismograph, network graph, gauges, charts, logs and more. The panel code is shared with Ops Console, so new Ops Console panels appear here too.
- Panels sit in double-line boxes with the title set into the top line; the biggest panel's title is shown in reverse video, like the selected item in an old BIOS setup screen. The header box carries the station name in double-size letters and the clock; the ticker runs one line of traffic under a double rule.
- Every 25 to 40 seconds the panels close, a shell prompt types `qmon -reconfigure`, and a new arrangement is drawn in, each box "typed" top line first. The whole picture drifts by a few pixels, so nothing stays in one place.
- Monitors are detected automatically. Every panel type belongs to one monitor only, so no panel appears on two screens:
  - 1 monitor: all panels.
  - 2 monitors: Operations plus half of Engineering on the main monitor; Lab plus the other half on the second.
  - 3 monitors: Operations, Lab, Engineering.
  - 4 or more: the panel list is divided evenly between the monitors.

![Three monitors in green, amber and white](../screenshots/qterm-3-monitors.png)

![QTerm in amber phosphor](../screenshots/qterm-amber.png)

## Settings

In the Screen Saver Settings dialog, choose **QTerm Workstation** and click **Settings...**

- **Phosphor:** Green (P1), Amber (P3), White (P4), Alternate green / amber by monitor, Random each time
- **Brightness:** Full, 75%, 50%
- **Animation speed:** Slow, Normal, Fast (also changes how often layouts change)
- **Phosphor glow around letters and lines:** on or off
- **CRT scanlines:** on or off
- **Dim the screen between 10 PM and 6 AM:** cuts the brightness by about half overnight (local time)
- **Show on all monitors:** when unchecked, only the main monitor runs (with all panels) and the others go black

Settings are stored in `HKEY_CURRENT_USER\Software\QTermScreensaver`.

## How it is built

QTerm compiles the Ops Console source (`../ops-console/common.h`, `mods_*.h`, `layout.h`) unchanged, except that `layout.h` leaves out its frames, header and ticker when `QRETRO` is defined.

| File | Contents |
|---|---|
| `qterm.c` | Windows glue: monitor detection, settings dialog, entry point; one frame buffer and phosphor per monitor |
| `softgdi.h` | software versions of the GDI calls the panels make (lines, polygons, ellipses, fills, text, StretchDIBits, clipping), drawing into the low-resolution buffer; the `#define`s at the end redirect the panel code to them |
| `phosphor.h` | afterglow, glow, phosphor colours, brightness and scan lines |
| `qchrome.h` | the monochrome theme and the terminal-style panel boxes, header, ticker and reconfigure prompt |
| `font8x8.h` | IBM PC-style 8x8 character set (public domain, from [dhepper/font8x8](https://github.com/dhepper/font8x8)) |
| `qresource.h`, `qterm.rc`, `qterm.manifest` | settings dialog, screensaver name, version info, DPI awareness |

Build instructions are in the [main README](../README.md#building-from-source).

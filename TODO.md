# esp32mac roadmap

Proposed work in priority order. See [Development](README.md#development) for the current project.

1. **Trace the Classic’s ROM disk startup.** Done (2026-12-20, host):
   added ADB Keyboard Register 2 (`reg2_hi` in `adb.c`) and tied VIA1 PA3
   low on `MAC_MODEL_CLASSIC` (`via.c`) so the Classic ROM identifies
   `BoxFlag = $0B` (`0x43f776..0x43f784`) and runs the `.EDisk` check
   (`0x43f8e6`, exact 16-byte `KeyMap` match for `Cmd–Option–X–O`).
   Verified in `mac_host` booting the Classic's built-in System 6.0.3
   `Boot Disk` ROM disk cleanly to Finder. Left: confirm with a physical
   keyboard on the board.

2. **Establish a System 6 baseline.** Host ROM & Classic System 6.0.3
   baseline done (2026-12-20, `mac_host`, 4096 KB RAM): verified Macintosh
   Plus ROM v3 (`$4D1F8172`), Macintosh SE (`$B2E362A8`), and Macintosh
   Classic (`$A49F9914`) booting its built-in System 6.0.3 `Boot Disk` to
   Finder (3806 KB free, 32 KB system heap free, unit table entries
   3–8/41/51/52/63). Left: boot a standalone System 6 floppy on Plus/SE
   (no System 6 floppy image locally) and repeat on supported boards.

3. **Measure disk I/O stalls in Finder.** Profile a large file copy through
   `components/macintosh/sony.c` while tracking missed frames and audio
   continuity. Verify the saved file bytes after remounting before evaluating
   changes to disk buffering.

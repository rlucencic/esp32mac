<h1 align="center">esp32mac</h1>

<p align="center">
  <b>A Macintosh Plus, SE or Classic on a 7-inch ESP32-S3 touch-screen board or an M5Stack Tab5.</b><br>
  68000, up to 4 MB, classic Mac OS, disk images of any size, Bluetooth keyboard and mouse, the touch screen as a touchpad.
</p>

<p align="center">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-N16R8-e7352c">
  <img alt="ESP32-P4" src="https://img.shields.io/badge/ESP32--P4-M5Stack%20Tab5-e7352c">
  <img alt="ESP-IDF" src="https://img.shields.io/badge/ESP--IDF-v5.5-blue">
  <img alt="LVGL" src="https://img.shields.io/badge/LVGL-9.4-5e48e8">
  <img alt="68000" src="https://img.shields.io/badge/CPU-Musashi%2068000-555">
  <img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <b>Work in progress:</b> not everything has been tested, and games and demos may or may not
  work satisfactorily.
</p>

<p align="center">
  <img alt="System 7.5.5 on the Macintosh HD disk image" src="docs/images/desktop.png" width="49%">
  <img alt="Speedometer 3.23's Performance Test: CPU 1.28, graphics 1.09, disk 31.9, math 1.19 times a Mac Classic" src="docs/images/speedometer-test.png" width="49%">
  <br>
  <img alt="Speedometer 3.23's Benchmark Mix: average 1.298 times a Mac Classic" src="docs/images/speedometer-mix.png" width="49%">
  <img alt="Speedometer 3.23's System Comparison: this machine against a Macintosh LC III" src="docs/images/speedometer-compare.png" width="49%">
  <br>
  <sub>System 7.5.5 on a 500 MB disk image, and Speedometer 3.23 (unpacked from its <code>.sit</code> by the web page) rating the emulated Plus against a Mac Classic: Performance Test, Benchmark Mix, and the comparison with a Macintosh LC III (the disk image on the SD card beats it). Screenshots from the board.</sub>
</p>

esp32mac turns the Makerfabs MaTouch ESP32-S3 Parallel TFT with Touch 7", or an
M5Stack Tab5, into a compact black-and-white Macintosh. The 512×342 screen fills the
panel's height, a Bluetooth keyboard and mouse (or your finger on the screen,
as a touchpad) work the Mac, and disk images on the microSD card go into three drives:
floppies and hard disks alike. A setup screen on the touch panel, and a web
page on your network, handle everything else.

It's the sibling of [esp32ste](https://github.com/rlucencic/esp32ste) (Atari
STE), [esp32mac2](https://github.com/rlucencic/esp32mac2) (Macintosh LC and
II, Tab5 only), [esp32mac3](https://github.com/rlucencic/esp32mac3)
(Macintosh LC II and LC III, Tab5 only),
[esp32oric](https://github.com/rlucencic/esp32oric) (Oric Atmos and Oric-1),
[esp32cpc](https://github.com/rlucencic/esp32cpc) (Amstrad CPC),
[esp32pcw](https://github.com/rlucencic/esp32pcw) (Amstrad PCW 8256 and 8512),
[esp32zx](https://github.com/rlucencic/esp32zx) (ZX Spectrum),
[esp32cbm](https://github.com/rlucencic/esp32cbm) (Commodore 64 and 128),
[esp32xl](https://github.com/rlucencic/esp32xl) (Atari 800XL and 130XE),
[esp32msx](https://github.com/rlucencic/esp32msx) (MSX1 and MSX2),
[esp32gs](https://github.com/rlucencic/esp32gs) (Apple IIGS),
[esp32coco](https://github.com/rlucencic/esp32coco) (Tandy Color Computer 2
and 3),
[esp32pc](https://github.com/rlucencic/esp32pc) (IBM PC/XT and PC/AT),
[esp32ql](https://github.com/rlucencic/esp32ql) (Sinclair QL),
[esp32electron](https://github.com/rlucencic/esp32electron) (Acorn Electron) and
[esp32ami](https://github.com/rlucencic/esp32ami) (Amiga 500, 2000 and 600);
all are built on the shared runtime
[esp32emu](https://github.com/rlucencic/esp32emu).

## Features

**The machine**
- 68000 at 7.83 MHz ([Musashi](https://github.com/kstenerud/Musashi) core), full speed on the board.
  Speedometer 3.23 rates it at 1.3 times a Mac Classic: the emulated CPU
  never waits for the video and sound circuits the way the real one does
- Macintosh Plus, SE or Classic, chosen on the setup screen (from the ROMs you have)
- 1, 2 or 4 MB of RAM
- VIA with its timers, real-time clock with parameter RAM (set from the
  internet, settings kept across power-offs), the sound buffer
- Plus keyboard protocol, or ADB keyboard and mouse on the SE and Classic

**Disks**
- **Three drives** for disk images of any size: 400K/800K/1.4M floppies and
  hard disks up to 2 GB, through a fast replacement of the Mac's disk driver
- Tested with System 7.5.3 on all three models
- Raw images (`.dsk`, `.img`, `.hfv`), Disk Copy 4.2 images (`.image`), and
  partitioned hard disk and CD images (`.hda`, `.iso`, `.toast`)
- **Mac archives straight from the old download sites**: StuffIt (`.sit`,
  `.sea`, 1.5 to 5.x), Compact Pro (`.cpt`), BinHex (`.hqx`) and MacBinary
  (`.bin`) files dropped on the web page are unpacked in your browser and put
  on a disk image of their own, ready to insert (disk images inside an
  archive are used as they are)
- **New blank disks** from the setup screen or the web page (800 KB to 500 MB);
  the Mac offers to initialise them
- Disks inserted while the Mac runs appear on the desktop; ejecting one on
  the Mac frees the drive

**Around it**
- **Setup screen** before the Mac starts, and any time while it runs (hold the
  top-right corner for 2 seconds): WiFi, Bluetooth pairing, model, memory,
  disks, reset
- **Bluetooth keyboard and mouse** (BLE HID), with battery levels
- **The touch screen as a touchpad**, on both boards, for when there's no
  mouse at hand (a Bluetooth mouse is the better way): drag a finger
  anywhere to move the pointer, tap to click where it points, tap and
  touch again to drag, hold still half a second to hold the button down
  (the menus)
- **Web page** at `http://macintosh.local`: drop disk images, Mac archives or
  `.ZIP` files onto it (with a progress bar), put them into drives, eject,
  make blank disks, and watch the Mac, drives, board and Bluetooth devices
  live
- **Sound** on the board's speaker (optional, `menuconfig`)

<p align="center">
  <img src="docs/images/web.png" width="80%" alt="The web page: Mac, drives, board and Bluetooth status, the drop area for disk images and Mac archives, and the disk images on the SD card">
  <br><sub>The web page, right after a StuffIt archive was dropped on it (example data)</sub>
</p>

## Hardware

| | Makerfabs MaTouch ESP32-S3 7" | M5Stack Tab5 |
|---|---|---|
| Chip | ESP32-S3-WROOM-1-N16R8: 16 MB flash, 8 MB octal PSRAM | ESP32-P4 (RISC-V, 360 MHz): 16 MB flash, 32 MB PSRAM; an ESP32-C6 for WiFi and Bluetooth |
| Screen | 7" 1024×600 RGB, GT911 capacitive touch | 5" 1280×720 MIPI-DSI, capacitive touch, held landscape |
| Storage | microSD card (FAT32 or exFAT) | microSD card (FAT32 or exFAT) |
| Input | any BLE keyboard and mouse; the touch screen as a touchpad | any BLE keyboard and mouse, or the Tab5 Keyboard; the touch screen as a touchpad |
| Sound | a speaker on the MAX98357A output (optional, `menuconfig`) | the built-in speaker (ES8388) |

<p align="center">
  <img alt="The Mac's screen on the board's 1024×600 panel" src="docs/images/desktop-panel.png" width="80%">
  <br>
  <sub>The whole 1024×600 panel: the Mac's 512×342 screen scaled to 898×600, square pixels.</sub>
</p>

## Getting started

### 1. What you need

- [ESP-IDF](https://github.com/espressif/esp-idf) v5.5 (developed with v5.5.6)
- [esp32emu](https://github.com/rlucencic/esp32emu), checked out next to this project (`../esp32emu`)
- Macintosh ROM images, which are copyrighted and **not included**: dumps of
  your own Mac Plus (128 KB), SE (256 KB) or Classic (512 KB) ROM. Put them in
  `roms/` as `plus.rom`, `se.rom`, `classic.rom` (see [roms/README.md](roms/README.md)).
- A microSD card, FAT32, and a system disk image (System 6 or 7)

### 2. Build and flash

```sh
git clone https://github.com/rlucencic/esp32emu.git     # the shared runtime, next to it
git clone https://github.com/rlucencic/esp32mac.git && cd esp32mac
idf.py build
idf.py -p /dev/cu.usbmodem… flash      # app and the ROM images

# or for the M5Stack Tab5 (its own build folder and settings):
idf.py -B build-tab5 -DIDF_TARGET=esp32p4 -DSDKCONFIG=build-tab5/sdkconfig build
idf.py -B build-tab5 -DIDF_TARGET=esp32p4 -DSDKCONFIG=build-tab5/sdkconfig -p /dev/cu.usbmodem… flash
```

Later updates only need `idf.py -p … app-flash`. A ROM copied into the
`mac/roms` folder on the SD card is used instead of the flashed one of its
model.

### 3. First start

1. The board starts on the **setup screen**. Tap **WiFi** to join your
   network: the clock is set from the internet, and the web page becomes
   reachable.
2. Open `http://macintosh.local` and drop a system disk image onto the page,
   then choose **Insert into… → Drive 1**.
3. Tap **Bluetooth** to pair a keyboard and mouse (optional: the touch
   screen is a touchpad too).
4. Choose the **model** and **memory**, then tap **Start**.

<p align="center">
  <img src="docs/images/setup.png" width="60%" alt="Setup screen: model and memory choice, WiFi, Bluetooth, Disks and Start buttons">
</p>

## Using it

| To | Do |
|---|---|
| Get back to the setup screen | Hold the top-right corner of the screen for 2 s |
| Change the model or RAM | On the setup screen; **Restart** applies it |
| Move the pointer, click | The Bluetooth mouse, or the touch screen as a touchpad: drag a finger anywhere to move the pointer, tap to click, tap and touch again to drag, hold still for half a second to hold the button down (the menus) |
| Insert a disk | Web page: **Insert into…**, or setup screen → **Disks** → **Insert disk** |
| Eject a disk | Drag it to the Trash on the Mac (frees the drive), or **Eject** on the web page |
| Make a blank disk | Web page: **New blank disk** (choose the size), or setup screen → **New empty disk** (800 KB) |
| Copy disk images from a computer | Drop them onto the web page (ZIP files are unpacked) |
| Use a program downloaded as `.sit`, `.cpt` or `.hqx` | Drop the file onto the web page: it becomes a disk image named after it (e.g. `Speedometer_3.23.dsk`) |
| …or from the command line | `curl -T System.dsk http://macintosh.local/disks/` |

Disk images live in the `mac` folder on the SD card, shared with esp32mac2
and esp32mac3 (until 2026-11-17 `disks`, and the ROMs in the card's `roms`:
esp32emu's `tools/sd_folders.ps1 E:\` moves an older card's files into
each machine's folder). The inserted disks are remembered across restarts,
and so is the Mac's parameter RAM (control panel settings).

<p align="center">
  <img src="docs/images/disks.png" width="60%" alt="Disks page: drives 1 to 3 with Insert disk, New empty disk and Eject">
</p>

Keyboard: Command is the Windows/⌘ key, Option is Alt, Backspace is Delete,
Insert is Help. The Plus keyboard has no Control, Escape or function keys.

## Configuration

`idf.py menuconfig` → **Emulator board**:

| Option | Default | |
|---|---|---|
| WiFi, setup screen | on | Time zone for the clock (POSIX TZ) |
| Start by itself | off | Countdown on the setup screen |
| Web page, network name | on, `macintosh` | `http://<name>.local` |
| BLE keyboard and mouse | on | Mouse speed divider |
| Sound on the speaker | off | Volume; moves the console to the UART port |

## How it works

```mermaid
flowchart LR
  subgraph core1 [Core 1]
    EMU["Emulation<br>68000 · VIA · RTC · keyboard/ADB<br>disk driver · sound buffer"]
  end
  subgraph core0 [Core 0]
    PRES[Presenter<br>512×342 → 898×600]
    UI[Setup screen<br>LVGL]
    NET[WiFi · web page · mDNS]
    BLE[Bluetooth HID · touchpad]
  end
  PSRAM[(PSRAM<br>Mac RAM · ROM · framebuffer)]
  SD[(microSD<br>mac/)]
  EMU <--> PSRAM
  PRES --> LCD[1024×600 or 1280×720 panel]
  PSRAM --> PRES
  BLE -- keys, mouse --> EMU
  EMU <--> SD
  NET <--> SD
```

- **`components/macintosh`**: the Mac, platform independent. It also builds
  on a desktop (`components/macintosh/host`) for testing with scripted mouse
  and keyboard input, screenshots, sound recording and CPU traces.
- **`main`**: the Mac on the board: memory, ROMs, settings, keyboard map,
  mouse and touchpad, drives and status.
- **[esp32emu](https://github.com/rlucencic/esp32emu)**: the board runtime and the 68000 core.

The ROM is patched in memory, with every patch checked against the expected
bytes: no ROM checksum test, a shorter memory test, and the `.Sony` floppy
driver replaced by a small paravirtual one that reads and writes disk images
block by block. That's why any image size works, without emulating the IWM
floppy controller or SCSI. The mouse pointer moves through the Mac's own
cursor variables on a Plus, like Mini vMac does, and through the ADB mouse
on the SE and Classic (with the Mac's own acceleration).

## Development

```sh
make -C components/macintosh/host                                  # desktop build of the Mac
MAC_DISK1=System.dsk components/macintosh/host/build/mac_host roms/plus.rom 3600 out.ppm

python ../esp32emu/tools/emu_console.py /dev/cu.usbmodem… lcd screen.png   # screenshot of the panel
python ../esp32emu/tools/emu_console.py /dev/cu.usbmodem… log 10           # board log
curl http://macintosh.local/api/status                                     # live status as JSON
```

`CLAUDE.md` has the details: architecture, the disk driver, ROM patches,
debugging options and the lessons learned along the way.

## Limitations

- The M5Stack Tab5 port is new: the machine starts there and runs at full
  speed at its start-up screen, with core 1 far less busy than on the S3,
  but sound, touch, Bluetooth and the Tab5 Keyboard have not been tried on
  it by hand yet.
- No serial ports, printer, AppleTalk or SCSI devices (disk images take
  their place).
- Disk images are presented through the floppy driver: copy-protected
  originals that talk to the floppy hardware directly don't work.
- Black and white 512×342 only (no Mac II or colour).
- System 7.5.3 refuses the Plus when started from its floppy set (Apple's
  floppy install set doesn't support it). Use the System on the 7.5.3 CD image.

## Roadmap

See [TODO.md](TODO.md) for proposed work and how to verify it.

## Credits

- [Musashi](https://github.com/kstenerud/Musashi) by Karl Stenerud (MIT
  licence), via Matt Evans' [fork](https://github.com/evansm7/Musashi) for
  embedded use
- [Mini vMac](https://www.gryphel.com/c/minivmac/) and Matt Evans'
  [umac](https://github.com/evansm7/umac), the references for how these Macs
  behave and how a paravirtual disk driver fits in
- [The Unarchiver](https://theunarchiver.com)'s XADMaster by Dag Ågren (LGPL), the
  reference for the StuffIt and Compact Pro formats, and Elliot Nunn's
  [machfs](https://github.com/elliotnunn/machfs) (MIT) for the HFS name order
- [LVGL](https://lvgl.io) for the setup screen
- [ESP-IDF](https://github.com/espressif/esp-idf) and NimBLE

## Licence

[MIT](LICENSE). The Musashi core in esp32emu is MIT licensed too. LVGL (MIT)
and ESP-IDF (Apache 2.0) are fetched at build time and keep their own
licences.

The one exception is `main/web/macfiles.js`, the archive converter for the
web page: it follows XADMaster closely, so it is under the
[GNU LGPL 2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html) or
later.

Apple, Macintosh and Mac are trademarks of Apple Inc. This project contains
no Apple code; you need your own ROM images and system software.

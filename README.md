# MetalDore

MetalDore runs Commodore machines on the Raspberry Pi 3, 4 and 5, part of Retro Metal Project: the Commodore 64 for now,
through VICE. It runs bare metal, without Linux, on the Circle library, with HDMI or composite video. It runs as one of
the apps of a RETROMETAL card, whose [launcher](https://github.com/RetroMetalProject/launcher) installs and updates it
from the project's signed [catalog](https://github.com/RetroMetalProject/catalog). Your games (`.prg`, `.d64`, `.t64`,
`.g64`, `.crt`, `.tap`, `.p00`) go anywhere on the card.

**The ROMs:** the C64's ROMs are Commodore's and don't come inside MetalDore. With a network it downloads them at its
first start; without one, put `kernal`, `basic`, `chargen` and `d1541II` (VICE's names) in the card's `C64/ROMS/`; until
they are there, MetalDore says so. Commodore and
Commodore 64 are trademarks of their owners; MetalDore is not affiliated with them.

This is the source of MetalDore 0.5.0.4 beta (build `3c67d027`, shown in its ABOUT).

MetalDore is free software under the GNU General Public License, version 3 or (at your option) any later version
(`COPYING`). The parts that are other people's, and their licences, are listed in `LICENSES.md`; `NOTICE` dates our
changes to their code.

## Building

On Linux, with:

- the Arm GNU Toolchain 15.2.Rel1 for `aarch64-none-elf` (from developer.arm.com), in
  `~/opt/arm-gnu-toolchain-15.2.rel1-x86_64-aarch64-none-elf` or wherever `TOOLCHAIN` says;
- `make`, `patch` and `python3`;
- the submodules in `third_party/`: circle-stdlib, Circle, circle-newlib, Circle's hostap and Mbed TLS, unmodified forks of
  those projects at the commits `third_party.txt` names. In a clone:

```
git submodule update --init --depth 1
```

Then:

```
./build.sh
python3 release.py
```

`build.sh` leaves in `out/` the three kernels, `kernel8.img` for the Raspberry Pi 3 Model B and B+, `kernel8-rpi4.img`
for the Raspberry Pi 4 Model B and 400 and `kernel_2712.img` for the Raspberry Pi 5, and `armstub8-rpi4.bin`, the
Pi 4's start code (Circle's `boot/armstub`). `release.py` packs them into `out/release/`, one zip for every model as
the catalog offers it (MetalDore's folder on a RETROMETAL card, `APPS/metaldore/`), with `SHA256SUMS`.

**Releases:** GitHub Actions builds each tag, `v<version>` (this one `v0.5.0.4-beta`), in these steps and publishes the
zip. Built with the same toolchain, in any folder without spaces in its path, the kernels are byte-identical to the
release's.

## What is where

- `apps/metaldore/`: MetalDore itself: the machine (`machine/`: VICE's platform half in `vice_arch.c` and `arch/`, VICE
  on a stack of its own in `cothread.*`, the outer screen in `c64_outer.c`), VICE (`third_party/vice/`) and its
  configuration (`vice-config/`, `vice-sources.mk`): the cycle-exact x64sc on the Pi 4 and 5, the fast x64 on the Pi 3;
- `components/emu_platform/`: the platform under it, shared with the other emulators: the screens and menus
  (`emu_outer.cpp`), FILES (`emu_files.cpp`), video, sound, input, the card;
- `components/rmcatalog/`, `components/rmhttps/`: the signed catalog read and the C64's ROMs downloaded from the addresses it lists (HTTPS on
  Mbed TLS; `emu_catfiles.cpp` in the platform asks for them);
- `components/filecmd/`: File Commander;
- the other `components/rm*/`: the link, the card's files and images, settings, input, video modes, sound, drawing, the
  network and its file server (`rmnetui/`; its browser page in `rmnetui/web/`, made into a header by `tools/web2c.py`);
- `mk/`: the make fragments; `patches/circle/`: our changes to Circle's files, applied to copies by `build.sh`
  (`NOTICE` dates them).

## Credits

MetalDore stands on other people's work. Thank you.

### The emulation

- [VICE](https://vice-emu.sourceforge.io), by the VICE team: the Commodore 64, its 1541 drive, tapes and cartridges
  (VICE 3.3), with reSID by Dag Lem: the SID.
- [BMC64](https://github.com/randyrossi/bmc64), by Randy Rossi: VICE on bare-metal Raspberry Pi, whose copy of VICE and
  whose changes to it MetalDore starts from.

### The platform

- [Circle](https://github.com/rsta2/circle), by Rene Stange: the bare-metal C++ environment for the Raspberry Pi it is
  built on, with ChaN's FatFs, the Pi 4's start code (Raspberry Pi Ltd and Stephen Warren) and the Wi-Fi driver ported
  from Plan 9.
- [circle-stdlib](https://github.com/smuehlst/circle-stdlib), by Stephan Mühlstrasser, with
  [newlib for Circle](https://github.com/smuehlst/circle-newlib): the C and C++ standard libraries.
- [hostap](https://github.com/rsta2/hostap), Circle's fork of Jouni Malinen's hostapd / wpa_supplicant: Wi-Fi.
- [Terminus](https://terminus-font.sourceforge.net), by Dimitar Zhekov, as Debian's console-setup ships it: the fonts
  on screen and on the file server's page.
- [QR Code generator](https://github.com/nayuki/QR-Code-generator), by Project Nayuki: the file server's QR code.
- The [Raspberry Pi firmware](https://github.com/raspberrypi/firmware) and its device trees (built from
  [Raspberry Pi's Linux](https://github.com/raspberrypi/linux)), by Raspberry Pi Ltd, which the release's zip carries.
- [Mbed TLS](https://github.com/Mbed-TLS/mbedtls), by the Mbed TLS contributors (Trusted Firmware): HTTPS.

## About this repository

This is the source code of MetalDore, published with each release. Everything needed to build it is here. It is a personal project, and its development doesn't happen here.

- **Bug reports** are welcome in the issues. Please include the version, your Raspberry Pi model, the video output (HDMI or composite), the steps to reproduce the problem, what you expected and what happened. I may fix it later, or not at all, and I can't always answer.
- **Suggestions** are welcome too, but they are not a commitment.
- **Code contributions:** I can't accept pull requests or patches. Reviewing, testing and maintaining other people's code properly takes more time than I have. Thank you for your interest.
- **Plans:** there is no public roadmap, and there are no dates.
- **Games and ROMs:** please don't ask for them or share them in the issues.
- **Modified versions:** the GPL lets you modify and share the code, as long as you share your source too. If you publish one, please give it another name, make clear that it isn't the official version, and take care of its support. Some parts have their own terms: see [LICENSES.md](LICENSES.md).

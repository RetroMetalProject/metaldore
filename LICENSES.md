# Licences

MetalDore 0.5.2 beta, build d87e51d5. Everything here not listed below is MetalDore's own: **GPL-3.0-or-later**,
Copyright (c) 2026 David Crespo Tascón (`COPYING`).

| Path | Licence | Notes |
|---|---|---|
| `apps/metaldore/third_party/vice/` | GPL-2.0-or-later (VICE's files: "version 2 of the License, or (at your option) any later version"; `COPYING`), reSID's the same (`src/resid/`); BMC64's changes to them GPL-3.0 (`LICENSE-BMC64`, BMC64's `LICENSE`) | VICE 3.3 as BMC64 carries it (`third_party/vice-3.3` of github.com/randyrossi/bmc64 at `06bd13d`, v5.7.0), by the VICE team with Randy Rossi's Raspberry Pi changes (`RASPI_COMPILE`); only the files the C64 builds from, unmodified; with VICE's `README` and `AUTHORS`. No ROMs |
| `apps/metaldore/vice-config/` | GPL-2.0-or-later (made from VICE's `config.h.in` and contributors list, reSID's `siddefs.h.in`) | `config.h` as VICE 3.3's configure wrote it with BMC64's options (one change marked `RASPMETAL`), `siddefs.h` as reSID's configure would write it, `infocontrib.h` as VICE's build makes it |
| `components/rmui/fonts/` | Public domain | Made by `tools/psf2c.py` from console-setup's Terminus Bold and VGA fonts ("All console fonts are public domain by nature"), and `fixed5x7.h` by `tools/pcf2c.py` from X11's font-misc-misc ("Public domain font.  Share and enjoy."), its zero our own |
| `components/rmnetui/web/*.woff2` | Public domain | The file server's page's web fonts, made from the Terminus fonts above |
| `components/rmnetui/qrcodegen.c`, `qrcodegen.h` | MIT | Project Nayuki's QR Code generator library (github.com/nayuki/QR-Code-generator, `v1.8.0`), unchanged; its notice in each file |
| `components/rmnet/rmnet.cpp`'s `brcmf_*_le` structures | ISC (Broadcom Corporation, 2012; the notice is in the file) | The Wi-Fi chip's scan results, as Circle's `driver_circle.cpp` declares them |
| `components/rmunzip/tinfl.h` | Public domain (Rich Geldreich's unlicense statement, at the file's end) | tinfl v1.11, the inflate-only part of miniz, as PhysicsFS 3.2.0's `physfs_miniz.h` carries it; our changes marked `RASPMETAL` (`NOTICE`) |
| `components/rmhttps/rmroots.h` | Root CA certificates, published for anyone to embed | ISRG Root X1 and USERTrust ECC Certification Authority, as C strings |
| `patches/circle/` | GPL-3.0-or-later | Our changes to Circle's files (`NOTICE`) |
| `components/rmboot/art/splash.jpg` (and `build/art/rmsplashjpg.h`, made from it) | **Not under the GPL:** Copyright (c) 2026 David Crespo Tascón, all rights reserved | Retro Metal Project's logo, shown as the program starts. It travels with this program's own copies, the program and this source; a modified version uses its own |
| `components/rmboot/stb_image.h` | MIT or public domain (both texts at its end) | stb_image v2.30 (Sean Barrett, github.com/nothings/stb), unmodified; its JPEG decoder alone is compiled, for the picture above |
| `third_party/circle/` | GPL-3.0-or-later | Circle (Rene Stange), github.com/rsta2/circle; its `addon/fatfs` (FatFs by ChaN) has its own BSD-style licence, and its `boot/armstub/armstub8.S` (built into `armstub8-rpi4.bin`; Raspberry Pi (Trading) Ltd and Stephen Warren, modified for Circle) BSD-3-Clause |
| `third_party/circle/addon/wlan/` | Circle's own files GPL-3.0-or-later; the Broadcom Wi-Fi driver ported from Plan 9 (`ether4330.c` and its glue) "GNU General Public License ... version 2" (`addon/wlan/Plan9License`, UC Berkeley's release of Plan 9) | Circle's Wi-Fi add-on, distributed as part of Circle |
| `third_party/circle-stdlib/` | GPL-3.0 | circle-stdlib (Stephan Mühlstrasser), github.com/smuehlst/circle-stdlib |
| `third_party/circle-newlib/` | Its files' own, mostly BSD-style (`COPYING.NEWLIB`) | newlib for Circle, github.com/smuehlst/circle-newlib |
| `third_party/hostap/` | BSD (its `COPYING`) | hostap's WPA supplicant for Circle (github.com/rsta2/hostap), for Wi-Fi |
| `third_party/mbedtls/` | Apache-2.0 OR GPL-2.0-or-later (its `LICENSE`) | Mbed TLS (github.com/Mbed-TLS/mbedtls), compiled by `mk/mbedtls.mk` with `components/rmhttps/rmtls_config.h`: the ROMs' download from the catalog over HTTPS |

The commits of the four third-party repositories are in `third_party.txt`; each is an unmodified fork in the
RetroMetalProject organisation.

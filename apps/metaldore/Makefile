# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
#
# metaldore (METALDORE; the C64 first): build with `tools/rpi build metaldore`.
# A standard-library kernel on components/emu_platform: VICE 3.3's
# cycle-exact C64 (x64sc) from BMC64's tree (third_party/vice, BMC64 06bd13d), its configuration as VICE's configure
# made it for us (vice-config/), VICE's platform half ours (machine/vice_arch.c, machine/arch/) and the glue
# (machine/c64.c). The probe.

COMPONENTS = rmlink rmfiles rmsettings rmapps rmui rmlook rmbrowse rminput rminputui rmvideo rmsound rmnet rmnetui emu_platform filecmd rmboot \
	     rmhttps rmunzip rmcatalog

include ../../mk/circle-stdlib.mk
include vice-sources.mk

# The C64 the board runs (the probe): the cycle-exact x64sc on the Pi 4 and 5; on the Pi 3 family the fast
# x64, as BMC64 (x64sc's frame took 19 ms of the 20 on the 3B+)
ifeq ($(RASPPI),3)
VICE_SRCS += $(VICE_SRCS_X64)
C64_CORE = x64
else
VICE_SRCS += $(VICE_SRCS_X64SC)
C64_CORE = x64sc
endif

VICE	 = third_party/vice/src
VICEOBJS = $(addprefix $(VICE)/,$(patsubst %.cc,%.o,$(VICE_SRCS:.c=.o)))
VICEALL	 = $(addprefix $(VICE)/,$(patsubst %.cc,%.o,$(VICE_SRCS_X64:.c=.o) $(VICE_SRCS_X64SC:.c=.o)))
VICEDIRS = $(VICE) $(VICE)/arch/shared $(VICE)/c64 $(VICE)/c64/cart $(VICE)/c64dtv $(VICE)/core $(VICE)/diag $(VICE)/diskimage \
	   $(VICE)/drive $(VICE)/drive/iec $(VICE)/drive/iec/c64exp $(VICE)/drive/ieee $(VICE)/drive/tcbm \
	   $(VICE)/fileio $(VICE)/fsdevice $(VICE)/gfxoutputdrv $(VICE)/hvsc $(VICE)/imagecontents $(VICE)/joyport \
	   $(VICE)/lib/p64 $(VICE)/monitor $(VICE)/parallel $(VICE)/printerdrv $(VICE)/raster \
	   $(VICE)/rs232drv $(VICE)/rtc $(VICE)/samplerdrv $(VICE)/serial $(VICE)/sid $(VICE)/sounddrv $(VICE)/tape \
	   $(VICE)/tapeport $(VICE)/userport $(VICE)/vdrive $(VICE)/viciisc $(VICE)/vicii $(VICE)/video
C64OBJS	 = machine/c64.o machine/c64_outer.o machine/vice_arch.o machine/c64log.o machine/cothread.o \
	   machine/cothread_switch.o

OBJS	= main.o $(C64OBJS) $(VICEOBJS) \
	  emu_kernel.o rmfan.o rmsplash.o rmsplashdraw.o emu_screens.o emu_states.o rmui.o rmlink.o rmsettings.o rmclock.o rmnet.o udpconnection.o rmnetui.o rmnetui_pi.o rmfileserver.o qrcodegen.o rmfiles.o rmapps.o rminput.o rmpadmap.o rmvideo.o \
	  rmsound.o usbdevicefactory.o usbgamepadxboxone.o \
	  emu_outer.o rminputui.o rminputui_pi.o emu_card.o emu_files.o rmlook.o rmlookvideo.o rmbrowse.o rmimage.o rmimagedevice.o fm.o fmscreen.o fmkeys.o fmhost.o \
	  emu_catfiles.o rmcatalog.o rmhttps.o rmunzip.o dnsclient.o tcpconnection.o	# the ROMs from the catalog

C_STANDARD = -std=gnu17

# VICE as its configure set it up (vice-config/config.h: RASPI_COMPILE, BMC64's hooks; vice-config/siddefs.h:
# reSID's), our port's headers first (machine/arch: archdep.h, videoarch.h, ui.h, kbd.h, joy.h, mousedrv.h).
# Upstream's warnings are upstream's.
VICEFLAGS = -I$(CURDIR)/machine/arch -I$(CURDIR)/vice-config $(addprefix -I$(CURDIR)/,$(VICEDIRS)) \
	    -I$(RASPMETAL)/components/emu_platform/compat
$(VICEOBJS) $(VICEOBJS:.o=.d): CFLAGS += -w $(VICEFLAGS)
$(C64OBJS) $(C64OBJS:.o=.d): CFLAGS += $(VICEFLAGS)
# The states name the C64 that wrote them (machine/c64.c): x64's and x64sc's snapshots differ
machine/c64.o machine/c64.d: CFLAGS += -DC64_CORE=\"$(C64_CORE)\"
# reSID's version, as its configure gives it (resid/configure.in)
$(VICE)/resid/version.o $(VICE)/resid/version.d: CFLAGS += -DVERSION=\"1.0-pre2\"

EXTRAINCLUDE += -I$(RASPMETAL)/components/emu_platform/compat

# rmnet and NETWORK, as the other emulators
DEFINE	+= -DEMU_RMNET -DEMU_CATALOG_FILES	# the ROMs from the catalog
EXTRALIBS = $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a \
	    $(CIRCLEHOME)/lib/sound/libsound.a

EXTRACLEAN = machine/*.o machine/*.d $(VICEOBJS) $(VICEOBJS:.o=.d) $(VICEALL) $(VICEALL:.o=.d)

include $(CIRCLEHOME)/Rules.mk
include ../../mk/mbedtls.mk
include ../../mk/circle-stdlib-end.mk

# reSID's C++ files are .cc, which Circle's rules don't know
%.o: %.cc
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -c -o $@ $<

%.d: %.cc
	@$(CPP) $(CPPFLAGS) -M -MG -MT $*.o -MT $@ -MF $@ $<

-include $(DEPS)

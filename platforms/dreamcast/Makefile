# Run from repository root, after sourcing KOS environ.sh.
.DEFAULT_GOAL := dc-all
include Makefile
DC_BUILD := build-dreamcast
DC_SRC := $(filter-out src/main.c src/gfx.c src/rnd_gl.c src/gl3d.c,$(CORE_SRC)) src/platform/common.c src/platform/dreamcast.c src/platform/dreamcast_audio.c src/gfx_dc.c src/rnd_dc.c src/gl3d_dc.c platforms/dreamcast/main.c platforms/dreamcast/debug.c platforms/dreamcast/gdrom.c platforms/dreamcast/ui.c platforms/dreamcast/vmu.c platforms/dreamcast/save_codec.c
DC_OBJ := $(patsubst %.c,$(DC_BUILD)/obj/%.o,$(DC_SRC)) $(DC_BUILD)/obj/src/main.o
DC_DEBUG_FLAGS ?= -g -DIGN_PROF
DC_FLAGS := $(DC_EXTRA_FLAGS) $(DC_DEBUG_FLAGS) -std=gnu99 -O2 -fsigned-char -fno-strict-aliasing -ffunction-sections -fdata-sections -DIGN_DREAMCAST -DIGN_VERSION='"$(IGN_VERSION)-dc"' -Isrc -Wall -Wextra -Wno-unused-parameter
MKDCDISC ?= $(HOME)/Dreamcast/mkdcdisc-main/builddir/mkdcdisc
DC_DATA ?= data/Ignition/disc
DC_CDI_NAME ?= ignition-audio
DC_COMPACT_NAME ?= ignition-compact
.PHONY: dc-all gdi
dc-all: $(DC_BUILD)/ignition.elf $(DC_BUILD)/smoke.elf
$(DC_BUILD)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	kos-cc $(DC_FLAGS) -MMD -MP -c $< -o $@
$(DC_BUILD)/obj/src/main.o: DC_FLAGS += -Dmain=ignition_main
.PHONY: dc-force-boot
dc-force-boot:

$(DC_BUILD)/romdisk.img: $(DC_DATA)/LEVELS/CANADA/CANADA.PIC platforms/dreamcast/Makefile $(if $(DC_REBUILD_BOOT),dc-force-boot)
	@mkdir -p $(DC_BUILD)/romdisk
	cp $< $(DC_BUILD)/romdisk/boot.pic
	$(KOS_GENROMFS) -f $@ -d $(DC_BUILD)/romdisk
$(DC_BUILD)/romdisk.c: $(DC_BUILD)/romdisk.img
	$(KOS_BASE)/utils/bin2c/bin2c $< $@ romdisk
$(DC_BUILD)/romdisk.o: $(DC_BUILD)/romdisk.c
	kos-cc -c $< -o $@
$(DC_BUILD)/ignition.elf: $(DC_OBJ) $(DC_BUILD)/romdisk.o
	kos-cc $(DC_LDFLAGS) -Wl,--wrap=cdrom_read_toc,--wrap=cdrom_read_sectors_ex,--gc-sections,-Map,$(DC_BUILD)/ignition.map -o $@ $^ -lm
	$(KOS_CC_BASE)/bin/sh-elf-size $@
gdi: $(DC_BUILD)/ignition.elf
	@mkdir -p $(DC_BUILD)/gdi $(DC_BUILD)/disc
	cp -r $(DC_DATA)/BALTAZAR $(DC_DATA)/LEVELS $(DC_DATA)/GENERAL $(DC_DATA)/FONTS $(DC_DATA)/CARS $(DC_DATA)/GHOSTS $(DC_BUILD)/disc/
	cp $(DC_DATA)/*.PIC $(DC_DATA)/*.COL $(DC_DATA)/*.DAT $(DC_DATA)/*.LFT $(DC_DATA)/*.TAB $(DC_BUILD)/disc/
	$(MKDCDISC) -e $< -D $(DC_BUILD)/disc -n "Ignition native prototype" -F gdi --gdi-truncate --allow-overwrite -o $(DC_BUILD)/gdi/ignition.gdi
-include $(DC_OBJ:.o=.d)

$(DC_BUILD)/smoke-main.o: platforms/dreamcast/main.c
	kos-cc $(DC_FLAGS) -DIGN_DC_SMOKE_ONLY -c $< -o $@
$(DC_BUILD)/smoke.elf: $(DC_BUILD)/smoke-main.o $(DC_BUILD)/obj/platforms/dreamcast/debug.o $(DC_BUILD)/obj/src/gfx_dc.o $(DC_BUILD)/romdisk.o
	kos-cc -o $@ $^ -lm

.PHONY: gdi-test
gdi-test: gdi
	@mkdir -p $(DC_BUILD)/test-gdi
	cp platforms/dreamcast/DC_TEST.TXT $(DC_BUILD)/disc/
	$(MKDCDISC) -e $(DC_BUILD)/ignition.elf -D $(DC_BUILD)/disc -n "Ignition automated test" -F gdi --gdi-truncate --allow-overwrite -o $(DC_BUILD)/test-gdi/ignition-test.gdi
	@$(RM) $(DC_BUILD)/disc/DC_TEST.TXT

.PHONY: cdi
cdi: gdi
	$(MKDCDISC) -e $(DC_BUILD)/ignition.elf -D $(DC_BUILD)/disc -n "Ignition native audio" -F cdi --allow-overwrite -o $(DC_BUILD)/$(DC_CDI_NAME).cdi

.PHONY: cdi-compact
cdi-compact: $(DC_BUILD)/ignition.elf
	python3 tools/package_dc_compact.py --data "$(DC_DATA)" --elf "$<" \
		--mkdcdisc "$(MKDCDISC)" --output "$(DC_BUILD)/$(DC_COMPACT_NAME).cdi"

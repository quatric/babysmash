#---------------------------------------------------------------------------------
# BabySmash for the Nintendo Wii U (devkitPPC, wut, SDL2), set up like quatric/GodModeU:
# wut's own rules, a .wuhb with icon and TV / GamePad splash screens for Aroma.
#
#   make -C ports/wiiu   ->  babysmash-wiiu.wuhb (and the .rpx)
#
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitPro")
endif
export DEVKITPPC ?= $(DEVKITPRO)/devkitPPC
export WUT_ROOT ?= $(DEVKITPRO)/wut

# wut_rules reads these when it is included, so they must come first.
APP_NAME	:=	BabySmash
APP_SHORTNAME	:=	BabySmash
APP_AUTHOR	:=	quatric
APP_ICON	:=	$(CURDIR)/icon.png
APP_TV_SPLASH	:=	$(CURDIR)/tv-splash.png
APP_DRC_SPLASH	:=	$(CURDIR)/drc-splash.png

include $(WUT_ROOT)/share/wut_rules

ROOT		:=	$(CURDIR)/../..
BUILD		:=	$(ROOT)/build-wiiu
TARGET		:=	babysmash-wiiu
DATA		:=	$(ROOT)/data
APP_VERSION	?=	$(if $(filter refs/tags/%,$(GITHUB_REF)),$(GITHUB_REF_NAME),$(shell sed -n 's:.*<version>\(.*\)</version>.*:\1:p' $(ROOT)/meta.xml))
CC		:=	$(DEVKITPPC)/bin/powerpc-eabi-gcc
SRC		:=	gfx input main settings sound words screenshot upd plat_sdl
BINS		:=	EditedJackPlaysBabySmash babygigl2 babylaugh ccgiggle falling giggle laughingmice rising scooby2 smallbumblebee speech words
CFLAGS		:=	-g -O2 -Wall -Wno-unused-function -ffunction-sections $(MACHDEP) -D__WIIU__ -D__WUT__ -DBS_WIIU -DBS_HAVE_TOUCH -DBS_HAVE_PNG $(foreach d,$(PORTLIBS),-I$(d)/include) -I$(DEVKITPRO)/portlibs/wiiu/include/SDL2 -I$(WUT_ROOT)/include \
				-DAPP_VERSION=\"$(APP_VERSION)\" $(EXTRA_CFLAGS) -I$(ROOT)/src -I$(BUILD) -I$(ROOT)/libwiiuinput/include -I$(ROOT)/libwiiuupdate/include
LDFLAGS		:=	-g $(MACHDEP) $(RPXSPECS) -L$(ROOT)/libwiiuinput/lib -L$(ROOT)/libwiiuupdate/lib $(foreach d,$(PORTLIBS),-L$(d)/lib) -L$(WUT_ROOT)/lib
LIBS		:=	-linput-wiiu -lwiiuupdate -lSDL2main -lSDL2 -lpng -lz -lwut -lm
OBJS		:=	$(SRC:%=$(BUILD)/%.o) $(BINS:%=$(BUILD)/%.bin.o)
.PHONY: all clean libs
.DEFAULT_GOAL := all
all: $(BUILD)/$(TARGET).wuhb
	@cp $< $(ROOT)/$(TARGET).wuhb
	@echo built $(TARGET).wuhb
libs:
	@$(MAKE) --no-print-directory -C $(ROOT)/libwiiuinput PMIC_FIRM=none
	@$(MAKE) --no-print-directory -C $(ROOT)/libwiiuupdate
# the sound pack as linked data: name_bin, name_bin_end, name_bin_size and a header
$(BUILD)/%.bin.o $(BUILD)/%_bin.h: $(DATA)/%.bin
	@mkdir -p $(BUILD)
	@echo $(notdir $<)
	@bin2s -a 4 -H $(BUILD)/$*_bin.h $< | $(CC) -x assembler-with-cpp $(MACHDEP) -D__WIIU__ -D__WUT__ -c - -o $(BUILD)/$*.bin.o
$(BUILD)/%.o: $(ROOT)/src/%.c $(BINS:%=$(BUILD)/%_bin.h)
	@mkdir -p $(BUILD)
	@echo $(notdir $<)
	@$(CC) $(CFLAGS) -MMD -c $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJS) | libs
	@echo linking ... $(notdir $@)
	@$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@
$(BUILD)/$(TARGET).rpx: $(BUILD)/$(TARGET).elf
	@elf2rpl $< $@
$(BUILD)/$(TARGET).wuhb: $(BUILD)/$(TARGET).rpx $(WUHB_DEPS)
	@wuhbtool $< $@ $(WUHB_OPTIONS)
clean:
	@rm -rf $(BUILD) $(ROOT)/$(TARGET).wuhb
-include $(OBJS:.o=.d)

#---------------------------------------------------------------------------------
# BabySmash for the Nintendo Wii U (devkitPPC, wut, SDL2)
#
#   make -C ports/wiiu   ->  babysmash-wiiu.wuhb (and the .rpx)
#
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitPro")
endif
ROOT		:=	$(CURDIR)/../..
BUILD		:=	$(ROOT)/build-wiiu
TARGET		:=	babysmash-wiiu
DATA		:=	$(ROOT)/data
APP_VERSION	?=	$(if $(filter refs/tags/%,$(GITHUB_REF)),$(GITHUB_REF_NAME),$(shell sed -n 's:.*<version>\(.*\)</version>.*:\1:p' $(ROOT)/meta.xml))
WUT		:=	$(DEVKITPRO)/wut
PORTLIBS	:=	$(DEVKITPRO)/portlibs/wiiu
PPCBIN		:=	$(DEVKITPRO)/devkitPPC/bin
export PATH := $(PPCBIN):$(DEVKITPRO)/tools/bin:$(PATH)
CC		:=	$(PPCBIN)/powerpc-eabi-gcc
MACHDEP		:=	-DESPRESSO -mcpu=750 -meabi -mhard-float
SRC		:=	gfx input main settings sound words screenshot upd plat_sdl
BINS		:=	EditedJackPlaysBabySmash babygigl2 babylaugh ccgiggle falling giggle laughingmice rising scooby2 smallbumblebee speech words
CFLAGS		:=	-g -O2 -Wall -Wno-unused-function -ffunction-sections $(MACHDEP) -D__WIIU__ -D__WUT__ -DBS_WIIU -DBS_HAVE_TOUCH -DBS_HAVE_PNG -I$(PORTLIBS)/include -I$(PORTLIBS)/include/SDL2 -I$(WUT)/include -I$(DEVKITPRO)/portlibs/ppc/include \
				-DAPP_VERSION=\"$(APP_VERSION)\" -I$(ROOT)/src -I$(BUILD) -I$(ROOT)/libwiiuinput/include -I$(ROOT)/libwiiuupdate/include
LDFLAGS		:=	-g $(MACHDEP) -specs=$(WUT)/share/wut.specs -L$(ROOT)/libwiiuinput/lib -L$(ROOT)/libwiiuupdate/lib -L$(PORTLIBS)/lib -L$(WUT)/lib -L$(DEVKITPRO)/portlibs/ppc/lib
LIBS		:=	-linput-wiiu -lwiiuupdate -lSDL2main -lSDL2 -lpng -lz -lwut -lm
OBJS		:=	$(SRC:%=$(BUILD)/%.o) $(BINS:%=$(BUILD)/%.bin.o)
.PHONY: all clean libs
all: $(BUILD)/$(TARGET).wuhb
	@cp $< $(ROOT)/$(TARGET).wuhb
	@echo built $(TARGET).wuhb
libs:
	@$(MAKE) --no-print-directory -C $(ROOT)/libwiiuinput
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
$(BUILD)/$(TARGET).wuhb: $(BUILD)/$(TARGET).rpx
	@wuhbtool $< $@ --name="BabySmash" --short-name="BabySmash" --author="quatric" --icon=$(CURDIR)/icon.png
clean:
	@rm -rf $(BUILD) $(ROOT)/$(TARGET).wuhb
-include $(OBJS:.o=.d)

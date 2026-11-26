#---------------------------------------------------------------------------------
# BabySmash for the Nintendo 3DS (devkitARM, libctru, citro2d)
#
#   make -C ports/3ds   ->  babysmash-3ds.3dsx
# Sound needs the DSP firmware dumped from the console (DSP1), as for every homebrew.
#
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitPro")
endif
ROOT		:=	$(CURDIR)/../..
BUILD		:=	$(ROOT)/build-3ds
TARGET		:=	babysmash-3ds
DATA		:=	$(ROOT)/data
APP_VERSION	?=	$(if $(filter refs/tags/%,$(GITHUB_REF)),$(GITHUB_REF_NAME),$(shell sed -n 's:.*<version>\(.*\)</version>.*:\1:p' $(ROOT)/meta.xml))
CTRU		:=	$(DEVKITPRO)/libctru
ARMBIN		:=	$(DEVKITPRO)/devkitARM/bin
export PATH := $(ARMBIN):$(DEVKITPRO)/tools/bin:$(PATH)
CC		:=	$(ARMBIN)/arm-none-eabi-gcc
ARCH		:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
SRC		:=	gfx input main settings sound words screenshot upd plat_3ds input_3ds
BINS		:=	EditedJackPlaysBabySmash babygigl2 babylaugh ccgiggle falling giggle laughingmice rising scooby2 smallbumblebee speech words
CFLAGS		:=	-g -O2 -Wall -Wno-unused-function -ffunction-sections $(ARCH) -D__3DS__ -DBS_3DS -DBS_HAVE_TOUCH -I$(CTRU)/include -I$(DEVKITPRO)/portlibs/3ds/include \
				-DAPP_VERSION=\"$(APP_VERSION)\" -I$(ROOT)/src -I$(BUILD) -I$(ROOT)/lib3dsupdate/include
LDFLAGS		:=	-specs=3dsx.specs -g $(ARCH) -L$(ROOT)/lib3dsupdate/lib -L$(CTRU)/lib -L$(DEVKITPRO)/portlibs/3ds/lib
LIBS		:=	-l3dsupdate -lcitro2d -lcitro3d -lctru -lm
OBJS		:=	$(SRC:%=$(BUILD)/%.o) $(BINS:%=$(BUILD)/%.bin.o)
.PHONY: all clean libs
all: $(BUILD)/$(TARGET).3dsx
	@cp $< $(ROOT)/$(TARGET).3dsx
	@echo built $(TARGET).3dsx
libs:
	@$(MAKE) --no-print-directory -C $(ROOT)/lib3dsupdate
# the sound pack as linked data: name_bin, name_bin_end, name_bin_size and a header
$(BUILD)/%.bin.o $(BUILD)/%_bin.h: $(DATA)/%.bin
	@mkdir -p $(BUILD)
	@echo $(notdir $<)
	@bin2s -a 4 -H $(BUILD)/$*_bin.h $< | $(CC) -x assembler-with-cpp $(ARCH) -D__3DS__ -c - -o $(BUILD)/$*.bin.o
$(BUILD)/%.o: $(ROOT)/src/%.c $(BINS:%=$(BUILD)/%_bin.h)
	@mkdir -p $(BUILD)
	@echo $(notdir $<)
	@$(CC) $(CFLAGS) -MMD -c $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJS) | libs
	@echo linking ... $(notdir $@)
	@$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@
$(BUILD)/$(TARGET).smdh: $(CURDIR)/icon.png
	@smdhtool --create "BabySmash" "Mash the screen for shapes and sounds" "quatric" $< $@
$(BUILD)/$(TARGET).3dsx: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).smdh
	@3dsxtool $< $@ --smdh=$(BUILD)/$(TARGET).smdh
clean:
	@rm -rf $(BUILD) $(ROOT)/$(TARGET).3dsx
-include $(OBJS:.o=.d)

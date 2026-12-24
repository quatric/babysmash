#---------------------------------------------------------------------------------
# BabySmash for the Nintendo Switch (devkitA64, libnx, SDL2)
#
#   make -C ports/switch   ->  babysmash-switch.nro
#
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitPro")
endif
ROOT		:=	$(CURDIR)/../..
BUILD		:=	$(ROOT)/build-switch
TARGET		:=	babysmash-switch
DATA		:=	$(ROOT)/data
APP_VERSION	?=	$(if $(filter refs/tags/%,$(GITHUB_REF)),$(GITHUB_REF_NAME),$(shell sed -n 's:.*<version>\(.*\)</version>.*:\1:p' $(ROOT)/meta.xml))
PORTLIBS	:=	$(DEVKITPRO)/portlibs/switch
LIBNX		:=	$(DEVKITPRO)/libnx
export PATH := $(DEVKITPRO)/devkitA64/bin:$(DEVKITPRO)/tools/bin:$(PATH)
CC		:=	$(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-gcc
ARCH		:=	-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
SRC		:=	gfx input main settings sound words screenshot upd plat_sdl
BINS		:=	EditedJackPlaysBabySmash babygigl2 babylaugh ccgiggle falling giggle laughingmice rising scooby2 smallbumblebee speech words
CFLAGS		:=	-g -O2 -Wall -Wno-unused-function -ffunction-sections $(ARCH) -D__SWITCH__ -DBS_SWITCH -DBS_HAVE_TOUCH -I$(PORTLIBS)/include -I$(PORTLIBS)/include/SDL2 -isystem $(LIBNX)/include \
				-DAPP_VERSION=\"$(APP_VERSION)\" $(EXTRA_CFLAGS) -I$(ROOT)/src -I$(BUILD) -I$(ROOT)/libswitchinput/include -I$(ROOT)/libswitchupdate/include
LDFLAGS		:=	-specs=$(LIBNX)/switch.specs -g $(ARCH) -L$(ROOT)/libswitchinput/lib -L$(ROOT)/libswitchupdate/lib -L$(PORTLIBS)/lib -L$(LIBNX)/lib
LIBS		:=	-lswitchinput -lswitchupdate -lSDL2main -lSDL2 -lEGL -lglapi -ldrm_nouveau -lnx -lstdc++ -lm
OBJS		:=	$(SRC:%=$(BUILD)/%.o) $(BINS:%=$(BUILD)/%.bin.o)
.PHONY: all clean libs
all: $(BUILD)/$(TARGET).nro
	@cp $< $(ROOT)/$(TARGET).nro
	@echo built $(TARGET).nro
libs:
	@$(MAKE) --no-print-directory -C $(ROOT)/libswitchinput
	@$(MAKE) --no-print-directory -C $(ROOT)/libswitchupdate
# the sound pack as linked data: name_bin, name_bin_end, name_bin_size and a header
$(BUILD)/%.bin.o $(BUILD)/%_bin.h: $(DATA)/%.bin
	@mkdir -p $(BUILD)
	@echo $(notdir $<)
	@bin2s -a 4 -H $(BUILD)/$*_bin.h $< | $(CC) -x assembler-with-cpp $(ARCH) -D__SWITCH__ -c - -o $(BUILD)/$*.bin.o
$(BUILD)/%.o: $(ROOT)/src/%.c $(BINS:%=$(BUILD)/%_bin.h)
	@mkdir -p $(BUILD)
	@echo $(notdir $<)
	@$(CC) $(CFLAGS) -MMD -c $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJS) | libs
	@echo linking ... $(notdir $@)
	@$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@
$(BUILD)/$(TARGET).nacp:
	@nacptool --create "BabySmash" "quatric" "$(APP_VERSION)" $@
$(BUILD)/$(TARGET).nro: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).nacp
	@elf2nro $< $@ --icon=$(CURDIR)/icon.jpg --nacp=$(BUILD)/$(TARGET).nacp
clean:
	@rm -rf $(BUILD) $(ROOT)/$(TARGET).nro
-include $(OBJS:.o=.d)

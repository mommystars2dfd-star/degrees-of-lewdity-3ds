.SUFFIXES:
ifeq ($(strip $(DEVKITARM)),)
$(error DEVKITARM is not set; install devkitPro 3ds-dev)
endif
include $(DEVKITARM)/3ds_rules
TARGET := twine3ds
BUILD := build
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -g -O2 -Wall $(ARCH) -mword-relocations -ffunction-sections -fdata-sections -D_GNU_SOURCE -D__3DS__ -fno-strict-aliasing -DCONFIG_VERSION='"2024-01-13"' -DCONFIG_BIGNUM $(INCLUDE)
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections,-Map,$(notdir $*.map)
LIBS := -lctru -lm
ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(CURDIR)/source $(CURDIR)/third_party/quickjs
export DEPSDIR := $(CURDIR)/$(BUILD)
export OFILES := main.o runtime.o pack.o model.o quickjs.o libregexp.o libunicode.o cutils.o libbf.o
export INCLUDE := -I$(CURDIR)/source -I$(CURDIR)/third_party/quickjs -I$(CTRULIB)/include
export LIBPATHS := -L$(CTRULIB)/lib
.PHONY: all clean $(BUILD)
all: $(BUILD)
$(BUILD):
	@test -f third_party/quickjs/quickjs.c || { echo 'Run tools/fetch-quickjs.sh first'; exit 1; }
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
clean:
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).3dsx $(TARGET).map $(TARGET).smdh
else
DEPENDS := $(OFILES:.o=.d)
$(OUTPUT).3dsx: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)
	$(CC) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $@
quickjs.o libbf.o libregexp.o libunicode.o cutils.o: CFLAGS += -Wno-error=incompatible-pointer-types
%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@
-include $(DEPENDS)
endif

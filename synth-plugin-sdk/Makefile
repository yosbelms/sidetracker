# Polyend Community Edition Synth Plugin SDK (.psyn) Makefile
# Builds standalone relocatable SD-card synth plugins (/Synths/*.psyn)

SDK_DIR       := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO_ROOT     := $(abspath $(SDK_DIR)/..)

ifneq ($(wildcard $(REPO_ROOT)/agt/10.3/bin/arm-none-eabi-g++),)
  TOOLCHAIN   ?= $(REPO_ROOT)/agt/10.3/bin/arm-none-eabi-
else ifneq ($(wildcard $(REPO_ROOT)/../tracker-ce/agt/10.3/bin/arm-none-eabi-g++),)
  TOOLCHAIN   ?= $(REPO_ROOT)/../tracker-ce/agt/10.3/bin/arm-none-eabi-
else
  TOOLCHAIN   ?= arm-none-eabi-
endif

CXX           := $(TOOLCHAIN)g++
PYTHON        ?= python3
BUILD_DIR     ?= $(SDK_DIR)/build

CXXFLAGS      := -std=c++20 -includecstdint -felide-constructors -Wno-psabi \
                 -fno-exceptions -fno-rtti -fno-use-cxa-atexit -fno-threadsafe-statics \
                 -fcheck-new -Wall -Wextra -fno-builtin -fno-common \
                 -ffunction-sections -fdata-sections -ffreestanding \
                 -fsingle-precision-constant -ffast-math -O3 -DNDEBUG \
                 -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16 \
                 -mfp16-format=ieee -mword-relocations \
                 -DPRODUCT=WAVE -DPRODUCT_WAVE \
                 -I$(SDK_DIR)/include \
                 -I$(REPO_ROOT)/synth/include \
                 -I$(REPO_ROOT)/synth/config \
                 -I$(REPO_ROOT)/util/include \
                 -I$(REPO_ROOT)/util/3rdparty \
                 -I$(REPO_ROOT)/thirdparty/boost/include \
                 -I$(REPO_ROOT)/thirdparty/enum_util/include

LDFLAGS       := -nostartfiles --specs=nano.specs \
                 -T$(SDK_DIR)/tools/psyn.ld \
                 -Wl,--gc-sections -Wl,--emit-relocs \
                 -Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=calloc \
                 -Wl,--wrap=_malloc_r -Wl,--wrap=_free_r -Wl,--wrap=_calloc_r

all: $(BUILD_DIR)/CHIP.psyn $(BUILD_DIR)/OXIDE.psyn

sidetracker: all $(BUILD_DIR)/MINI.psyn $(BUILD_DIR)/OBER.psyn $(BUILD_DIR)/J106.psyn

ANALOG_SRC := $(REPO_ROOT)/core/synth/engines
ANALOG_SOURCES := $(ANALOG_SRC)/AnalogSynthVoice.cpp $(ANALOG_SRC)/AnalogVoice.cpp
ANALOG_HEADERS := $(ANALOG_SRC)/AnalogSynthVoice.h $(ANALOG_SRC)/AnalogVoice.h \
                  $(SDK_DIR)/include/psyn/psyn_plugin.h $(SDK_DIR)/include/psyn/psyn_cpp_bridge.h

$(BUILD_DIR)/MINI.elf $(BUILD_DIR)/OBER.elf: $(ANALOG_SOURCES) $(ANALOG_HEADERS) $(SDK_DIR)/tools/psyn.ld $(SDK_DIR)/Makefile
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -fno-fast-math -DSIDETRACKER_PSYN_$(@F:.elf=) $(ANALOG_SOURCES) $(LDFLAGS) -o $@

$(BUILD_DIR)/MINI.psyn: $(BUILD_DIR)/MINI.elf $(SDK_DIR)/tools/psyn_builder.py $(SDK_DIR)/Makefile
	$(PYTHON) $(SDK_DIR)/tools/psyn_builder.py --elf $< --out $@ \
		--code-name MINI --display-name MINI --patch-folder MINI --type-id-play-tracker 9 \
		--default-voices 1 --max-voices 1 --output-channels 1

$(BUILD_DIR)/OBER.psyn: $(BUILD_DIR)/OBER.elf $(SDK_DIR)/tools/psyn_builder.py $(SDK_DIR)/Makefile
	$(PYTHON) $(SDK_DIR)/tools/psyn_builder.py --elf $< --out $@ \
		--code-name OBER --display-name OBER --patch-folder OBER --type-id-play-tracker 10 \
		--default-voices 4 --max-voices 4 --output-channels 1

$(BUILD_DIR)/J106.elf: $(ANALOG_SRC)/J106Voice.cpp $(ANALOG_SRC)/J106Voice.h $(ANALOG_SRC)/J106Params.def $(ANALOG_SRC)/J106Macros.def $(ANALOG_HEADERS) $(SDK_DIR)/tools/psyn.ld $(SDK_DIR)/Makefile
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -fno-fast-math -DSIDETRACKER_PSYN_J106 $< $(LDFLAGS) -o $@

$(BUILD_DIR)/J106.psyn: $(BUILD_DIR)/J106.elf $(SDK_DIR)/tools/psyn_builder.py $(SDK_DIR)/Makefile
	$(PYTHON) $(SDK_DIR)/tools/psyn_builder.py --elf $< --out $@ \
		--code-name J106 --display-name J106 --patch-folder J106 --type-id-play-tracker 64 \
		--default-voices 4 --max-voices 6 --output-channels 2 --supports-idle-sleep 1

$(BUILD_DIR)/CHIP.elf: $(SDK_DIR)/engines/chip.cpp $(SDK_DIR)/include/psyn/psyn_plugin.h $(SDK_DIR)/include/psyn/psyn_cpp_bridge.h $(SDK_DIR)/tools/psyn.ld
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< $(LDFLAGS) -o $@

$(BUILD_DIR)/OXIDE.elf: $(SDK_DIR)/engines/oxide.cpp $(SDK_DIR)/include/psyn/psyn_plugin.h $(SDK_DIR)/include/psyn/psyn_cpp_bridge.h $(SDK_DIR)/tools/psyn.ld
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< $(LDFLAGS) -o $@

HAS_SAMPLE_SLOTS ?= 0
SUPPORTS_IDLE_SLEEP ?= 1
HAS_VOICE_TICK_IDLE ?= 1
HAS_RANDOMIZE_PATCH ?= 1

$(BUILD_DIR)/CHIP.psyn: $(BUILD_DIR)/CHIP.elf $(SDK_DIR)/tools/psyn_builder.py
	$(PYTHON) $(SDK_DIR)/tools/psyn_builder.py \
		--elf $< \
		--out $@ \
		--code-name "CHIP" \
		--display-name "Chiptune" \
		--patch-folder "CHIP" \
		--type-id-wave 12 \
		--type-id-play-tracker 8 \
		--default-voices 4 \
		--max-voices 8 \
		--output-channels 1 \
		--renders-aux 0 \
		--has-sample-slots $(HAS_SAMPLE_SLOTS) \
		--supports-idle-sleep $(SUPPORTS_IDLE_SLEEP) \
		--has-voice-tick-idle $(HAS_VOICE_TICK_IDLE) \
		--has-randomize-patch $(HAS_RANDOMIZE_PATCH)

$(BUILD_DIR)/OXIDE.psyn: $(BUILD_DIR)/OXIDE.elf $(SDK_DIR)/tools/psyn_builder.py
	$(PYTHON) $(SDK_DIR)/tools/psyn_builder.py \
		--elf $< \
		--out $@ \
		--code-name "OXIDE" \
		--display-name "Oxide" \
		--patch-folder "OXIDE" \
		--type-id-wave 0 \
		--type-id-play-tracker 0 \
		--default-voices 4 \
		--max-voices 8 \
		--output-channels 2 \
		--renders-aux 0 \
		--has-sample-slots 1 \
		--supports-idle-sleep 1 \
		--has-voice-tick-idle 1 \
		--has-randomize-patch 1

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all sidetracker clean

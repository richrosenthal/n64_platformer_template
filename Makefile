# make        build the game  -> build/game.z64
# make run    build it, then open it in the Ares emulator
# make clean  delete everything that was built
#
# The N64 compiler lives inside a Docker container, not on your Mac. So this
# file is used twice: on the Mac it passes the job to the container with
# `rdk make`, and inside the container it does the real compiling.
# The container sets N64_INST, which is how we tell the two apart.

all: build/game.z64
.PHONY: all run clean

ifndef N64_INST
# ---------------------------- On your Mac ----------------------------

# The `rdk` tool needs Node 24. If your terminal is using another version, this
# finds the copy that nvm installed, so you don't have to switch by hand.
RDK_BIN := $(dir $(lastword $(wildcard $(HOME)/.nvm/versions/node/*/bin/rdk)))

# The container is made for Intel chips. This lets it run on Apple Silicon too.
export DOCKER_DEFAULT_PLATFORM = linux/amd64

build/game.z64: FORCE
	PATH="$(RDK_BIN):$$PATH" rdk make

# "-n" opens a new Ares window each time, so you always see the newest build.
run: build/game.z64
	open -n -a ares --args --system "Nintendo 64" "$(CURDIR)/build/game.z64"

clean:
	rm -rf build tiny3d/build

# Always ask the container to build; it works out what has changed.
FORCE:
.PHONY: FORCE

else
# ----------------------- Inside the container ------------------------

BUILD_DIR  = build
SOURCE_DIR = src

include $(N64_INST)/include/n64.mk   # Rules for building N64 programs
include tiny3d/t3d.mk                # Adds Tiny3D to our program

N64_CFLAGS += -std=gnu2x             # The version of C that Tiny3D uses

# Every .c file in src/ is part of the game.
SOURCES = $(wildcard $(SOURCE_DIR)/*.c)
OBJECTS = $(SOURCES:$(SOURCE_DIR)/%.c=$(BUILD_DIR)/%.o)

# The RDK's own rule makes game.z64 in the main folder; move it into build/.
$(BUILD_DIR)/game.z64: $(BUILD_DIR)/game.elf $(BUILD_DIR)/game.dfs
	$(MAKE) game.z64
	mv game.z64 $@

game.z64: N64_ROM_TITLE = "N64 Platformer"
game.z64: $(BUILD_DIR)/game.dfs      # Pack the converted assets into the ROM

# "|" means: build Tiny3D first, but don't add it to the files being joined
# together here. (tiny3d/t3d.mk already does that.)
$(BUILD_DIR)/game.elf: $(OBJECTS) | tiny3d/build/libt3d.a

# Build the Tiny3D library the first time it's needed.
tiny3d/build/libt3d.a:
	$(MAKE) -j4 -C tiny3d

# ---- Assets: every file in an assets/ folder is converted for the N64 ----
#
#   assets/models/crate.glb     ->  rom:/models/crate.t3dm
#   assets/textures/crate.png   ->  rom:/textures/crate.sprite
#   assets/levels/level1.txt    ->  rom:/levels/level1.lvl
#   assets/audio/jump.wav       ->  rom:/audio/jump.wav64
#
# "rom:/" is what the game calls build/filesystem/ once it's in the ROM.

FILES          = $(BUILD_DIR)/filesystem
N64_MKDFS_ROOT = $(FILES)
MODEL_TOOL     = tiny3d/tools/gltf_importer/gltf_to_t3d

MODELS   = $(wildcard assets/models/*.glb)
TEXTURES = $(wildcard assets/textures/*.png)
LEVELS   = $(wildcard assets/levels/*.txt)
SOUNDS   = $(wildcard assets/audio/*.wav)

CONVERTED = $(MODELS:assets/%.glb=$(FILES)/%.t3dm) \
            $(TEXTURES:assets/%.png=$(FILES)/%.sprite) \
            $(LEVELS:assets/%.txt=$(FILES)/%.lvl) \
            $(SOUNDS:assets/%.wav=$(FILES)/%.wav64)

$(BUILD_DIR)/game.dfs: $(CONVERTED)

# Models remember the size of their textures, so redo them if a texture changes.
$(FILES)/models/%.t3dm: assets/models/%.glb $(TEXTURES) | $(MODEL_TOOL)
	@mkdir -p $(@D)
	$(MODEL_TOOL) $< $@
	$(N64_BINDIR)/mkasset -o $(@D) $@

$(FILES)/textures/%.sprite: assets/textures/%.png
	@mkdir -p $(@D)
	$(N64_MKSPRITE) -o $(@D) $<

$(FILES)/levels/%.lvl: assets/levels/%.txt tools/level2bin.py
	python3 tools/level2bin.py $< $@

$(FILES)/audio/%.wav64: assets/audio/%.wav
	@mkdir -p $(@D)
	$(N64_AUDIOCONV) -o $(@D) $<

# Tiny3D's model converter, built the first time it's needed.
$(MODEL_TOOL):
	$(MAKE) -j4 -C tiny3d/tools/gltf_importer

-include $(wildcard $(BUILD_DIR)/*.d)

endif

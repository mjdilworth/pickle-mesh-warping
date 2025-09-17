CC = gcc
CFLAGS = -O2 -Wall -std=c11
LDFLAGS = -lpthread -lm

# Dependencies discovered via pkg-config
PKGS = libdrm gbm egl glesv2 sdl2 libavformat libavcodec libavutil libswscale

# Add pkg-config flags if available
PKG_CFLAGS := $(shell pkg-config --cflags $(PKGS) 2>/dev/null)
PKG_LIBS   := $(shell pkg-config --libs   $(PKGS) 2>/dev/null)

# Append to compile and link flags
CFLAGS += $(PKG_CFLAGS)
LDFLAGS += $(PKG_LIBS)

# Project include directories
INC_DIRS = \
	$(SRC_DIR) \
	$(SRC_DIR)/core \
	$(SRC_DIR)/mesh \
	$(SRC_DIR)/keystone \
	$(SRC_DIR)/config \
	$(SRC_DIR)/input \
	$(SRC_DIR)/render \
	$(SRC_DIR)/video

CFLAGS += $(addprefix -I, $(INC_DIRS))

SRC_DIR = src
TEST_DIR = tests
EXAMPLES_DIR = examples/sample_configs

# Source files
CORE_SRC = $(SRC_DIR)/core/pickle.c $(SRC_DIR)/core/main.c
MESH_WARP_SRC = $(SRC_DIR)/mesh/mesh_warp.c $(SRC_DIR)/mesh/mesh_interpolation.c
KEYSTONE_SRC = $(SRC_DIR)/keystone/keystone_correction.c $(SRC_DIR)/keystone/perspective_transform.c
RENDER_SRC = $(SRC_DIR)/render/renderer.c
VIDEO_SRC = $(SRC_DIR)/video/video_player.c
CONFIG_SRC = $(SRC_DIR)/config/config_loader.c
INPUT_SRC = $(SRC_DIR)/input/joystick_handler.c $(SRC_DIR)/input/keyboard_handler.c

# Object files
OBJ = $(CORE_SRC:.c=.o) $(MESH_WARP_SRC:.c=.o) $(KEYSTONE_SRC:.c=.o) $(CONFIG_SRC:.c=.o) $(INPUT_SRC:.c=.o) $(RENDER_SRC:.c=.o) $(VIDEO_SRC:.c=.o)

# Executable name
TARGET = pickle

# Build target
all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(LDFLAGS)

# Compile source files to object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build artifacts
clean:
	rm -f $(OBJ) $(TARGET)

# Debug build with extra logging
debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) -DDEBUG_VIDEO -g"

# Run tests
test: $(TEST_DIR)/test_mesh $(TEST_DIR)/test_perspective $(TEST_DIR)/test_config

$(TEST_DIR)/test_mesh: $(TEST_DIR)/test_mesh.c $(OBJ)
	$(CC) -o $@ $< $(OBJ) $(LDFLAGS)

$(TEST_DIR)/test_perspective: $(TEST_DIR)/test_perspective.c $(OBJ)
	$(CC) -o $@ $< $(OBJ) $(LDFLAGS)

$(TEST_DIR)/test_config: $(TEST_DIR)/test_config.c $(OBJ)
	$(CC) -o $@ $< $(OBJ) $(LDFLAGS)

# Run examples
examples:
	@echo "Example configurations are located in $(EXAMPLES_DIR)" 

.PHONY: all clean test examples debug
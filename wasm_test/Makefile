# MuJoCo WASM Test Makefile
# Builds a simple WASM module that exposes MuJoCo simulation to JavaScript

# Paths
MUJOCO_DIR := ..
BUILD_DIR := ../build_wasm
LIB_DIR := $(BUILD_DIR)/lib
INCLUDE_DIR := $(MUJOCO_DIR)/include
OUT_DIR := build

# Output files
TARGET := $(OUT_DIR)/mujoco_wasm.js
WASM := $(OUT_DIR)/mujoco_wasm.wasm

# Source files
SRCS := mujoco_wasm.c

# Libraries to link (order matters for static linking)
LIBS := \
	$(LIB_DIR)/libmujoco.a \
	$(LIB_DIR)/libtinyxml2.a \
	$(LIB_DIR)/libtinyobjloader.a \
	$(LIB_DIR)/libccd.a \
	$(LIB_DIR)/libqhullstatic_r.a \
	$(LIB_DIR)/liblodepng.a

# Compiler
CC := emcc

# Compiler flags
CFLAGS := \
	-I$(INCLUDE_DIR) \
	-Oz \
	-DMUJOCO_WASM

# Linker flags
LDFLAGS := \
	-Oz \
	-sEXPORTED_FUNCTIONS='["_mj_initSimulation","_mj_runSimulation","_mj_singleStep","_mj_getBallX","_mj_getBallY","_mj_getBallZ","_mj_getSimTime","_mj_getBallId","_mj_getNumBodies","_mj_cleanup","_mj_getLastError","_mj_setPositionCallback","_malloc","_free"]' \
	-sEXPORTED_RUNTIME_METHODS='["UTF8ToString","addFunction","removeFunction","HEAPU8","stringToNewUTF8","writeArrayToMemory"]' \
	-sALLOW_TABLE_GROWTH=1 \
	-sALLOW_MEMORY_GROWTH=1 \
	-sINITIAL_MEMORY=67108864 \
	-sMODULARIZE=1 \
	-sEXPORT_NAME=createMuJoCoModule \
	-sASSERTIONS=1

# Default target
all: $(TARGET) copy-html

# Create output directory
$(OUT_DIR):
	mkdir -p $(OUT_DIR)

# Build the WASM module
$(TARGET): $(SRCS) $(LIBS) | $(OUT_DIR)
	@echo "Building MuJoCo WASM module..."
	$(CC) $(CFLAGS) $(SRCS) $(LIBS) $(LDFLAGS) -o $(TARGET)
	@echo ""
	@echo "Build complete!"
	@ls -lh $(OUT_DIR)/mujoco_wasm.*

# Copy HTML test file
copy-html: $(OUT_DIR)
	cp index.html $(OUT_DIR)/

# Check that mujoco library exists
$(LIB_DIR)/libmujoco.a:
	@echo "Error: libmujoco.a not found. Run ../build-wasm.sh first."
	@exit 1

# Clean build artifacts
clean:
	rm -rf $(OUT_DIR)

# Run Node.js test
test: $(TARGET)
	@echo "Running Node.js test..."
	node test_node_standalone.js

# Serve for browser testing (requires Python 3)
serve: $(TARGET)
	@echo "Starting HTTP server at http://localhost:8000"
	@echo "Open http://localhost:8000/index.html in your browser"
	cd $(OUT_DIR) && python3 -m http.server 8000

.PHONY: all clean test serve copy-html

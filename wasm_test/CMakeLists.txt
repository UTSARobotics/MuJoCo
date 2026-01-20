# CMakeLists.txt for MuJoCo WASM Test
cmake_minimum_required(VERSION 3.16)
project(mujoco_wasm_test)

# This should be built with Emscripten
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "This project must be built with Emscripten. Use emcmake cmake.")
endif()

# Find the parent mujoco library
# When built as part of the main build, mujoco target should be available
if(NOT TARGET mujoco)
    message(FATAL_ERROR "mujoco target not found. Build this as part of the main MuJoCo WASM build.")
endif()

# Create the WASM executable
add_executable(mujoco_wasm mujoco_wasm.c)

# Link against mujoco
target_link_libraries(mujoco_wasm PRIVATE mujoco)

# Include mujoco headers
target_include_directories(mujoco_wasm PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# Emscripten-specific settings
set_target_properties(mujoco_wasm PROPERTIES
    SUFFIX ".js"
)

# Emscripten link flags
target_link_options(mujoco_wasm PRIVATE
    # Export C functions to JavaScript
    -sEXPORTED_FUNCTIONS=['_mj_initSimulation','_mj_runSimulation','_mj_singleStep','_mj_getBallX','_mj_getBallY','_mj_getBallZ','_mj_getSimTime','_mj_getBallId','_mj_getNumBodies','_mj_cleanup','_mj_getLastError','_mj_setPositionCallback','_malloc','_free']
    -sEXPORTED_RUNTIME_METHODS=['UTF8ToString','addFunction','removeFunction','HEAPU8','stringToNewUTF8','writeArrayToMemory']
    # Allow table growth for addFunction
    -sALLOW_TABLE_GROWTH=1
    # Memory settings
    -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=67108864
    # Optimization
    -Oz
    # Enable modularize for proper Node.js/browser loading
    -sMODULARIZE=1
    -sEXPORT_NAME=createMuJoCoModule
    # Enable assertions for debugging (remove for production)
    -sASSERTIONS=1
)

# Copy HTML file to build directory
add_custom_command(TARGET mujoco_wasm POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_CURRENT_SOURCE_DIR}/index.html
        ${CMAKE_CURRENT_BINARY_DIR}/index.html
)

message(STATUS "MuJoCo WASM test will be built to: ${CMAKE_CURRENT_BINARY_DIR}")

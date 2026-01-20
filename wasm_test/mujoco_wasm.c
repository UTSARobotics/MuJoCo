// MuJoCo WASM Test - Simple simulation wrapper for JavaScript
// Accepts an XML model string, runs a passive simulation for 1 second,
// and tracks the position of an object called 'ball'.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mujoco/mujoco.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

// Global state for the simulation
static mjModel* model = NULL;
static mjData* data = NULL;
static int ball_body_id = -1;

// Callback for position tracking (called from JS)
typedef void (*position_callback_t)(double x, double y, double z, double time);
static position_callback_t g_position_callback = NULL;

// Error handling
static char error_buffer[1024];

EMSCRIPTEN_KEEPALIVE
const char* mj_getLastError(void) {
    return error_buffer;
}

EMSCRIPTEN_KEEPALIVE
int mj_initSimulation(const char* xml_string, int xml_length) {
    // Clean up any existing simulation
    if (data) {
        mj_deleteData(data);
        data = NULL;
    }
    if (model) {
        mj_deleteModel(model);
        model = NULL;
    }
    ball_body_id = -1;
    error_buffer[0] = '\0';

    // Create a virtual file system on the HEAP (mjVFS is ~2MB due to mjMAXVFS=2000)
    mjVFS* vfs = (mjVFS*)malloc(sizeof(mjVFS));
    if (!vfs) {
        snprintf(error_buffer, sizeof(error_buffer), "Failed to allocate VFS");
        return -1;
    }
    mj_defaultVFS(vfs);

    // Create an empty file and copy the XML into it
    const char* vfs_filename = "model.xml";
    if (mj_makeEmptyFileVFS(vfs, vfs_filename, xml_length + 1) != 0) {
        snprintf(error_buffer, sizeof(error_buffer), "Failed to create VFS file");
        mj_deleteVFS(vfs);
        free(vfs);
        return -1;
    }

    // Find the file and copy data into it
    int file_idx = mj_findFileVFS(vfs, vfs_filename);
    if (file_idx < 0) {
        snprintf(error_buffer, sizeof(error_buffer), "Failed to find VFS file");
        mj_deleteVFS(vfs);
        free(vfs);
        return -1;
    }
    memcpy(vfs->filedata[file_idx], xml_string, xml_length);
    ((char*)vfs->filedata[file_idx])[xml_length] = '\0';  // null terminate

    // Load the model from VFS
    model = mj_loadXML(vfs_filename, vfs, error_buffer, sizeof(error_buffer));
    mj_deleteVFS(vfs);
    free(vfs);

    if (!model) {
        // error_buffer already contains the error message
        return -2;
    }

    // Create simulation data
    data = mj_makeData(model);
    if (!data) {
        snprintf(error_buffer, sizeof(error_buffer), "Failed to create simulation data");
        mj_deleteModel(model);
        model = NULL;
        return -3;
    }

    // Find the 'ball' body
    ball_body_id = mj_name2id(model, mjOBJ_BODY, "ball");
    if (ball_body_id < 0) {
        snprintf(error_buffer, sizeof(error_buffer), "Warning: body 'ball' not found in model");
        // Not a fatal error - continue anyway
    }

    return 0;
}

EMSCRIPTEN_KEEPALIVE
void mj_setPositionCallback(position_callback_t callback) {
    g_position_callback = callback;
}

EMSCRIPTEN_KEEPALIVE
int mj_runSimulation(double duration, double timestep) {
    if (!model || !data) {
        snprintf(error_buffer, sizeof(error_buffer), "Simulation not initialized");
        return -1;
    }

    // Override timestep in model
    model->opt.timestep = timestep;

    // Calculate number of steps
    int num_steps = (int)(duration / timestep);

    // Reset simulation
    mj_resetData(model, data);

    // Run simulation
    for (int i = 0; i < num_steps; i++) {
        // Step the simulation
        mj_step(model, data);

        // Report ball position if callback is set and ball exists
        if (g_position_callback && ball_body_id >= 0) {
            double x = data->xpos[3 * ball_body_id];
            double y = data->xpos[3 * ball_body_id + 1];
            double z = data->xpos[3 * ball_body_id + 2];
            g_position_callback(x, y, z, data->time);
        }
    }

    return num_steps;
}

EMSCRIPTEN_KEEPALIVE
double mj_getBallX(void) {
    if (!data || ball_body_id < 0) return 0.0;
    return data->xpos[3 * ball_body_id];
}

EMSCRIPTEN_KEEPALIVE
double mj_getBallY(void) {
    if (!data || ball_body_id < 0) return 0.0;
    return data->xpos[3 * ball_body_id + 1];
}

EMSCRIPTEN_KEEPALIVE
double mj_getBallZ(void) {
    if (!data || ball_body_id < 0) return 0.0;
    return data->xpos[3 * ball_body_id + 2];
}

EMSCRIPTEN_KEEPALIVE
double mj_getSimTime(void) {
    if (!data) return 0.0;
    return data->time;
}

EMSCRIPTEN_KEEPALIVE
int mj_getBallId(void) {
    return ball_body_id;
}

EMSCRIPTEN_KEEPALIVE
int mj_getNumBodies(void) {
    if (!model) return 0;
    return model->nbody;
}

EMSCRIPTEN_KEEPALIVE
void mj_cleanup(void) {
    if (data) {
        mj_deleteData(data);
        data = NULL;
    }
    if (model) {
        mj_deleteModel(model);
        model = NULL;
    }
    ball_body_id = -1;
    g_position_callback = NULL;
}

// Single step function for interactive use
EMSCRIPTEN_KEEPALIVE
int mj_singleStep(void) {
    if (!model || !data) {
        return -1;
    }

    mj_step(model, data);

    // Report ball position if callback is set and ball exists
    if (g_position_callback && ball_body_id >= 0) {
        double x = data->xpos[3 * ball_body_id];
        double y = data->xpos[3 * ball_body_id + 1];
        double z = data->xpos[3 * ball_body_id + 2];
        g_position_callback(x, y, z, data->time);
    }

    return 0;
}

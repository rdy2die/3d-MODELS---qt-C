#ifndef APP_CONTEXT_H
#define APP_CONTEXT_H

#include "surface_data.h"

struct AppContext {
    SurfaceData data;
    SurfaceParams params;
    Matrix4 rotation;
    double radius;
    double baseScale;
    int hasData;

    Vec4 *base;

    Segment2D *segments;
    int segmentCount;

    char lastError[256];
};

enum AppCommand {
    CMD_INIT,
    CMD_LOAD_FILE,
    CMD_SET_STEPS,
    CMD_SET_RANGE,
    CMD_SET_ROTATION,
    CMD_SET_SCALE,
    CMD_SET_TRANSLATION,
    CMD_RESET,
    CMD_FIT,
    CMD_PROJECT
};

extern "C" {

void contextInit(AppContext *ctx);
void contextFree(AppContext *ctx);

void executeCommand(AppContext *ctx, AppCommand cmd, const char *strParam,
                    double d1, double d2, double d3, int width, int height);
}

#endif

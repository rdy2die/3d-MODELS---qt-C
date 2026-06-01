#include "app_context.h"
#include "decision_module.h"

void executeCommand(AppContext *ctx, AppCommand cmd, const char *strParam,
                    double d1, double d2, double d3, int width, int height) {
    switch (cmd) {
    case CMD_INIT:
        contextInit(ctx);
        break;
    case CMD_LOAD_FILE:
        dmLoadFile(ctx, strParam);
        break;
    case CMD_SET_STEPS:
        dmSetSteps(ctx, d1, d2, d3);
        break;
    case CMD_SET_RANGE:
        dmSetRange(ctx, d1, d2);
        break;
    case CMD_SET_ROTATION:
        dmSetRotation(ctx, d1, d2, d3);
        break;
    case CMD_SET_SCALE:
        dmSetScale(ctx, d1, d2, d3);
        break;
    case CMD_SET_TRANSLATION:
        dmSetTranslation(ctx, d1, d2, d3);
        break;
    case CMD_RESET:
        dmReset(ctx, (double)width, (double)height);
        break;
    case CMD_FIT:
        dmFit(ctx, (double)width, (double)height);
        break;
    case CMD_PROJECT:
        dmProject(ctx, (double)width, (double)height);
        break;
    }
}

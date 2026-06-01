#include "decision_module.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define DEF_STEP      1.0
#define DEF_NORM_MIN  0.0
#define DEF_NORM_MAX  30.0
#define DEF_ROT_X     (-62.0)
#define DEF_ROT_Y     0.0
#define DEF_ROT_Z     (-28.0)

static void setDefaultParams(AppContext *ctx) {
    ctx->params.stepX = ctx->params.stepY = ctx->params.stepZ = DEF_STEP;
    ctx->params.rangeA = DEF_NORM_MIN;
    ctx->params.rangeB = DEF_NORM_MAX;
    ctx->params.scaleX = ctx->params.scaleY = ctx->params.scaleZ = 1.0;
    ctx->params.transX = ctx->params.transY = ctx->params.transZ = 0.0;
    ctx->rotation = surfaceRotationDeg(DEF_ROT_X, DEF_ROT_Y, DEF_ROT_Z);
}

static int reallocateBuffers(AppContext *ctx) {
    int pc = surfacePointCount(ctx->data.rows, ctx->data.cols);
    int sc = surfaceSegmentCount(ctx->data.rows, ctx->data.cols);
    if (sc < 1) sc = 1;

    free(ctx->base);
    free(ctx->segments);
    ctx->base = (Vec4 *)malloc((size_t)pc * sizeof(Vec4));
    ctx->segments = (Segment2D *)malloc((size_t)sc * sizeof(Segment2D));
    ctx->segmentCount = 0;
    return (ctx->base != nullptr && ctx->segments != nullptr);
}

void contextInit(AppContext *ctx) {
    ctx->data.values = nullptr;
    ctx->data.rows = 0;
    ctx->data.cols = 0;
    ctx->base = nullptr;
    ctx->segments = nullptr;
    ctx->segmentCount = 0;
    ctx->radius = 1.0;
    ctx->baseScale = 1.0;
    ctx->hasData = 0;
    ctx->lastError[0] = '\0';
    setDefaultParams(ctx);
}

void contextFree(AppContext *ctx) {
    surfaceDataFree(&ctx->data);
    free(ctx->base);
    ctx->base = nullptr;
    free(ctx->segments);
    ctx->segments = nullptr;
    ctx->segmentCount = 0;
    ctx->hasData = 0;
}

void dmLoadFile(AppContext *ctx, const char *path) {
    ctx->lastError[0] = '\0';
    SurfaceData nd;
    int line = 0, col = 0;
    CsvStatus st = surfaceLoadCsv(path, &nd, &line, &col);
    if (st != CSV_OK) {
        switch (st) {
        case CSV_ERR_OPEN:
            snprintf(ctx->lastError, sizeof(ctx->lastError),
                     "Не удалось открыть файл."); break;
        case CSV_ERR_EMPTY:
            snprintf(ctx->lastError, sizeof(ctx->lastError),
                     "Файл пуст или не содержит чисел."); break;
        case CSV_ERR_RAGGED:
            snprintf(ctx->lastError, sizeof(ctx->lastError),
                     "Строка %d: число столбцов отличается от первой строки.", line); break;
        case CSV_ERR_NOT_NUMBER:
            snprintf(ctx->lastError, sizeof(ctx->lastError),
                     "Строка %d, столбец %d: значение не является числом.", line, col); break;
        default:
            snprintf(ctx->lastError, sizeof(ctx->lastError),
                     "Недостаточно памяти для загрузки файла."); break;
        }
        return;
    }

    surfaceDataFree(&ctx->data);
    ctx->data = nd;
    ctx->hasData = 1;
    setDefaultParams(ctx);

    if (!reallocateBuffers(ctx)) {
        snprintf(ctx->lastError, sizeof(ctx->lastError),
                 "Недостаточно памяти для буферов геометрии.");
        ctx->hasData = 0;
        return;
    }
    ctx->radius = surfaceBuildBase(&ctx->data, &ctx->params, ctx->base);
    ctx->segmentCount = 0;
}

void dmSetSteps(AppContext *ctx, double stepX, double stepY, double stepZ) {
    ctx->lastError[0] = '\0';
    if (!ctx->hasData) {
        snprintf(ctx->lastError, sizeof(ctx->lastError), "Нет данных.");
        return;
    }
    if (!(stepX > 0.0) || !(stepY > 0.0) || !(stepZ > 0.0)) {
        snprintf(ctx->lastError, sizeof(ctx->lastError), "Шаг должен быть положительным числом.");
        return;
    }
    ctx->params.stepX = stepX;
    ctx->params.stepY = stepY;
    ctx->params.stepZ = stepZ;
    ctx->radius = surfaceBuildBase(&ctx->data, &ctx->params, ctx->base);
}

void dmSetRange(AppContext *ctx, double rangeA, double rangeB) {
    ctx->lastError[0] = '\0';
    if (!ctx->hasData) {
        snprintf(ctx->lastError, sizeof(ctx->lastError), "Нет данных.");
        return;
    }
    if (rangeA == rangeB) {
        snprintf(ctx->lastError, sizeof(ctx->lastError), "Границы нормировки не должны совпадать.");
        return;
    }
    ctx->params.rangeA = rangeA;
    ctx->params.rangeB = rangeB;
    ctx->radius = surfaceBuildBase(&ctx->data, &ctx->params, ctx->base);
}

void dmSetRotation(AppContext *ctx, double rotXDeg, double rotYDeg, double rotZDeg) {
    ctx->lastError[0] = '\0';
    ctx->rotation = surfaceRotationDeg(rotXDeg, rotYDeg, rotZDeg);
}

void dmSetScale(AppContext *ctx, double scaleX, double scaleY, double scaleZ) {
    ctx->lastError[0] = '\0';
    ctx->params.scaleX = scaleX;
    ctx->params.scaleY = scaleY;
    ctx->params.scaleZ = scaleZ;
}

void dmSetTranslation(AppContext *ctx, double transX, double transY, double transZ) {
    ctx->lastError[0] = '\0';
    ctx->params.transX = transX;
    ctx->params.transY = transY;
    ctx->params.transZ = transZ;
}

void dmReset(AppContext *ctx, double width, double height) {
    ctx->lastError[0] = '\0';
    ctx->rotation = surfaceRotationDeg(DEF_ROT_X, DEF_ROT_Y, DEF_ROT_Z);
    ctx->params.scaleX = ctx->params.scaleY = ctx->params.scaleZ = 1.0;
    ctx->params.transX = ctx->params.transY = ctx->params.transZ = 0.0;
    if (ctx->hasData && ctx->base)
        ctx->baseScale = surfaceFitScale(&ctx->data, ctx->base, ctx->rotation, width, height);
}

void dmFit(AppContext *ctx, double width, double height) {
    ctx->lastError[0] = '\0';
    if (ctx->hasData && ctx->base)
        ctx->baseScale = surfaceFitScale(&ctx->data, ctx->base, ctx->rotation, width, height);
}

void dmProject(AppContext *ctx, double width, double height) {
    ctx->lastError[0] = '\0';
    if (ctx->hasData && ctx->base && ctx->segments)
        ctx->segmentCount = surfaceProject(&ctx->data, ctx->base, ctx->rotation,
                                           &ctx->params, ctx->radius, ctx->baseScale,
                                           width, height, ctx->segments);
    else
        ctx->segmentCount = 0;
}

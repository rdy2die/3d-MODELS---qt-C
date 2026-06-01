#ifndef DECISION_MODULE_H
#define DECISION_MODULE_H

#include "app_context.h"

void dmLoadFile(AppContext *ctx, const char *path);
void dmSetSteps(AppContext *ctx, double stepX, double stepY, double stepZ);
void dmSetRange(AppContext *ctx, double rangeA, double rangeB);
void dmSetRotation(AppContext *ctx, double rotXDeg, double rotYDeg, double rotZDeg);
void dmSetScale(AppContext *ctx, double scaleX, double scaleY, double scaleZ);
void dmSetTranslation(AppContext *ctx, double transX, double transY, double transZ);
void dmReset(AppContext *ctx, double width, double height);
void dmFit(AppContext *ctx, double width, double height);
void dmProject(AppContext *ctx, double width, double height);

#endif

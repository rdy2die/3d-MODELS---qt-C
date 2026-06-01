#ifndef SURFACE_DATA_H
#define SURFACE_DATA_H

#include "matrix.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double *values;
    int rows;
    int cols;
} SurfaceData;

typedef struct {
    double stepX, stepY, stepZ;
    double rangeA, rangeB;
    double scaleX, scaleY, scaleZ;
    double transX, transY, transZ;
} SurfaceParams;

typedef struct { double x, y; } Point2D;
typedef struct { Point2D a, b; } Segment2D;

typedef enum {
    CSV_OK = 0,
    CSV_ERR_OPEN,
    CSV_ERR_EMPTY,
    CSV_ERR_RAGGED,
    CSV_ERR_NOT_NUMBER,
    CSV_ERR_MEMORY
} CsvStatus;

int surfacePointCount(int rows, int cols);
int surfaceSegmentCount(int rows, int cols);

CsvStatus surfaceLoadCsv(const char *path, SurfaceData *out, int *errLine, int *errCol);
void surfaceDataFree(SurfaceData *d);

double surfaceBuildBase(const SurfaceData *d, const SurfaceParams *p, Vec4 *base);

double surfaceFitScale(const SurfaceData *d, const Vec4 *base,
                         Matrix4 rotation, double width, double height);

int surfaceProject(const SurfaceData *d, const Vec4 *base, Matrix4 rotation,
                    const SurfaceParams *p, double radius, double baseScale,
                    double width, double height, Segment2D *outSegs);

Matrix4 surfaceRotationDeg(double rotXDeg, double rotYDeg, double rotZDeg);

#ifdef __cplusplus
}
#endif

#endif

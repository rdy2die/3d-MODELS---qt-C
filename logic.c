#include "surface_data.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>

#define DEG2RAD (3.14159265358979323846 / 180.0)
#define PERSPECTIVE_CAM_K 4.0
#define MIN_DEPTH_FRACTION 0.10
#define FIT_MARGIN 0.85

int surfacePointCount(int rows, int cols) {
    return rows * cols;
}

int surfaceSegmentCount(int rows, int cols) {
    int s = rows * (cols - 1) + (rows - 1) * cols;
    return (s > 0) ? s : 0;
}

static int isDelim(char c) {
    return (c == ',' || c == ';' || c == '\t');
}

static int lineIsBlank(const char *s, size_t len) {
    size_t i;
    for (i = 0; i < len; i++)
        if (!isspace((unsigned char)s[i]))
            return 0;
    return 1;
}

static CsvStatus parseLine(const char *line, size_t len,
                            double **values, int *count, int *badCol) {
    double *buf = NULL;
    int cap = 0, n = 0;
    size_t i = 0;

    while (i < len) {
        char token[128];
        size_t t = 0;
        char *endp = NULL;
        double v;

        while (i < len && isspace((unsigned char)line[i]) && !isDelim(line[i]))
            i++;
        while (i < len && !isDelim(line[i])) {
            if (t + 1 < sizeof(token))
                token[t++] = line[i];
            i++;
        }
        token[t] = '\0';
        while (t > 0 && isspace((unsigned char)token[t - 1]))
            token[--t] = '\0';

        if (t == 0) {
            free(buf);
            if (badCol) *badCol = n + 1;
            return CSV_ERR_NOT_NUMBER;
        }

        v = strtod(token, &endp);
        if (endp == token || *endp != '\0') {
            free(buf);
            if (badCol) *badCol = n + 1;
            return CSV_ERR_NOT_NUMBER;
        }

        if (n >= cap) {
            int newCap = (cap == 0) ? 16 : cap * 2;
            double *tmp = (double *)realloc(buf, (size_t)newCap * sizeof(double));
            if (!tmp) { free(buf); return CSV_ERR_MEMORY; }
            buf = tmp; cap = newCap;
        }
        buf[n++] = v;

        if (i < len && isDelim(line[i])) {
            i++;
            if (i >= len) {
                free(buf);
                if (badCol) *badCol = n + 1;
                return CSV_ERR_NOT_NUMBER;
            }
        }
    }

    *values = buf;
    *count = n;
    return CSV_OK;
}

CsvStatus surfaceLoadCsv(const char *path, SurfaceData *out, int *errLine, int *errCol) {
    FILE *f;
    char *text = NULL;
    long size;
    size_t readN, pos, start;
    double *data = NULL;
    int rows = 0, cols = 0, capRows = 0, lineNo = 0;
    CsvStatus st;

    out->values = NULL; out->rows = 0; out->cols = 0;

    f = fopen(path, "rb");
    if (!f) return CSV_ERR_OPEN;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return CSV_ERR_OPEN; }
    size = ftell(f);
    if (size < 0) { fclose(f); return CSV_ERR_OPEN; }
    rewind(f);

    text = (char *)malloc((size_t)size + 1);
    if (!text) { fclose(f); return CSV_ERR_MEMORY; }
    readN = fread(text, 1, (size_t)size, f);
    fclose(f);
    text[readN] = '\0';

    pos = 0;
    if (readN >= 3 &&
        (unsigned char)text[0] == 0xEF &&
        (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF)
        pos = 3;

    start = pos;
    while (pos <= readN) {
        if (pos == readN || text[pos] == '\n') {
            size_t lineLen = pos - start;
            const char *line = text + start;
            if (lineLen > 0 && line[lineLen - 1] == '\r')
                lineLen--;
            lineNo++;

            if (!lineIsBlank(line, lineLen)) {
                double *rowVals = NULL;
                int rowCount = 0, badCol = 0;

                st = parseLine(line, lineLen, &rowVals, &rowCount, &badCol);
                if (st != CSV_OK) {
                    if (errLine) *errLine = lineNo;
                    if (errCol) *errCol = badCol;
                    free(rowVals); free(data); free(text);
                    return st;
                }
                if (rows == 0) {
                    cols = rowCount;
                } else if (rowCount != cols) {
                    if (errLine) *errLine = lineNo;
                    if (errCol) *errCol = rowCount;
                    free(rowVals); free(data); free(text);
                    return CSV_ERR_RAGGED;
                }
                if (rows >= capRows) {
                    int newCap = (capRows == 0) ? 16 : capRows * 2;
                    double *tmp = (double *)realloc(
                        data, (size_t)newCap * (size_t)cols * sizeof(double));
                    if (!tmp) { free(rowVals); free(data); free(text); return CSV_ERR_MEMORY; }
                    data = tmp; capRows = newCap;
                }
                memcpy(data + (size_t)rows * (size_t)cols, rowVals,
                       (size_t)cols * sizeof(double));
                rows++;
                free(rowVals);
            }
            start = pos + 1;
        }
        pos++;
    }
    free(text);

    if (rows == 0 || cols == 0) { free(data); return CSV_ERR_EMPTY; }

    out->values = data;
    out->rows = rows;
    out->cols = cols;
    return CSV_OK;
}

void surfaceDataFree(SurfaceData *d) {
    if (!d) return;
    free(d->values);
    d->values = NULL;
    d->rows = 0;
    d->cols = 0;
}

double surfaceBuildBase(const SurfaceData *d, const SurfaceParams *p, Vec4 *base) {
    int n, i, j;
    double vmin, vmax, a, b;
    double minx, maxx, miny, maxy, minz, maxz, cx, cy, cz, dx, dy, dz, radius;

    if (!d->values || d->rows < 1 || d->cols < 1) return 1.0;
    n = d->rows * d->cols;

    vmin = vmax = d->values[0];
    for (i = 1; i < n; i++) {
        if (d->values[i] < vmin) vmin = d->values[i];
        if (d->values[i] > vmax) vmax = d->values[i];
    }
    a = p->rangeA; b = p->rangeB;

    for (i = 0; i < d->rows; i++) {
        for (j = 0; j < d->cols; j++) {
            int idx = i * d->cols + j;
            double v = d->values[idx];
            double norm = (vmax > vmin) ? a + (v - vmin) / (vmax - vmin) * (b - a)
                                        : (a + b) / 2.0;
            base[idx].x = (double)j * p->stepX;
            base[idx].y = norm * p->stepY;
            base[idx].z = (double)i * p->stepZ;
            base[idx].w = 1.0;
        }
    }

    minx = maxx = base[0].x;
    miny = maxy = base[0].y;
    minz = maxz = base[0].z;
    for (i = 1; i < n; i++) {
        if (base[i].x < minx) minx = base[i].x;
        if (base[i].x > maxx) maxx = base[i].x;
        if (base[i].y < miny) miny = base[i].y;
        if (base[i].y > maxy) maxy = base[i].y;
        if (base[i].z < minz) minz = base[i].z;
        if (base[i].z > maxz) maxz = base[i].z;
    }
    cx = (minx + maxx) / 2.0;
    cy = (miny + maxy) / 2.0;
    cz = (minz + maxz) / 2.0;
    for (i = 0; i < n; i++) {
        base[i].x -= cx;
        base[i].y -= cy;
        base[i].z -= cz;
    }

    dx = maxx - minx; dy = maxy - miny; dz = maxz - minz;
    radius = 0.5 * sqrt(dx * dx + dy * dy + dz * dz);
    if (radius < 1e-9) radius = 1.0;
    return radius;
}

double surfaceFitScale(const SurfaceData *d, const Vec4 *base,
                         Matrix4 rotation, double width, double height) {
    int n, i;
    double minx, maxx, miny, maxy, extX, extY, sx, sy, bscale;

    if (!base || d->rows < 1 || d->cols < 1) return 1.0;
    n = d->rows * d->cols;

    minx = maxx = miny = maxy = 0.0;
    for (i = 0; i < n; i++) {
        Vec4 w = matrixApply(rotation, base[i]);
        if (i == 0) { minx = maxx = w.x; miny = maxy = w.y; }
        else {
            if (w.x < minx) minx = w.x;
            if (w.x > maxx) maxx = w.x;
            if (w.y < miny) miny = w.y;
            if (w.y > maxy) maxy = w.y;
        }
    }
    extX = maxx - minx; extY = maxy - miny;
    if (extX < 1e-9) extX = 1.0;
    if (extY < 1e-9) extY = 1.0;
    sx = width / extX; sy = height / extY;
    bscale = FIT_MARGIN * ((sx < sy) ? sx : sy);
    if (!(bscale > 0.0)) bscale = 1.0;
    return bscale;
}

int surfaceProject(const SurfaceData *d, const Vec4 *base, Matrix4 rotation,
                    const SurfaceParams *p, double radius, double baseScale,
                    double width, double height, Segment2D *outSegs) {
    int n, i, j, k;
    Matrix4 scale, mv;
    double cx, cy, cam, minDepth, panX, panY;
    Vec4 tvec, tdir;
    Point2D *proj;

    if (!base || !outSegs || d->rows < 1 || d->cols < 1) return 0;
    n = d->rows * d->cols;

    scale = matrixScale(p->scaleX, p->scaleY, p->scaleZ);
    mv = matrixMultiply(rotation, scale);

    cx = width / 2.0; cy = height / 2.0;
    cam = radius * PERSPECTIVE_CAM_K;
    if (cam < 1e-6) cam = 1.0;
    minDepth = cam * MIN_DEPTH_FRACTION;

    tvec.x = p->transX; tvec.y = p->transY; tvec.z = p->transZ; tvec.w = 1.0;
    tdir = matrixApply(rotation, tvec);
    panX = baseScale * tdir.x;
    panY = baseScale * tdir.y;

    proj = (Point2D *)malloc((size_t)n * sizeof(Point2D));
    if (!proj) return 0;

    for (i = 0; i < n; i++) {
        Vec4 m = matrixApply(mv, base[i]);
        double denom = cam - m.z;
        double pf;
        if (denom < minDepth) denom = minDepth;
        pf = cam / denom;
        if (pf < 0.05) pf = 0.05;
        proj[i].x = cx + baseScale * m.x * pf + panX;
        proj[i].y = cy - baseScale * m.y * pf - panY;
    }

    k = 0;
    for (i = 0; i < d->rows; i++) {
        for (j = 0; j < d->cols; j++) {
            int idx = i * d->cols + j;
            if (j + 1 < d->cols) {
                outSegs[k].a = proj[idx];
                outSegs[k].b = proj[idx + 1];
                k++;
            }
            if (i + 1 < d->rows) {
                outSegs[k].a = proj[idx];
                outSegs[k].b = proj[idx + d->cols];
                k++;
            }
        }
    }
    free(proj);
    return k;
}

Matrix4 surfaceRotationDeg(double rotXDeg, double rotYDeg, double rotZDeg) {
    Matrix4 rx = matrixRotationX(rotXDeg * DEG2RAD);
    Matrix4 ry = matrixRotationY(rotYDeg * DEG2RAD);
    Matrix4 rz = matrixRotationZ(rotZDeg * DEG2RAD);
    return matrixMultiply(rz, matrixMultiply(ry, rx));
}

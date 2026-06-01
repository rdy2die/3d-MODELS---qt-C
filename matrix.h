#ifndef MATRIX_H
#define MATRIX_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double m[4][4];
} Matrix4;

typedef struct {
    double x, y, z, w;
} Vec4;

Matrix4 matrixIdentity(void);
Matrix4 matrixMultiply(Matrix4 a, Matrix4 b);
Vec4    matrixApply(Matrix4 a, Vec4 v);
Matrix4 matrixTranslation(double tx, double ty, double tz);
Matrix4 matrixScale(double sx, double sy, double sz);
Matrix4 matrixRotationX(double angleRad);
Matrix4 matrixRotationY(double angleRad);
Matrix4 matrixRotationZ(double angleRad);

#ifdef __cplusplus
}
#endif

#endif

#include "matrix.h"
#include <math.h>

Matrix4 matrixIdentity(void) {
    Matrix4 r;
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            r.m[i][j] = (i == j) ? 1.0 : 0.0;
    return r;
}

Matrix4 matrixMultiply(Matrix4 a, Matrix4 b) {
    Matrix4 r;
    int i, j, k;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++) {
            double sum = 0.0;
            for (k = 0; k < 4; k++)
                sum += a.m[i][k] * b.m[k][j];
            r.m[i][j] = sum;
        }
    return r;
}

Vec4 matrixApply(Matrix4 a, Vec4 v) {
    Vec4 r;
    r.x = a.m[0][0]*v.x + a.m[0][1]*v.y + a.m[0][2]*v.z + a.m[0][3]*v.w;
    r.y = a.m[1][0]*v.x + a.m[1][1]*v.y + a.m[1][2]*v.z + a.m[1][3]*v.w;
    r.z = a.m[2][0]*v.x + a.m[2][1]*v.y + a.m[2][2]*v.z + a.m[2][3]*v.w;
    r.w = a.m[3][0]*v.x + a.m[3][1]*v.y + a.m[3][2]*v.z + a.m[3][3]*v.w;
    return r;
}

Matrix4 matrixTranslation(double tx, double ty, double tz) {
    Matrix4 r = matrixIdentity();
    r.m[0][3] = tx; r.m[1][3] = ty; r.m[2][3] = tz;
    return r;
}

Matrix4 matrixScale(double sx, double sy, double sz) {
    Matrix4 r = matrixIdentity();
    r.m[0][0] = sx; r.m[1][1] = sy; r.m[2][2] = sz;
    return r;
}

Matrix4 matrixRotationX(double angleRad) {
    Matrix4 r = matrixIdentity();
    double c = cos(angleRad), s = sin(angleRad);
    r.m[1][1] = c; r.m[1][2] = -s; r.m[2][1] = s; r.m[2][2] = c;
    return r;
}

Matrix4 matrixRotationY(double angleRad) {
    Matrix4 r = matrixIdentity();
    double c = cos(angleRad), s = sin(angleRad);
    r.m[0][0] = c; r.m[0][2] = s; r.m[2][0] = -s; r.m[2][2] = c;
    return r;
}

Matrix4 matrixRotationZ(double angleRad) {
    Matrix4 r = matrixIdentity();
    double c = cos(angleRad), s = sin(angleRad);
    r.m[0][0] = c; r.m[0][1] = -s; r.m[1][0] = s; r.m[1][1] = c;
    return r;
}

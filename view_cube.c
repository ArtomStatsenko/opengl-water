#include "view_cube.h"
#include <math.h>

void view_cube_layout(ViewCube *cube, int width, int height) {
    cube->size = (int)fminf(118, .42f * fminf(width, height));
    if (cube->size < 54) cube->size = 0;
    cube->top = 10;
    cube->left = width - cube->size - 10;
}

// Intersect the same orthographic unit cube drawn by view_cube.frag.
bool view_cube_hit(const ViewCube *cube, double x, double y, vec3 direction) {
    direction[0] = direction[1] = direction[2] = 0;
    if (!cube->size) return false;
    float px = (float)((x-cube->left)/cube->size - .5) * 3.6f;
    float py = (float)(.5 - (y-cube->top)/cube->size) * 3.6f;
    if (fabsf(px) > 1.74f || fabsf(py) > 1.74f) return false;

    float depth = 10.f;
    vec3 origin;
    for (int axis = 0; axis < 3; ++axis) {
        const float *basis = cube->rotation[axis];
        origin[axis] = basis[0]*px + basis[1]*py;
        if (fabsf(basis[2]) > .00001f)
            depth = fminf(depth, (copysignf(1.f,basis[2])-origin[axis])/basis[2]);
    }
    vec3 hit;
    for (int axis = 0; axis < 3; ++axis) {
        hit[axis] = origin[axis] + depth*cube->rotation[axis][2];
        if (fabsf(hit[axis]) > 1.0001f) return false;
    }
    for (int axis = 0; axis < 3; ++axis)
        if (fabsf(hit[axis]) > .72f) direction[axis] = copysignf(1.f,hit[axis]);
    return true;
}

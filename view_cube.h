#pragma once
#include <linmath.h>
#include <stdbool.h>

// Logical window coordinates for input; rotation maps world directions into camera space.
typedef struct {
    int left, top, size;
    mat4x4 rotation;
} ViewCube;

void view_cube_layout(ViewCube *cube, int width, int height);
bool view_cube_hit(const ViewCube *cube, double x, double y, vec3 direction);
void render_view_cube(const ViewCube *cube, int width, int height, int pixel_width,
                      int pixel_height, const vec3 hover);

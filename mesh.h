#pragma once
#include <glad/gl.h>

typedef struct {
    GLuint vao, vertices, indices;
    GLsizei count;
} Mesh;

Mesh make_grid(int detail);
Mesh make_pool(void);
Mesh make_sphere(void);
void mesh_draw(Mesh mesh);

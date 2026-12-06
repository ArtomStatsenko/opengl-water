// Geometry adapted from Evan Wallace's LightGL (MIT).
#include "mesh.h"
#include <linmath.h>
#include <stdio.h>
#include <stdlib.h>

static Mesh upload(const vec3 *vertices, int vertex_count, const GLuint *indices, int count) {
    Mesh mesh = {.count = count};
    glGenVertexArrays(1, &mesh.vao);
    glBindVertexArray(mesh.vao);
    glGenBuffers(1, &mesh.vertices);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertices);
    glBufferData(GL_ARRAY_BUFFER, vertex_count * sizeof(vec3), vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glGenBuffers(1, &mesh.indices);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.indices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof(GLuint), indices, GL_STATIC_DRAW);
    return mesh;
}

void mesh_draw(Mesh mesh) {
    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.count, GL_UNSIGNED_INT, NULL);
}

Mesh make_grid(int detail) {
    int stride = detail + 1;
    vec3 *vertices = calloc(stride * stride, sizeof(vec3));
    GLuint *indices = malloc(detail * detail * 6 * sizeof(GLuint));
    if (!vertices || !indices) { fputs("Out of memory building grid\n", stderr); exit(1); }
    int count = 0;
    for (int y = 0; y <= detail; ++y) {
        for (int x = 0; x <= detail; ++x) {
            int i = x + stride * y;
            vertices[i][0] = 2.f * x / detail - 1.f;
            vertices[i][1] = 2.f * y / detail - 1.f;
            if (x == detail || y == detail) continue;
            GLuint cell[] = {i, i+1, i+stride, i+stride, i+1, i+stride+1};
            memcpy(indices + count, cell, sizeof(cell));
            count += 6;
        }
    }
    Mesh mesh = upload(vertices, stride * stride, indices, count);
    free(vertices);
    free(indices);
    return mesh;
}

static void octant(vec3 sign, int i) {
    for (int axis = 0; axis < 3; ++axis) sign[axis] = (i & (1 << axis)) ? 1.f : -1.f;
}

Mesh make_pool(void) {
    vec3 vertices[8];
    for (int i = 0; i < 8; ++i) octant(vertices[i], i);
    // The vertex shader flips Y; the omitted -Y face becomes the open top.
    const GLuint indices[] = {0,4,2, 2,4,6, 1,3,5, 5,3,7, 2,6,3, 3,6,7,
                              0,2,1, 1,2,3, 4,5,6, 6,5,7};
    return upload(vertices, 8, indices, 30);
}

Mesh make_sphere(void) {
    enum { detail = 10, per_octant = (detail+1)*(detail+2)/2 };
    vec3 vertices[8 * per_octant];
    GLuint indices[8 * detail * detail * 3];
    int count = 0, n = 0;
    for (int side = 0; side < 8; ++side) {
        vec3 sign;
        octant(sign, side);
        int previous_row = n;
        for (int i = 0; i <= detail; ++i) {
            int row = n;
            for (int j = 0; j <= detail-i; ++j) {
                vec3 point = {(float)i/detail, (float)j/detail, (float)(detail-i-j)/detail};
                for (int k = 0; k < 3; ++k)
                    point[k] = sign[k] * (point[k] + (point[k] - point[k]*point[k]) * .5f);
                vec3_norm(vertices[n++], point);
                if (!i) continue;
                int a = previous_row+j, b = row+j;
                GLuint cell[] = {a,a+1,b, b,a+1,b+1};
                int size = (j == detail-i) ? 3 : 6;
                for (int k = 0; k < size; k += 3) {
                    int flip = sign[0]*sign[1]*sign[2] > 0;
                    indices[count++] = cell[k];
                    indices[count++] = cell[k+1+flip];
                    indices[count++] = cell[k+2-flip];
                }
            }
            previous_row = row;
        }
    }
    return upload(vertices, n, indices, count);
}

#pragma once
#include <linmath.h>

typedef struct {
    mat4x4 mvp;
    vec3 eye, light, center;
    float radius;
    int fb_width, fb_height, scene_pixels, panel_pixels, panel_height;
} Scene;

void render_init(void);
void water_drop(float x, float z, float radius, float strength);
void water_displace(const vec3 previous, const Scene *scene);
void water_step(void);
void water_normals(void);
void render_caustics(const Scene *scene);
void render_frame(const Scene *scene);
float water_height(int x, int y);

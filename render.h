#pragma once
#include <linmath.h>

typedef struct {
    mat4x4 mvp;
    vec3 eye, light, center;
    vec2 tank_rotation;  // Cosine and sine of the pool's roll in world space.
    float radius;
    int fb_width, fb_height, scene_pixels, panel_pixels, panel_height;
} Scene;

void render_init(void);
void water_drop(float x, float z, float radius, float strength);
void water_update(const vec3 previous, const vec3 center, float radius, float dt, const vec2 acceleration);
void water_ripples(const vec3 previous, const vec3 center, float radius, float elapsed);
void water_normals(const Scene *scene);
void render_caustics(const Scene *scene);
void render_frame(const Scene *scene);
float water_height(int x, int y);
// Mean X velocity, surface height, and Z velocity around the sphere's waterline.
void water_at_sphere(vec4 sample, const vec3 center, float radius);

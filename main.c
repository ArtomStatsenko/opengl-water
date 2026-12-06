// Camera, sphere physics and picking adapted from WebGL Water by Evan Wallace (MIT).
#include "render.h"
#include "frame_pacing.h"
#include <glad/gl.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { IDLE, RIPPLE, MOVE_BALL, ORBIT } Drag;
static Scene scene = {.center = {-.4f, -.75f, .2f}, .radius = .25f, .light = {2.f/3, 2.f/3, -1.f/3}};
static vec3 previous = {-.4f, -.75f, .2f}, velocity, plane_normal, previous_hit;
static mat4x4 inverse_mvp;
static float pitch = -25.f, yaw = -200.5f;
static const float radians = .017453292519943295f;
static int scene_width, window_height;
static double last_x, last_y;
static Drag drag;
static bool paused, gravity, aiming_light;

static float clamp(float x, float low, float high) {
    return fmaxf(low, fminf(x, high));
}

static void camera(void) {
    mat4x4 view, projection, inverse_view;
    mat4x4_translate(view, 0, 0, -4);
    mat4x4_rotate_X(view, view, -pitch * radians);
    mat4x4_rotate_Y(view, view, -yaw * radians);
    mat4x4_translate_in_place(view, 0, .5f, 0);
    mat4x4_invert(inverse_view, view);
    vec3_dup(scene.eye, inverse_view[3]);
    mat4x4_perspective(projection, 45.f*radians, (float)scene.scene_pixels/scene.fb_height, .01f, 100.f);
    mat4x4_mul(scene.mvp, projection, view);
    mat4x4_invert(inverse_mvp, scene.mvp);
}

static bool layout(GLFWwindow *window) {
    int width;
    glfwGetWindowSize(window, &width, &window_height);
    glfwGetFramebufferSize(window, &scene.fb_width, &scene.fb_height);
    if (width < 2 || window_height < 1 || scene.fb_width < 2 || scene.fb_height < 1) return false;
    int panel = (int)fminf(300.f, fminf(width*.34f, window_height*.75f));
    scene_width = width-panel-panel/15;
    scene.scene_pixels = (int)lround((double)scene_width/width*scene.fb_width);
    scene.panel_pixels = (int)lround((double)panel/width*scene.fb_width);
    scene.panel_height = (int)lround((double)panel*4/3/window_height*scene.fb_height);
    camera();
    return true;
}

static void ray_for_pixel(vec3 ray, double x, double y) {
    vec4 clip = {(float)(2*x/scene_width-1), (float)(1-2*y/window_height), 0, 1}, world;
    mat4x4_mul_vec4(world, inverse_mvp, clip);
    for (int i = 0; i < 3; ++i) ray[i] = world[i]/world[3] - scene.eye[i];
    vec3_norm(ray, ray);
}

static void aim_light(void) {
    float theta = (90.f-yaw)*radians, phi = -pitch*radians;
    scene.light[0] = cosf(theta)*cosf(phi);
    scene.light[1] = sinf(phi);
    scene.light[2] = sinf(theta)*cosf(phi);
}

static void move_pointer(double x, double y) {
    vec3 ray, hit, offset;
    ray_for_pixel(ray, x, y);
    if (drag == RIPPLE && fabsf(ray[1]) > 1e-6f) {
        float t = -scene.eye[1]/ray[1];
        water_drop(scene.eye[0]+ray[0]*t, scene.eye[2]+ray[2]*t, .03f, .01f);
        if (paused) water_normals();
    } else if (drag == MOVE_BALL) {
        vec3_sub(offset, previous_hit, scene.eye);
        float denom = vec3_mul_inner(plane_normal, ray);
        if (fabsf(denom) < 1e-6f) return;
        vec3_scale(hit, ray, vec3_mul_inner(plane_normal, offset)/denom);
        vec3_add(hit, hit, scene.eye);
        vec3_sub(offset, hit, previous_hit);
        vec3_add(scene.center, scene.center, offset);
        for (int i = 0; i < 3; ++i)
            scene.center[i] = clamp(scene.center[i], scene.radius-1.f, i == 1 ? 10.f : 1.f-scene.radius);
        vec3_dup(previous_hit, hit);
    } else if (drag == ORBIT) {
        yaw -= (float)(x-last_x);
        pitch = clamp(pitch-(float)(y-last_y), -89.999f, 89.999f);
        camera();
        if (aiming_light) aim_light();
    }
    last_x = x;
    last_y = y;
}

static void start_drag(double x, double y) {
    if (x >= scene_width || x < 0 || y < 0 || y >= window_height) return;
    last_x = x;
    last_y = y;
    vec3 ray, offset;
    ray_for_pixel(ray, x, y);
    vec3_sub(offset, scene.eye, scene.center);
    float b = vec3_mul_inner(ray, offset);
    float discriminant = b*b - vec3_mul_inner(offset, offset) + scene.radius*scene.radius;
    if (discriminant > 0 && -b-sqrtf(discriminant) > 0) {
        drag = MOVE_BALL;
        vec3_scale(previous_hit, ray, -b-sqrtf(discriminant));
        vec3_add(previous_hit, previous_hit, scene.eye);
        ray_for_pixel(plane_normal, scene_width*.5, window_height*.5);
        memset(velocity, 0, sizeof(velocity));
        return;
    }
    if (fabsf(ray[1]) > 1e-6f) {
        float t = -scene.eye[1]/ray[1];
        if (t >= 0 && fabsf(scene.eye[0]+t*ray[0]) < 1 && fabsf(scene.eye[2]+t*ray[2]) < 1) {
            drag = RIPPLE;
            move_pointer(x, y);
            return;
        }
    }
    drag = ORBIT;
}

static void cursor(GLFWwindow *window, double x, double y) {
    if (drag != IDLE && layout(window)) move_pointer(x, y);
}

static void mouse(GLFWwindow *window, int button, int action, int mods) {
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    if (action == GLFW_RELEASE) { drag = IDLE; return; }
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (layout(window)) start_drag(x, y);
}

static void key(GLFWwindow *window, int code, int scancode, int action, int mods) {
    (void)scancode;
    (void)mods;
    if (code == GLFW_KEY_L) {
        aiming_light = action != GLFW_RELEASE;
        if (aiming_light) aim_light();
    }
    if (action != GLFW_PRESS) return;
    if (code == GLFW_KEY_SPACE) paused = !paused;
    if (code == GLFW_KEY_G) gravity = !gravity;
    if (code == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static void focus(GLFWwindow *window, int focused) {
    (void)window;
    if (!focused) { drag = IDLE; aiming_light = false; }
}

static void update(float dt) {
    if (dt > 1 || paused) return;
    if (gravity && drag != MOVE_BALL) {
        float submerged = clamp((scene.radius-scene.center[1])/(2*scene.radius), 0, 1);
        velocity[1] -= 4.f * dt * (1.f-1.1f*submerged);
        float damping = 1.f-submerged*dt*vec3_len(velocity);
        vec3_scale(velocity, velocity, damping);
        for (int i = 0; i < 3; ++i) scene.center[i] += dt*velocity[i];
        if (scene.center[1] < scene.radius-1.f) {
            scene.center[1] = scene.radius-1.f;
            velocity[1] = fabsf(velocity[1])*.7f;
        }
    }
    water_displace(previous, &scene);
    vec3_dup(previous, scene.center);
    water_step();
    water_step();
    water_normals();
}

static float random_coordinate(uint32_t *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return (float)(*seed >> 8) / 8388608.f - 1.f;
}

static void seed_water(uint32_t seed) {
    for (int i = 0; i < 20; ++i) {
        float x = random_coordinate(&seed);
        float z = random_coordinate(&seed);
        water_drop(x, z, .03f, (i & 1) ? .01f : -.01f);
    }
    water_normals();
}

static void draw(void) {
    render_caustics(&scene);
    render_frame(&scene);
}

static void pixel_for_point(const vec3 point, double *x, double *y) {
    vec4 world = {point[0], point[1], point[2], 1}, clip;
    mat4x4_mul_vec4(clip, scene.mvp, world);
    *x = (1+clip[0]/clip[3])*scene_width*.5;
    *y = (1-clip[1]/clip[3])*window_height*.5;
}

static bool check_frame(const char *path) {
    size_t stride = (size_t)scene.fb_width*3;
    unsigned char *pixels = malloc(stride*scene.fb_height);
    if (!pixels) return false;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, scene.fb_width, scene.fb_height, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    int cyan = 0;
    for (int y = 0; y < scene.fb_height; ++y) {
        for (int x = 0; x < scene.scene_pixels; ++x) {
            unsigned char *rgb = pixels+y*stride+x*3;
            if (rgb[1] > 50 && rgb[2] > 50 && rgb[0]+15 < rgb[1]) ++cyan;
        }
    }
    bool ok = cyan > scene.scene_pixels*scene.fb_height/25;
    if (path) {
        FILE *f = fopen(path, "wb");
        if (!f) { perror(path); free(pixels); return false; }
        fprintf(f, "P6\n%d %d\n255\n", scene.fb_width, scene.fb_height);
        for (int y = scene.fb_height-1; y >= 0; --y)
            if (fwrite(pixels+y*stride, 1, stride, f) != stride) ok = false;
        if (fclose(f)) ok = false;
    }
    free(pixels);
    return ok;
}

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Failed: %s\n", #expr); return 1; } } while (0)

static int self_test(GLFWwindow *window, const char *capture) {
    for (int i = 0; i < 20; ++i) update(1.f/60);
    draw();
    CHECK(check_frame(capture));
    key(window, GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    double x, y;
    pixel_for_point((vec3){0,0,0}, &x, &y);
    float before = water_height(128,128);
    start_drag(x, y);
    CHECK(drag == RIPPLE && water_height(128,128) > before+.008f);
    mouse(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0);
    float dropped = water_height(128,128);
    update(1.f/60);
    CHECK(water_height(128,128) == dropped);
    key(window, GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    update(1.f/60);
    CHECK(fabsf(water_height(128,128)-dropped) > .00001f);
    pixel_for_point(scene.center, &x, &y);
    start_drag(x, y);
    CHECK(drag == MOVE_BALL);
    cursor(window, x+30, y-25);
    CHECK(vec3_len(velocity) == 0 && scene.center[1] > previous[1]);
    mouse(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0);
    key(window, GLFW_KEY_G, 0, GLFW_PRESS, 0);
    float old_y = scene.center[1];
    update(1.f/60);
    CHECK(gravity && scene.center[1] != old_y);
    start_drag(2, 2);
    CHECK(drag == ORBIT);
    key(window, GLFW_KEY_L, 0, GLFW_PRESS, 0);
    float old_light = scene.light[1];
    cursor(window, 20, -58);
    CHECK(pitch > 0 && yaw < -200.5f && old_light != scene.light[1]);
    draw();
    CHECK(check_frame(NULL));
    key(window, GLFW_KEY_L, 0, GLFW_RELEASE, 0);
    CHECK(!aiming_light && glGetError() == GL_NO_ERROR);
    frame_pacing_start(window);
    glfwPostEmptyEvent();
    CHECK(frame_pacing_wait(true));
    frame_pacing_stop();
    printf("PASS: image above/below water, ripple, pause, ball drag, gravity, orbit and light (%s)\n",
           (const char *)glGetString(GL_RENDERER));
    return 0;
}

static void glfw_error(int code, const char *message) {
    fprintf(stderr, "GLFW %d: %s\n", code, message);
}

int main(int argc, char **argv) {
    bool testing = argc >= 2 && strcmp(argv[1], "--self-test") == 0;
    if ((!testing && argc > 1) || argc > 3) {
        fprintf(stderr, "Usage: %s [--self-test [frame.ppm]]\n", argv[0]);
        return 2;
    }
    glfwSetErrorCallback(glfw_error);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, testing ? GLFW_FALSE : GLFW_TRUE);
    GLFWwindow *window = glfwCreateWindow(1200, 720, "WebGL Water — Native OpenGL", NULL, NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        fputs("Cannot load OpenGL\n", stderr);
        glfwTerminate();
        return 1;
    }
    if (testing) glfwSwapInterval(0);
    glfwSetKeyCallback(window, key);
    glfwSetCursorPosCallback(window, cursor);
    glfwSetMouseButtonCallback(window, mouse);
    glfwSetWindowFocusCallback(window, focus);
    render_init();
    seed_water(testing ? 1u : (uint32_t)time(NULL));
    int result = 0;
    if (testing) {
        result = layout(window) ? self_test(window, argc == 3 ? argv[2] : NULL) : 1;
    } else {
        frame_pacing_start(window);
        double previous_time = glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            bool idle = paused || glfwGetWindowAttrib(window, GLFW_ICONIFIED);
            if (!frame_pacing_wait(idle)) continue;
            if (idle) previous_time = glfwGetTime();
            if (glfwWindowShouldClose(window)) break;
            if (!layout(window) || glfwGetWindowAttrib(window, GLFW_ICONIFIED)) continue;
            double now = glfwGetTime();
            update((float)(now-previous_time));
            previous_time = now;
            draw();
            glfwSwapBuffers(window);
        }
        frame_pacing_stop();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}

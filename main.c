// Camera, sphere physics and picking adapted from WebGL Water by Evan Wallace (MIT).
#include "render.h"
#include "view_cube.h"
#include "frame_pacing.h"
#include <glad/gl.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { IDLE, RIPPLE, MOVE_BALL, ORBIT, CUBE_PRESS, CUBE_ORBIT } Drag;
static Scene scene = {.center = {-.4f, 0.f, .2f}, .radius = .25f, .light = {2.f/3, 2.f/3, -1.f/3},
                      .tank_rotation = {1, 0}};
static vec3 previous = {-.4f, 0.f, .2f}, velocity, plane_normal, previous_hit;
static mat4x4 inverse_mvp;
static float towDip;
static float pitch = -25.f, yaw = -200.5f;
static const float radians = .017453292519943295f;
static float tank_roll, tank_x, tank_speed;
static float water_sample_in;
static int tilt_input, slide_input;
static int scene_width, window_height;
static double last_x, last_y;
static Drag drag;
static ViewCube cube;
static vec3 pressed_direction;
static bool paused, gravity, aiming_light;

static float clamp(float x, float low, float high) {
    return fmaxf(low, fminf(x, high));
}

static void camera(void) {
    mat4x4 view, projection, inverse_view;
    mat4x4_translate(view, 0, 0, -4);
    mat4x4_identity(cube.rotation);
    mat4x4_rotate_X(cube.rotation, cube.rotation, -pitch * radians);
    mat4x4_rotate_Y(cube.rotation, cube.rotation, -yaw * radians);
    mat4x4_mul(view, view, cube.rotation);
    mat4x4_translate_in_place(view, tank_x, .5f, 0);
    mat4x4_rotate_Z(view, view, tank_roll);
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
    view_cube_layout(&cube, scene_width, window_height);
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
    if (drag == CUBE_PRESS) {
        if (hypot(x-last_x, y-last_y) < 4.) return;
        drag = CUBE_ORBIT;
    }
    vec3 ray, hit, offset;
    ray_for_pixel(ray, x, y);
    if (drag == RIPPLE && fabsf(ray[1]) > 1e-6f) {
        float t = -scene.eye[1]/ray[1];
        water_drop(scene.eye[0]+ray[0]*t, scene.eye[2]+ray[2]*t, .03f, .01f);
        if (paused) water_normals(&scene);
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
        if (paused) water_normals(&scene);
    } else if (drag == ORBIT || drag == CUBE_ORBIT) {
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
    if (view_cube_hit(&cube, x, y, pressed_direction)) {
        drag = CUBE_PRESS;
        return;
    }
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

static void finish_drag(double x, double y) {
    if (drag == CUBE_PRESS && hypot(x-last_x,y-last_y) < 4.) {
        vec3 dir;
        vec3_norm(dir, pressed_direction);
        yaw = dir[0] || dir[2] ? atan2f(dir[0], dir[2])/radians : 0;
        pitch = -asinf(clamp(dir[1],-1,1))/radians;
        camera();
        if (aiming_light) aim_light();
    }
    drag = IDLE;
}

static void mouse(GLFWwindow *window, int button, int action, int mods) {
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (action == GLFW_RELEASE) { finish_drag(x, y); return; }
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
    if (code == GLFW_KEY_G) {
        gravity = !gravity;
        water_sample_in = 0;
        memset(velocity, 0, sizeof(velocity));
    }
    if (code == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static void focus(GLFWwindow *window, int focused) {
    (void)window;
    if (!focused) { drag = IDLE; aiming_light = false; }
}

static void move_tank(float dt, vec2 acceleration) {
    tank_roll += (tilt_input*5.f*radians - tank_roll) * -expm1f(-4.f*dt);
    float ax = 16.f*(slide_input*.09f - tank_x) - 8.f*tank_speed;
    tank_x += (tank_speed + .5f*ax*dt)*dt;
    tank_speed += ax*dt;
    float c = cosf(tank_roll), s = sinf(tank_roll);
    scene.tank_rotation[0] = c;
    scene.tank_rotation[1] = s;
    // Rotate world gravity minus the tank's translational acceleration into the grid.
    acceleration[0] = -7.f*s - ax*c;
    acceleration[1] = -7.f*c + ax*s;
}

static void float_sphere(float dt, const vec2 acceleration) {
    static vec4 water;
    water_sample_in -= dt;
    if (water_sample_in <= 0) {
        water_at_sphere(water, scene.center, scene.radius);
        water_sample_in = 1.f/30;
    }
    float depth = clamp(.5f + (water[1]-scene.center[1])/(2*scene.radius), 0, 1);
    float immersed_volume = depth*depth*(3.f-2.f*depth);
    // A half-submerged sphere displaces its own weight at rest.
    float weight = 1.f-2.f*immersed_volume;
    velocity[0] += acceleration[0]*weight*dt;
    velocity[1] += acceleration[1]*weight*dt;
    float drag_fraction = -expm1f(-7.f*immersed_volume*dt);
    velocity[0] += (water[0]-velocity[0])*drag_fraction;
    velocity[2] += (water[2]-velocity[2])*drag_fraction;
    velocity[1] *= 1.f-drag_fraction;
    for (int i=0; i<3; ++i) {
        scene.center[i] += dt*velocity[i];
        if (scene.center[i] < scene.radius-1.f) {
            scene.center[i] = scene.radius-1.f;
            velocity[i] = fabsf(velocity[i])*.5f;
        } else if (i != 1 && scene.center[i] > 1.f-scene.radius) {
            scene.center[i] = 1.f-scene.radius;
            velocity[i] = -fabsf(velocity[i])*.5f;
        }
    }
}

static void tow_sphere(float dt) {
    // A surface-towed sphere rides lower at speed (KAUST Fig. 3b-d).
    const float vx = (scene.center[0]-previous[0])/dt, vz = (scene.center[2]-previous[2])/dt;
    const float restY = scene.center[1] + towDip;
    const float atSurface = clamp(1.f-fabsf(restY)/scene.radius, 0.f, 1.f);
    const float froudeSquared = (vx*vx + vz*vz)/(7.f*scene.radius);
    const float targetDip = scene.radius * atSurface * fminf(.34f, .30f*froudeSquared);
    towDip += (targetDip-towDip) * (1.f-expf(-dt/.12f));
    scene.center[1] = fmaxf(scene.radius-1.f, restY-towDip);
}

static void update(float dt) {
    if (dt <= 0 || dt > 1 || paused) return;
    // The explicit pressure step on a 256-square pool needs short, bounded timesteps.
    float elapsed = fminf(dt, .05f);
    vec2 acceleration;
    move_tank(elapsed, acceleration);
    if (gravity && drag != MOVE_BALL) {
        towDip = 0;
        float_sphere(elapsed, acceleration);
    } else {
        water_sample_in = 0;
        tow_sphere(dt);
    }
    int steps = (int)ceilf(elapsed * 340.f);
    vec3 start, end;
    vec3_dup(start, previous);
    for (int i = 1; i <= steps; ++i) {
        float t = (float)i / steps;
        for (int axis = 0; axis < 3; ++axis)
            end[axis] = previous[axis] + t * (scene.center[axis] - previous[axis]);
        water_update(start, end, scene.radius, elapsed / steps, acceleration);
        vec3_dup(start, end);
    }
    water_ripples(previous, scene.center, scene.radius, elapsed);
    vec3_dup(previous, scene.center);
    water_normals(&scene);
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
    water_normals(&scene);
}

static void draw(void) {
    render_caustics(&scene);
    render_frame(&scene);
}

static void draw_view_cube(GLFWwindow *window) {
    double x, y;
    vec3 hover = {0,0,0};
    glfwGetCursorPos(window, &x, &y);
    if (drag == IDLE || drag == CUBE_PRESS) view_cube_hit(&cube, x, y, hover);
    render_view_cube(&cube, scene_width, window_height, scene.scene_pixels, scene.fb_height, hover);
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

static int test_view_cube(GLFWwindow *window) {
    const float saved_yaw = yaw, saved_pitch = pitch;
    const double cx = cube.left + .5*cube.size, cy = cube.top + .5*cube.size, scale = cube.size/3.6;
    const float height = water_height(128,128);
    vec3 sphere;
    vec3_dup(sphere, scene.center);
    // Project a selectable point for every face, edge and corner into logical window coordinates.
    for (int x = -1; x <= 1; ++x) for (int y = -1; y <= 1; ++y) for (int z = -1; z <= 1; ++z) {
        if (!x && !y && !z) continue;
        vec3 direction = {(float)x,(float)y,(float)z};
        vec3 unit;
        vec3_norm(unit,direction);
        yaw = atan2f(unit[0],unit[2])/radians + 7;
        pitch = clamp(-asinf(unit[1])/radians + 8, -84,84);
        camera();
        vec4 point = {.85f*x,.85f*y,.85f*z,0}, screen;
        int face = x ? 0 : (y ? 1 : 2);
        point[face] = direction[face];
        mat4x4_mul_vec4(screen,cube.rotation,point);
        double mx = cx + scale*screen[0], my = cy - scale*screen[1];
        start_drag(mx,my);
        CHECK(drag == CUBE_PRESS && pressed_direction[0] == x && pressed_direction[1] == y && pressed_direction[2] == z);
        finish_drag(mx,my);
        vec3 eye = {scene.eye[0],scene.eye[1]+.5f,scene.eye[2]};
        vec3_norm(eye,eye);
        CHECK(vec3_mul_inner(eye,unit) > .9999f);
    }
    yaw = pitch = 0;
    camera();
    // Background around the cube stays available for scene gestures.
    vec3 direction;
    CHECK(!view_cube_hit(&cube,cx,cy-1.4*scale,direction));
    start_drag(cx,cy-1.4*scale);
    CHECK(drag == ORBIT);
    finish_drag(cx,cy-1.4*scale);
    // Re-selecting the front face keeps the front view.
    start_drag(cx,cy);
    finish_drag(cx+1,cy+1);
    CHECK(yaw == 0 && pitch == 0);
    start_drag(cx,cy);
    cursor(window,cx+20,cy+15);
    CHECK(drag == CUBE_ORBIT && yaw < -19 && pitch < -14);
    float dragged_yaw = yaw;
    finish_drag(cx+20,cy+15);
    CHECK(drag == IDLE && yaw == dragged_yaw);
    start_drag(cx,cy);
    focus(window,GLFW_FALSE);
    finish_drag(cx,cy);
    CHECK(yaw == dragged_yaw && water_height(128,128) == height);
    CHECK(scene.center[0] == sphere[0] && scene.center[1] == sphere[1] && scene.center[2] == sphere[2]);
    yaw = saved_yaw; pitch = saved_pitch;
    camera();
    return 0;
}

static int self_test(GLFWwindow *window, const char *capture) {
    for (int i = 0; i < 20; ++i) update(1.f/60);
    draw();
    draw_view_cube(window);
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
    CHECK(test_view_cube(window) == 0);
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

#include "wake_appearance_test.h"

static int dry_cap_pixels(void) {
    unsigned char pixels[9*9*3];
    glReadPixels(scene.scene_pixels/2-4, scene.fb_height/2-4, 9, 9,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels);
    int dry = 0;
    for (size_t i=0; i<sizeof(pixels); i+=3)
        if (pixels[i]>75 && abs((int)pixels[i]-pixels[i+2])<14) ++dry;
    return dry;
}

static int waterline_test(GLFWwindow *window) {
    pitch = -90.f;
    yaw = 0;
    vec3_dup(scene.center,(vec3){0,-.21f,0});
    CHECK(layout(window));
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    // An isolated grid peak inside the solid must not split its exposed white cap.
    water_drop(0,0,.055f,.16f);
    water_normals(&scene);
    draw();
    CHECK(dry_cap_pixels()==81);
    // A broad crest that reaches the sphere from outside does cover the cap.
    water_drop(0,0,.70f,.19f);
    water_normals(&scene);
    draw();
    CHECK(dry_cap_pixels()<5 && glGetError()==GL_NO_ERROR);
    return 0;
}

static int slosh_test(GLFWwindow *window) {
    CHECK(layout(window));
    previous[1] = scene.center[1] = 1.f;
    slide_input = 1;
    for (int i = 0; i < 9; ++i) update(1.f/30);
    CHECK(water_height(8,128) > .005f && water_height(247,128) < -.005f);

    // Hold the translated tank still and watch a single gauge cross its rest level.
    for (int i = 0; i < 60; ++i) update(1.f/30);
    CHECK(fabsf(tank_speed) < .001f);
    float low = 1, high = -1;
    for (int i = 0; i < 120; ++i) {
        update(1.f/30);
        if (i % 5 == 0) {
            float h = water_height(8,128);
            low = fminf(low, h);
            high = fmaxf(high, h);
        }
    }
    CHECK(low < -.002f && high > .002f);
    slide_input = 0;
    tilt_input = 1;
    for (int i = 0; i < 450; ++i) update(1.f/30);
    float slope = (water_height(224,128) - water_height(31,128)) / (193.f/128.f);
    float world_angle = (tank_roll + atanf(slope))/radians;
    CHECK(fabsf(tank_roll/radians - 5.f) < .01f && fabsf(world_angle) < .3f);
    float mean = 0;
    for (int x = 8; x < 256; x += 16) mean += water_height(x,128)/16.f;
    CHECK(fabsf(mean) < .001f);
    camera();
    draw();
    CHECK(check_frame(NULL) && glGetError() == GL_NO_ERROR);
    printf("Slosh: gauge range %.4f to %.4f after stop, tank %.2f deg, water %.2f deg to horizon\n",
           low, high, tank_roll/radians, world_angle);
    return 0;
}

static int floating_ball_test(GLFWwindow *window) {
    CHECK(layout(window));
    key(window, GLFW_KEY_G, 0, GLFW_PRESS, 0);
    vec3 rest;
    vec3_dup(rest,scene.center);
    for (int i=0; i<24; ++i) update(1.f/120);
    CHECK(vec3_len(velocity)<.0001f);

    // A wave arriving diagonally in a level pool must lift and carry the ball.
    water_drop(-.88f,-.28f,.21f,.14f);
    float lift=0, drift_x=0, drift_z=0;
    for (int i=0; i<180; ++i) {
        update(1.f/120);
        lift=fmaxf(lift,scene.center[1]-rest[1]);
        drift_x=fmaxf(drift_x,scene.center[0]-rest[0]);
        drift_z=fmaxf(drift_z,scene.center[2]-rest[2]);
    }
    printf("Level-pool wave: lift %.4f, drift x %.4f z %.4f\n",lift,drift_x,drift_z);
    CHECK(lift>.005f && drift_x>.005f && drift_z>.005f);

    float high=-1,low=1,fastest=0,slowest=0;
    double height_agreement=0, flow_agreement=0;
    for (int i=0; i<840; ++i) {
        tilt_input=i<180;
        update(1.f/120);
        CHECK(fabsf(scene.center[0])<=1.f-scene.radius && fabsf(scene.center[2])<=1.f-scene.radius);
        if (i>=330 && i%6==0) {
            vec4 sample;
            water_at_sphere(sample,scene.center,scene.radius);
            high=fmaxf(high,scene.center[1]);
            low=fminf(low,scene.center[1]);
            fastest=fmaxf(fastest,velocity[0]);
            slowest=fminf(slowest,velocity[0]);
            height_agreement+=sample[1]*scene.center[1];
            flow_agreement+=sample[0]*velocity[0];
        }
    }
    printf("After rocking: y %.4f to %.4f, vx %.4f to %.4f\n",low,high,slowest,fastest);
    CHECK(low<-.005f && high>.005f && slowest<-.015f && fastest>.015f);
    CHECK(height_agreement>0 && flow_agreement>0);
    key(window, GLFW_KEY_G, 0, GLFW_PRESS, 0);
    vec3_dup(rest,scene.center);
    for (int i=0; i<36; ++i) update(1.f/120);
    CHECK(!gravity && !memcmp(rest,scene.center,sizeof(rest)) && glGetError()==GL_NO_ERROR);
    return 0;
}

int main(int argc, char **argv) {
    bool testing = (argc == 2 || argc == 3) && !strcmp(argv[1], "--self-test");
    bool slosh = argc == 2 && !strcmp(argv[1], "--slosh-test");
    bool waterline = argc == 2 && !strcmp(argv[1], "--waterline-test");
    bool floating = argc == 2 && !strcmp(argv[1], "--floating-ball-test");
    bool wake_test = (argc == 3 || argc == 4) && !strcmp(argv[1], "--wake-test") &&
                     (!strcmp(argv[2], "slow") || !strcmp(argv[2], "fast"));
    bool test_mode = testing || wake_test || slosh || floating || waterline;
    if (argc > 1 && !test_mode) {
        fprintf(stderr, "Usage: %s [--self-test [frame.ppm] | --wake-test slow|fast [frame.ppm] | --slosh-test | --floating-ball-test | --waterline-test]\n", argv[0]);
        return 2;
    }
    glfwSetErrorCallback(glfw_error);
#ifdef __APPLE__
    if (wake_test) glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, GLFW_FALSE);
#endif
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, test_mode ? GLFW_FALSE : GLFW_TRUE);
    GLFWwindow *window = glfwCreateWindow(1200, 720, "OpenGL Water – View Cube", NULL, NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        fputs("Cannot load OpenGL\n", stderr);
        glfwTerminate();
        return 1;
    }
    if (test_mode) glfwSwapInterval(0);
    glfwSetKeyCallback(window, key);
    glfwSetCursorPosCallback(window, cursor);
    glfwSetMouseButtonCallback(window, mouse);
    glfwSetWindowFocusCallback(window, focus);
    render_init();
    if (testing || !test_mode) seed_water(testing ? 1u : (uint32_t)time(NULL));
    int result = 0;
    if (waterline) {
        result = waterline_test(window);
    } else if (floating) {
        result = floating_ball_test(window);
    } else if (slosh) {
        result = slosh_test(window);
    } else if (wake_test) {
        result = wake_appearance_test(window, !strcmp(argv[2], "fast"), argc == 4 ? argv[3] : NULL);
    } else if (testing) {
        result = layout(window) ? self_test(window, argc == 3 ? argv[2] : NULL) : 1;
    } else {
        frame_pacing_start(window);
        double previous_time = glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            bool idle = paused || glfwGetWindowAttrib(window, GLFW_ICONIFIED);
            if (!frame_pacing_wait(idle)) continue;
            if (idle) previous_time = glfwGetTime();
            if (glfwWindowShouldClose(window)) break;
            if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) continue;
            double now = glfwGetTime();
            tilt_input = glfwGetKey(window, GLFW_KEY_LEFT) - glfwGetKey(window, GLFW_KEY_RIGHT);
            slide_input = glfwGetKey(window, GLFW_KEY_D) - glfwGetKey(window, GLFW_KEY_A);
            update((float)(now-previous_time));
            previous_time = now;
            if (!layout(window)) continue;
            draw();
            draw_view_cube(window);
            glfwSwapBuffers(window);
        }
        frame_pacing_stop();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}

// WebGL Water, adapted from Evan Wallace's MIT-licensed renderer and simulation.
#define GLAD_GL_IMPLEMENTATION
#include "mesh.h"
#include "view_cube.h"
#include "render.h"
#include "resources.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <jpeglib.h>

enum { WATER_SIZE = 256, CAUSTIC_SIZE = 1024 };
static Mesh quad, surface, pool, ball;
static GLuint cube_program, cube_labels;
static GLint cube_rotation, cube_hover;
static GLuint framebuffer, state[2], current, normal_map, caustics, tiles, sky, help;
static GLuint drop_program, step_program, normal_program, displace_program;
static GLuint ripple_program, fine_state[2], fine_index;
static GLuint float_program, float_sample;
static GLuint pool_program, surface_program[2], ball_program, caustic_program, help_program;

static GLuint compile(GLenum stage, const char *label, const char *common,
                      const char *defines, const char *source) {
    const char *parts[] = {"#version 150\n", defines, stage == GL_VERTEX_SHADER
        ? "in vec3 vertex; uniform mat4 mvp;\n" : "out vec4 color;\n", common, source};
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 5, parts, NULL);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "%s (%s): %s\n", label, stage == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
        exit(1);
    }
    return shader;
}

static GLuint program(const char *label, const char *vs, const char *fs,
                      const char *vs_common, const char *fs_common, const char *defines) {
    GLuint vert = compile(GL_VERTEX_SHADER, label, vs_common, defines, vs);
    GLuint frag = compile(GL_FRAGMENT_SHADER, label, fs_common, defines, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, vert);
    glAttachShader(p, frag);
    glBindAttribLocation(p, 0, "vertex");
    glLinkProgram(p);
    glDeleteShader(vert);
    glDeleteShader(frag);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(p, sizeof(log), NULL, log);
        fprintf(stderr, "%s (link): %s\n", label, log);
        exit(1);
    }
    glUseProgram(p);
    glUniform1i(glGetUniformLocation(p, "tiles"), 1);
    glUniform1i(glGetUniformLocation(p, "sky"), 2);
    glUniform1i(glGetUniformLocation(p, "causticTex"), 3);
    glUniform2f(glGetUniformLocation(p, "delta"), 1.f/WATER_SIZE, 1.f/WATER_SIZE);
    return p;
}

static GLuint texture(GLenum target, GLint wrap) {
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(target, id);
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, wrap);
    if (target == GL_TEXTURE_CUBE_MAP) glTexParameteri(target, GL_TEXTURE_WRAP_R, wrap);
    return id;
}

static void upload_jpeg(GLenum target, const unsigned char *data, size_t size) {
    struct jpeg_decompress_struct jpeg;
    struct jpeg_error_mgr error;
    jpeg.err = jpeg_std_error(&error);
    jpeg_create_decompress(&jpeg);
    jpeg_mem_src(&jpeg, data, (unsigned long)size);
    jpeg_read_header(&jpeg, TRUE);
    jpeg.out_color_space = JCS_RGB;
    jpeg_start_decompress(&jpeg);
    size_t stride = jpeg.output_width * 3;
    unsigned char *rgb = malloc(stride * jpeg.output_height);
    if (!rgb) { fputs("Out of memory loading texture\n", stderr); exit(1); }
    while (jpeg.output_scanline < jpeg.output_height) {
        // Match UNPACK_FLIP_Y_WEBGL for both the pool tiles and cubemap.
        JSAMPROW row = rgb + (jpeg.output_height - 1 - jpeg.output_scanline) * stride;
        jpeg_read_scanlines(&jpeg, &row, 1);
    }
    glTexImage2D(target, 0, GL_RGB8, (GLsizei)jpeg.output_width, (GLsizei)jpeg.output_height,
                 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    free(rgb);
    jpeg_finish_decompress(&jpeg);
    jpeg_destroy_decompress(&jpeg);
}

static void target(GLuint tex, int size) {
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glViewport(0, 0, size, size);
}

static GLuint render_texture(GLint format, int size) {
    GLuint tex = texture(GL_TEXTURE_2D, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, format, size, size, 0, GL_RGBA, GL_FLOAT, NULL);
    target(tex, size);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fputs("Cannot render to the water or caustics texture\n", stderr);
        exit(1);
    }
    const GLfloat zero[4] = {0};
    glClearBufferfv(GL_COLOR, 0, zero);
    return tex;
}

void render_init(void) {
    quad = make_grid(1);
    surface = make_grid(200);
    pool = make_pool();
    ball = make_sphere();

    drop_program = program("drop", pass_vert, drop_frag, "", "", "");
    step_program = program("waves", pass_vert, step_frag, "", section_glsl, "");
    ripple_program = program("dispersive waterline waves", pass_vert, ripples_frag, "", section_glsl, "");
    normal_program = program("normals", pass_vert, normal_frag, "", "", "");
    float_program = program("sphere water sample", pass_vert, float_sample_frag, "", "", "");
    glUniform1i(glGetUniformLocation(float_program, "fineState"), 1);
    displace_program = program("displacement", pass_vert, displace_frag, "", section_glsl, "");
    surface_program[0] = program("surface", surface_vert, surface_frag, "", scene_glsl, "");
    surface_program[1] = program("underwater", surface_vert, surface_frag, "", scene_glsl, "#define UNDERWATER\n");
    pool_program = program("pool", pool_vert, pool_frag, scene_glsl, scene_glsl, "");
    ball_program = program("ball", ball_vert, ball_frag, scene_glsl, scene_glsl, "");
    caustic_program = program("caustics", caustics_vert, caustics_frag, scene_glsl, scene_glsl, "");
    help_program = program("help", pass_vert,
        "in vec2 coord; uniform sampler2D panel; void main() { color = texture(panel, coord); }", "", "", "");

    cube_program = program("view cube", pass_vert, view_cube_frag, "", "", "");
    cube_rotation = glGetUniformLocation(cube_program, "rotation");
    cube_hover = glGetUniformLocation(cube_program, "hover");
    cube_labels = texture(GL_TEXTURE_2D, GL_CLAMP_TO_EDGE);
    upload_jpeg(GL_TEXTURE_2D, view_cube_labels_jpg, sizeof(view_cube_labels_jpg));
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

    glGenFramebuffers(1, &framebuffer);
    state[0] = render_texture(GL_RGBA32F, WATER_SIZE);
    state[1] = render_texture(GL_RGBA32F, WATER_SIZE);
    float_sample = render_texture(GL_RGBA32F, 1);
    for (int i = 0; i < 2; i++) {
        fine_state[i] = render_texture(GL_RG32F, WATER_SIZE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    }
    normal_map = render_texture(GL_RGBA32F, WATER_SIZE);
    caustics = render_texture(GL_RGBA8, CAUSTIC_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    tiles = texture(GL_TEXTURE_2D, GL_REPEAT);
    upload_jpeg(GL_TEXTURE_2D, tiles_jpg, sizeof(tiles_jpg));
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    sky = texture(GL_TEXTURE_CUBE_MAP, GL_CLAMP_TO_EDGE);
    upload_jpeg(GL_TEXTURE_CUBE_MAP_POSITIVE_X, xpos_jpg, sizeof(xpos_jpg));
    upload_jpeg(GL_TEXTURE_CUBE_MAP_NEGATIVE_X, xneg_jpg, sizeof(xneg_jpg));
    upload_jpeg(GL_TEXTURE_CUBE_MAP_POSITIVE_Y, ypos_jpg, sizeof(ypos_jpg));
    upload_jpeg(GL_TEXTURE_CUBE_MAP_NEGATIVE_Y, ypos_jpg, sizeof(ypos_jpg));
    upload_jpeg(GL_TEXTURE_CUBE_MAP_POSITIVE_Z, zpos_jpg, sizeof(zpos_jpg));
    upload_jpeg(GL_TEXTURE_CUBE_MAP_NEGATIVE_Z, zneg_jpg, sizeof(zneg_jpg));
    help = texture(GL_TEXTURE_2D, GL_CLAMP_TO_EDGE);
    upload_jpeg(GL_TEXTURE_2D, help_jpg, sizeof(help_jpg));
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glClearColor(0, 0, 0, 1);
}

static void bind_texture(int unit, GLenum type, GLuint tex) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(type, tex);
}

static void advance(void) {
    target(state[1-current], WATER_SIZE);
    bind_texture(0, GL_TEXTURE_2D, state[current]);
    mesh_draw(quad);
    current = 1-current;
}

void water_drop(float x, float z, float radius, float strength) {
    glUseProgram(drop_program);
    glUniform2f(glGetUniformLocation(drop_program, "center"), x, z);
    glUniform1f(glGetUniformLocation(drop_program, "radius"), radius);
    glUniform1f(glGetUniformLocation(drop_program, "strength"), strength);
    advance();
}

void water_update(const vec3 previous, const vec3 center, float radius, float dt, const vec2 acceleration) {
    const GLuint passes[] = {displace_program, step_program};
    for (int i = 0; i < 2; i++) {
        GLuint p = passes[i];
        glUseProgram(p);
        if (p == displace_program)
            glUniform2fv(glGetUniformLocation(p, "acceleration"), 1, acceleration);
        glUniform3fv(glGetUniformLocation(p, "oldCenter"), 1, previous);
        glUniform3fv(glGetUniformLocation(p, "newCenter"), 1, center);
        glUniform1f(glGetUniformLocation(p, "radius"), radius);
        glUniform1f(glGetUniformLocation(p, "dt"), dt);
        advance();
    }
}

void water_ripples(const vec3 previous, const vec3 center, float radius, float elapsed) {
    int steps = (int)ceilf(elapsed * 110.f);
    if (steps < 1) return;
    // Alternate the aft ripples by distance travelled along the waterline.
    // Keeping phase on the CPU avoids evaluating a sine per water-grid sample.
    static float wakePhase;
    float distance = hypotf(center[0] - previous[0], center[2] - previous[2]);
    float phaseStep = 6.2831853f * distance / (2.f * radius * steps);
    glUseProgram(ripple_program);
    GLint pulse = glGetUniformLocation(ripple_program, "wakePulse");
    glUniform1f(glGetUniformLocation(ripple_program, "dt"), elapsed/steps);
    glUniform1f(glGetUniformLocation(ripple_program, "radius"), radius);
    vec3 start, end;
    vec3_dup(start, previous);
    for (int i = 1; i <= steps; i++) {
        for (int axis = 0; axis < 3; axis++)
            end[axis] = previous[axis] + ((float)i/steps)*(center[axis]-previous[axis]);
        glUniform1f(pulse, sinf(wakePhase + .5f * phaseStep));
        wakePhase = fmodf(wakePhase + phaseStep, 6.2831853f);
        glUniform3fv(glGetUniformLocation(ripple_program, "oldCenter"), 1, start);
        glUniform3fv(glGetUniformLocation(ripple_program, "newCenter"), 1, end);
        target(fine_state[1-fine_index], WATER_SIZE);
        bind_texture(0, GL_TEXTURE_2D, fine_state[fine_index]);
        mesh_draw(quad);
        fine_index = 1-fine_index;
        vec3_dup(start, end);
    }
}

void water_normals(const Scene *scene) {
    glUseProgram(normal_program);
    glUniform3fv(glGetUniformLocation(normal_program, "sphereCenter"), 1, scene->center);
    glUniform1f(glGetUniformLocation(normal_program, "sphereRadius"), scene->radius);
    glUniform1i(glGetUniformLocation(normal_program, "fineState"), 1);
    bind_texture(1, GL_TEXTURE_2D, fine_state[fine_index]);
    target(normal_map, WATER_SIZE);
    bind_texture(0, GL_TEXTURE_2D, state[current]);
    mesh_draw(quad);
}

float water_height(int x, int y) {
    float rgba[4];
    target(state[current], WATER_SIZE);
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_FLOAT, rgba);
    return rgba[0];
}

void water_at_sphere(vec4 sample, const vec3 center, float radius) {
    target(float_sample, 1);
    bind_texture(0, GL_TEXTURE_2D, state[current]);
    bind_texture(1, GL_TEXTURE_2D, fine_state[fine_index]);
    glUseProgram(float_program);
    glUniform2f(glGetUniformLocation(float_program, "centerXZ"), center[0], center[2]);
    glUniform1f(glGetUniformLocation(float_program, "radius"), radius);
    mesh_draw(quad);
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_FLOAT, sample);
}

static void scene_uniforms(GLuint p, const Scene *s) {
    glUseProgram(p);
    glUniformMatrix4fv(glGetUniformLocation(p, "mvp"), 1, GL_FALSE, &s->mvp[0][0]);
    float c = s->tank_rotation[0], sn = s->tank_rotation[1];
    glUniform3f(glGetUniformLocation(p, "light"), c*s->light[0] + sn*s->light[1],
                -sn*s->light[0] + c*s->light[1], s->light[2]);
    glUniform3fv(glGetUniformLocation(p, "sphereCenter"), 1, s->center);
    glUniform1f(glGetUniformLocation(p, "sphereRadius"), s->radius);
    glUniform3fv(glGetUniformLocation(p, "eye"), 1, s->eye);
}

void render_caustics(const Scene *s) {
    target(caustics, CAUSTIC_SIZE);
    glClear(GL_COLOR_BUFFER_BIT);
    bind_texture(0, GL_TEXTURE_2D, normal_map);
    scene_uniforms(caustic_program, s);
    mesh_draw(surface);
}

void render_frame(const Scene *s) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, s->scene_pixels, s->fb_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    bind_texture(0, GL_TEXTURE_2D, normal_map);
    bind_texture(1, GL_TEXTURE_2D, tiles);
    bind_texture(2, GL_TEXTURE_CUBE_MAP, sky);
    bind_texture(3, GL_TEXTURE_2D, caustics);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    scene_uniforms(pool_program, s);
    mesh_draw(pool);
    for (int side = 0; side < 2; ++side) {
        glCullFace(side ? GL_BACK : GL_FRONT);
        scene_uniforms(surface_program[side], s);
        glUniform2fv(glGetUniformLocation(surface_program[side], "tankRotation"), 1, s->tank_rotation);
        mesh_draw(surface);
    }
    glDisable(GL_CULL_FACE);
    scene_uniforms(ball_program, s);
    mesh_draw(ball);
    glDisable(GL_DEPTH_TEST);

    glViewport(s->fb_width - s->panel_pixels, s->fb_height - s->panel_height,
               s->panel_pixels, s->panel_height);
    bind_texture(0, GL_TEXTURE_2D, help);
    glUseProgram(help_program);
    mesh_draw(quad);
}

void render_view_cube(const ViewCube *cube, int width, int height, int pixel_width,
                      int pixel_height, const vec3 hover) {
    if (!cube->size) return;
    float scale_x = (float)pixel_width / width, scale_y = (float)pixel_height / height;
    glViewport((int)lroundf(cube->left*scale_x), (int)lroundf((height-cube->top-cube->size)*scale_y),
               (int)lroundf(cube->size*scale_x), (int)lroundf(cube->size*scale_y));
    glUseProgram(cube_program);
    glUniformMatrix4fv(cube_rotation, 1, GL_FALSE, &cube->rotation[0][0]);
    glUniform3fv(cube_hover, 1, hover);
    bind_texture(0, GL_TEXTURE_2D, cube_labels);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    mesh_draw(quad);
    glDisable(GL_BLEND);
}

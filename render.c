// WebGL Water, adapted from Evan Wallace's MIT-licensed renderer and simulation.
#define GLAD_GL_IMPLEMENTATION
#include "mesh.h"
#include "render.h"
#include "resources.h"
#include <stdio.h>
#include <stdlib.h>
#include <jpeglib.h>

enum { WATER_SIZE = 256, CAUSTIC_SIZE = 1024 };
static Mesh quad, surface, pool, ball;
static GLuint framebuffer, state[2], current, caustics, tiles, sky, help;
static GLuint drop_program, step_program, normal_program, displace_program;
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
    step_program = program("waves", pass_vert, step_frag, "", "", "");
    normal_program = program("normals", pass_vert, normal_frag, "", "", "");
    displace_program = program("displacement", pass_vert, displace_frag, "", "", "");
    surface_program[0] = program("surface", surface_vert, surface_frag, "", scene_glsl, "");
    surface_program[1] = program("underwater", surface_vert, surface_frag, "", scene_glsl, "#define UNDERWATER\n");
    pool_program = program("pool", pool_vert, pool_frag, scene_glsl, scene_glsl, "");
    ball_program = program("ball", ball_vert, ball_frag, scene_glsl, scene_glsl, "");
    caustic_program = program("caustics", caustics_vert, caustics_frag, scene_glsl, scene_glsl, "");
    help_program = program("help", pass_vert,
        "in vec2 coord; uniform sampler2D panel; void main() { color = texture(panel, coord); }", "", "", "");

    glGenFramebuffers(1, &framebuffer);
    state[0] = render_texture(GL_RGBA32F, WATER_SIZE);
    state[1] = render_texture(GL_RGBA32F, WATER_SIZE);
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

void water_displace(const vec3 previous, const Scene *s) {
    glUseProgram(displace_program);
    glUniform3fv(glGetUniformLocation(displace_program, "oldCenter"), 1, previous);
    glUniform3fv(glGetUniformLocation(displace_program, "newCenter"), 1, s->center);
    glUniform1f(glGetUniformLocation(displace_program, "radius"), s->radius);
    advance();
}

void water_step(void) {
    glUseProgram(step_program);
    advance();
}

void water_normals(void) {
    glUseProgram(normal_program);
    advance();
}

float water_height(int x, int y) {
    float rgba[4];
    target(state[current], WATER_SIZE);
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_FLOAT, rgba);
    return rgba[0];
}

static void scene_uniforms(GLuint p, const Scene *s) {
    glUseProgram(p);
    glUniformMatrix4fv(glGetUniformLocation(p, "mvp"), 1, GL_FALSE, &s->mvp[0][0]);
    glUniform3fv(glGetUniformLocation(p, "light"), 1, s->light);
    glUniform3fv(glGetUniformLocation(p, "sphereCenter"), 1, s->center);
    glUniform1f(glGetUniformLocation(p, "sphereRadius"), s->radius);
    glUniform3fv(glGetUniformLocation(p, "eye"), 1, s->eye);
}

void render_caustics(const Scene *s) {
    target(caustics, CAUSTIC_SIZE);
    glClear(GL_COLOR_BUFFER_BIT);
    bind_texture(0, GL_TEXTURE_2D, state[current]);
    scene_uniforms(caustic_program, s);
    mesh_draw(surface);
}

void render_frame(const Scene *s) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, s->scene_pixels, s->fb_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    bind_texture(0, GL_TEXTURE_2D, state[current]);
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

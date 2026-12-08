// Included with the other native render checks so the test exercises the same update and draw paths.
static int wake_appearance_test(GLFWwindow *window, bool fast, const char *capture) {
    CHECK(layout(window));
    const int width = scene.scene_pixels, height = scene.fb_height;
    const float bound = 1.04f, aspect = (float)width / height;
    const vec3 eye = {0,4,0}, origin = {0,0,0}, up = {0,0,-1};
    mat4x4 view, projection;
    vec3_dup(scene.eye, eye);
    mat4x4_look_at(view, eye, origin, up);
    mat4x4_ortho(projection, -bound*aspect, bound*aspect, -bound, bound, .1f, 10.f);
    mat4x4_mul(scene.mvp, projection, view);

    // Fixed-speed passes correspond to the low and intermediate tows in Fig. 3a,c.
    const float speed = (fast ? .97f : .28f) * sqrtf(7.f * scene.radius);
    const int steps = (int)(.68f * 120.f / speed);
    vec3_dup(scene.center, origin);
    vec3_dup(previous, origin);
    water_normals(&scene);
    draw();
    const size_t bytes = (size_t)width * height * 3;
    unsigned char *flat = malloc(bytes), *moving = malloc(bytes);
    CHECK(flat && moving);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, flat);
    previous[0] = -steps * speed / 120.f;
    for (int i = 1; i <= steps; ++i) {
        scene.center[0] = (i-steps) * speed / 120.f;
        update(1.f/120.f);
    }
    draw();
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, moving);

    // Compare the image behind the ball to the same flat pool, excluding the ball.
    double change = 0;
    size_t samples = 0, frontPixels = 0, exposedPixels = 0;
    for (int y = 0; y < height; ++y) {
        float z = (1.f-2.f*(y+.5f)/height)*bound;
        if (fabsf(z) > scene.radius) continue;
        for (int x = 0; x < width; ++x) {
            float wx = (2.f*(x+.5f)/width-1.f)*bound*aspect;
            if (wx >= 0 && wx*wx + z*z <= scene.radius*scene.radius) {
                // The white leading half turns blue where the bow wave covers it.
                const unsigned char *rgb = moving + 3*((size_t)y*width+x);
                ++frontPixels;
                if (rgb[0] > 75 && abs((int)rgb[0]-(int)rgb[2]) < 14) ++exposedPixels;
            }
            if (wx < -2.8f*scene.radius || wx > -1.1f*scene.radius) continue;
            for (int c = 0; c < 3; ++c) {
                size_t k = 3*((size_t)y*width+x)+c;
                change += abs((int)moving[k]-(int)flat[k]);
                ++samples;
            }
        }
    }
    free(flat);
    free(moving);
    CHECK(samples > 0 && frontPixels > 0);
    if (fast) CHECK((double)exposedPixels / frontPixels > .60);
    change /= samples;
    printf("%s tow: mean wake RGB change %.2f / 255, center y %.3f\n",
           fast ? "Fast" : "Slow", change, scene.center[1]);
    if (capture) CHECK(check_frame(capture));
    CHECK(glGetError() == GL_NO_ERROR);
    // The selected stills measure 16 (slow) and 27 (fast) levels against the flat tiled pool.
    CHECK(fast ? change > 21.0 : (change > 2.0 && change < 21.0));
    CHECK(fast ? scene.center[1] < -.15f * scene.radius : fabsf(scene.center[1]) < .05f * scene.radius);
    for (int i = 0; i < 120; ++i) update(1.f/120.f);
    CHECK(fabsf(scene.center[1]) < .01f * scene.radius);
    return 0;
}

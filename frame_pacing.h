#pragma once
#include <GLFW/glfw3.h>
#include <stdbool.h>

#ifdef __APPLE__
void frame_pacing_start(GLFWwindow *window);
bool frame_pacing_wait(bool idle);
void frame_pacing_stop(void);
#else
static inline void frame_pacing_start(GLFWwindow *window) {
    (void)window;
    glfwSwapInterval(1);
}
static inline bool frame_pacing_wait(bool idle) {
    if (idle) glfwWaitEvents(); else glfwPollEvents();
    return true;
}
static inline void frame_pacing_stop(void) {}
#endif

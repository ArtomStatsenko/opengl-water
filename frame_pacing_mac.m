#import <AppKit/AppKit.h>

#define GLFW_EXPOSE_NATIVE_COCOA
#include "frame_pacing.h"
#include <GLFW/glfw3native.h>

#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 140000
#import <QuartzCore/CADisplayLink.h>

@interface WaterFrameClock : NSObject
@property(nonatomic) BOOL ready;
- (void)tick:(CADisplayLink *)sender;
@end

@implementation WaterFrameClock
- (void)tick:(CADisplayLink *)sender {
    (void)sender;
    self.ready = YES;
}
@end

static WaterFrameClock *clockTarget;
static CADisplayLink *displayLink API_AVAILABLE(macos(14.0));
#endif

void frame_pacing_start(GLFWwindow *window) {
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 140000
    if (@available(macOS 14.0, *)) {
        NSWindow *nativeWindow = glfwGetCocoaWindow(window);
        clockTarget = [WaterFrameClock new];
        displayLink = [nativeWindow.contentView displayLinkWithTarget:clockTarget selector:@selector(tick:)];
        if (displayLink) {
            // The view follows its display. ProMotion can reduce the requested rate.
            displayLink.preferredFrameRateRange = CAFrameRateRangeMake(120, 120, 120);
            [displayLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
            glfwSwapInterval(0);
            return;
        }
    }
#endif
    glfwSwapInterval(1);
}

bool frame_pacing_wait(bool idle) {
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 140000
    if (@available(macOS 14.0, *)) {
        if (displayLink) {
            if (displayLink.paused != idle) displayLink.paused = idle;
            if (idle) {
                clockTarget.ready = NO;
                glfwWaitEvents();
                return true;
            }
            // A hidden view stops ticking. Keep servicing close, restore and input events.
            if (!clockTarget.ready) CFRunLoopRunInMode(kCFRunLoopDefaultMode, .05, true);
            glfwPollEvents();
            bool draw = clockTarget.ready;
            clockTarget.ready = NO;
            return draw;
        }
    }
#endif
    if (idle) glfwWaitEvents(); else glfwPollEvents();
    return true;
}

void frame_pacing_stop(void) {
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 140000
    if (@available(macOS 14.0, *)) {
        [displayLink invalidate];
        displayLink = nil;
        clockTarget = nil;
    }
#endif
}

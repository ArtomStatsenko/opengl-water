# OpenGL Water

![A sphere is dragged through the pool, sending ripples across the water.](docs/sphere-ripples.gif)

An interactive water simulation written in C using GLFW and OpenGL 3.2 Core. Drop ripples into a tiled pool, drag the floating sphere, or orbit the camera below the surface. The shaders simulate waves on a 256 × 256 grid and render reflections, refraction, shadows, and caustics. The executable includes its shaders and textures.

## Run on macOS

For an Apple Silicon Mac running macOS 14 or later, download the ZIP, extract it, and open `water.app`. The release build is ad hoc signed and has not been notarized by Apple. [Download the latest release](https://github.com/ArtomStatsenko/opengl-water/releases/latest)

## Build from source

You need a C11 compiler, CMake 3.24 or later, and a JPEG library with development headers. On macOS, install the dependencies with `brew install cmake jpeg-turbo`. CMake downloads GLFW 3.4 on the first build and verifies the archive’s SHA-256 digest. GLFW also supplies the glad OpenGL loader and the linmath header.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The test needs a graphical session with OpenGL. On macOS, run `open build/water.app` to launch the demo, or `build/water.app/Contents/MacOS/water --self-test frame.ppm` to save a test frame.

## Controls

| Input | Action |
| --- | --- |
| Click or drag on the water | Make ripples |
| Drag the sphere | Move it through the water |
| Drag the background | Orbit the camera above or below the surface |
| Space | Pause or resume the simulation |
| G | Toggle gravity and buoyancy for the sphere |
| L | Aim the light from the camera. Hold while orbiting to move the light with the camera |
| Esc | Close the window |

## Performance at 1760 × 1440

Both demos rendered at 1760 × 1440 physical pixels with 4× MSAA on the same M2 Pro MacBook Pro, plugged into AC power, using its built-in 120 Hz ProMotion display and macOS 27.2.1. The browser original ran in Chrome 158.0.8127.108 using ANGLE’s Metal backend.

| Metric | Native C (GLFW + OpenGL) | Browser original (Chrome) |
| --- | ---: | ---: |
| Unique frames per second in window capture | 120.00 | 119.99 |
| Frames missing from capture out of 10,800 rendered | 0 | 1 |
| CPU usage (% of one core) | 7.0 | 44.5 |
| GPU utilization across the Mac (%) | 50.5 | 59.5 |
| Process memory footprint (MiB) | 323 | 397 |
| Average whole-system power (W) | 13.85 | 15.38 |
| Whole-system energy over 30 seconds (J) | 415.4 | 461.4 |

For frame rate and missed frames, ScreenCaptureKit read a unique number from each rendered frame in three runs of 3,600 frames per version. A frame counted as missing if its number never appeared in the window capture.

Resource measurements came from four separate 30-second runs per version with screen capture off. Two runs used a stationary camera and two moved the camera and sphere. CPU and memory cover the single native process or all seven processes of a separate Chrome instance with one tab. GPU and energy figures include background activity across the Mac.

On macOS 14 and later, a window-specific `CADisplayLink` requests 120 Hz. Buffer swaps return without waiting for a second refresh interval. The display link pauses when the simulation is paused or the window is minimized. Other systems use GLFW’s swap interval for VSync. Actual frame rate depends on the display and power mode. [Apple’s frame-rate documentation](https://developer.apple.com/documentation/quartzcore/cadisplaylink/preferredframeraterange)

## Visual comparison

The rendering and interaction test on M2 Pro covers views above and below water, ripples, pausing, sphere dragging, gravity, camera movement, and lighting. For the image comparison, both demos started with the same 20 ripples and rendered a frame after 20 simulation updates. At 1760 × 1440, the mean absolute RGB difference was 0.48 on a 0–255 scale across 895,407 scene pixels. The comparison excluded the help panel and background pixels whose RGB channels were all 14 or below in both images.

## Credits

The simulation, shaders, controls, and geometry are adapted from Evan Wallace’s *WebGL Water* and LightGL. The original demo runs in a browser. Its JPEG textures were converted from Generic RGB to sRGB for this port to match the browser’s color rendering. [Original source revision](https://github.com/evanw/webgl-water/tree/73eda8be832b649367b25ea5690c1f0181bb56ad) · [Play the browser demo](https://madebyevan.com/webgl-water/)

The pool uses *078 - Bathroom Tile Texture* by zooboing, converted to sRGB for this port. [Original photograph](https://www.flickr.com/photos/zooboing/3682834083/) · [CC BY 2.0 license](https://creativecommons.org/licenses/by/2.0/)

This software is based in part on the work of the Independent JPEG Group.

# OpenGL Water

![A sphere is dragged through the pool, sending ripples across the water.](docs/sphere-ripples.gif)

An interactive water simulation written in C using GLFW and OpenGL 3.2 Core. Drop ripples into a tiled pool, drag the floating sphere, or orbit the camera below the surface. The shaders simulate waves on a 256 × 256 grid and render reflections, refraction, shadows, and caustics. The executable includes its shaders and textures.

At low speed the sphere leaves a faint wake. During a fast tow the strongest crests form along its sides. Click TOP on the view cube for an overhead view, or drag the cube to orbit. [Synchronized before/after video](experiments/sphere-wake/bow-fast.mp4) · [Laboratory reference and comparison](experiments/sphere-wake/bow.md) · [Sphere waterline during a fast tow, before and after](experiments/tank-motion/top-waterline.png)

## Run on macOS

Build the current water simulation and view cube from this checkout using the commands below, then run `open build/water.app`. The prebuilt [v1.0.1 download](https://github.com/ArtomStatsenko/opengl-water/releases/tag/v1.0.1) contains the original native port.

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
| Click a labeled face of the view cube | Look straight at that side. Select TOP for an overhead view |
| Click an edge or corner of the view cube | Look along the corresponding diagonal |
| Drag the view cube | Orbit the pool from any camera angle |
| Drag the background | Orbit the camera above or below the surface |
| Hold Left / Right | Tilt the pool up to 5°. Release to bring it level |
| Hold A / D | Shift the pool sideways. Release to return it to the center |
| Space | Pause or resume the simulation |
| G | Release or hold the sphere. When free, it rides the local water level and drifts with the current |
| L | Aim the light from the camera. Hold while orbiting to move the light with the camera |
| Esc | Close the window |

Click FRONT on the view cube and hold an arrow key. Release it and watch the waterline rise and fall against the tiles after the pool returns to level. Tap A or D to send a wave across the pool and watch it reflect from the opposite wall. Both motions drive the existing height-field grid.

Press G to release the sphere. In the front view below, it rises with a crest and drifts across the tiles as the pool returns to level. In calm water it floats half submerged.

![Front view with G on. The pool tilts and returns to level while the waves continue to lift and carry the white sphere from side to side.](docs/pool-sloshing-front.gif)

## Wave-driven sphere at 1760 × 1440

The pool rocked in both modes on an Apple M2 Pro with 4× MSAA and a 120 FPS target. It switched tilt direction every 0.8 seconds. ScreenCaptureKit counted unique frames delivered to the window in three 9.6-second captures per mode.

| Metric | Held sphere (G off) | Free sphere (G on) |
| --- | ---: | ---: |
| Unique window FPS | 119.98 | 119.99 |
| Submitted frames missing from capture | 0 of 3,456 | 0 of 3,456 |
| Window interval, mean / 95th percentile (ms) | 8.33 / 9.28 | 8.33 / 9.33 |
| Render time, mean / 95th percentile (ms) | 2.00 / 4.38 | 2.25 / 4.52 |

The free sphere moved about 0.46 of its diameter horizontally and 0.19 vertically, measured relative to the pool. [Method and results](experiments/tank-motion/floating-sphere.md) · [Frame IDs, trajectories and render timings](experiments/tank-motion/floating-sphere-raw.zip)

## Stationary and rocking pool at 1760 × 1440

On an M2 Pro running on battery power, both modes targeted 120 FPS at 1760 × 1440 physical scene pixels with 4× MSAA. The stationary pool kept simulating and rendering. The rocking pool switched between tilt targets of −5° and +5° every 0.8 seconds. Both modes used the same camera view and sphere placement.

| Metric | Stationary pool | Rocking pool |
| --- | ---: | ---: |
| Unique frames per second in window capture | 119.72 | 120.00 |
| Frames submitted per second | 119.99 | 120.01 |
| Submitted frames missing from capture | 2 of 3,450 | 0 of 3,456 |
| Window frame interval, mean / 95th percentile (ms) | 8.35 / 9.18 | 8.33 / 9.17 |
| Mean render time (ms) | 1.76 | 1.76 |
| GPU activity above background (percentage points) | 40.37 | 40.69 |
| GPU power above background (W) | 1.024 | 1.025 |
| Whole-Mac power above background (W) | 6.11 | 5.99 |
| Whole-Mac energy above background per observed frame (mJ) | 51.1 | 50.0 |

ScreenCaptureKit counted unique frames delivered to the window. Power measurements ran separately, using the same window with a frozen frame before and after each run to estimate background usage. Across four paired runs, the 95% interval for the change in GPU power with rocking was −0.036 to +0.038 W. [Method and per-run results](experiments/tank-motion/README.md) · [Raw measurements](experiments/tank-motion/raw.zip)

## Surface wake measurements

The sphere-wake build (before tank motion was added) ran on an M2 Pro on battery power at 1760 × 1440 with 4× MSAA. Both strokes used the TOP camera and the visible view cube.

| Stroke | Render time (ms) | Submitted FPS | Window FPS | Unseen / submitted | CPU (% of one core) | Memory (MiB) | GPU above background (W) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Slow | 3.75 | 120.02 | 60.00 | 1,154 / 2,306 | 8.0 | 329 | 0.52 |
| Fast | 3.65 | 120.00 | 60.00 | 1,152 / 2,306 | 7.9 | 330 | 0.57 |

[Sphere-wake build on M2 Pro](experiments/sphere-wake/current.md) · [Wake stages, videos and data](experiments/sphere-wake/README.md) · [Frame pacing](experiments/sphere-wake/frame-pacing.md) · [GPU and energy above background](experiments/sphere-wake/power.md) · [SPlisHSPlasH particle benchmark](experiments/splishsplash/README.md)

## Original native release and Chrome at 1760 × 1440

The original native release and browser demo rendered at 1760 × 1440 physical pixels with 4× MSAA on the same M2 Pro MacBook Pro, plugged into AC power, using its built-in 120 Hz ProMotion display and macOS 27.2.1. The browser original ran in Chrome 158.0.8127.108 using ANGLE’s Metal backend.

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

[Frame traces, resource samples and per-run statistics](experiments/chrome/README.md)

## Original release visual comparison

The rendering and interaction test on M2 Pro covers views above and below water, ripples, pausing, sphere dragging, gravity, camera movement, and lighting. For the image comparison, both demos started with the same 20 ripples and rendered a frame after 20 simulation updates. At 1760 × 1440, the mean absolute RGB difference was 0.48 on a 0–255 scale across 895,407 scene pixels. The comparison excluded the help panel and background pixels whose RGB channels were all 14 or below in both images.

## Credits

The simulation, shaders, controls, and geometry are adapted from Evan Wallace’s *WebGL Water* and LightGL. The original demo runs in a browser. Its JPEG textures were converted from Generic RGB to sRGB for this port to match the browser’s color rendering. [Original source revision](https://github.com/evanw/webgl-water/tree/73eda8be832b649367b25ea5690c1f0181bb56ad) · [Play the browser demo](https://madebyevan.com/webgl-water/)

The pool uses *078 - Bathroom Tile Texture* by zooboing, converted to sRGB for this port. [Original photograph](https://www.flickr.com/photos/zooboing/3682834083/) · [CC BY 2.0 license](https://creativecommons.org/licenses/by/2.0/)

This software is based in part on the work of the Independent JPEG Group.

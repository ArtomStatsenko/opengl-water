# Matching a surface-towed sphere

![Overhead views of two tows in the laboratory, previous build and updated build](appearance-reference.jpg)

[Watch the same two strokes before and after the change](appearance-motion.mp4). The sphere moves right. In the slow laboratory tow the bed is visible through an almost smooth surface. In the faster tow a ridge curves around the front of the sphere, with a depression and uneven reflections behind it. The updated slow pass keeps most tile lines visible. The fast simulation still produces a smoother, more continuous bow wave than the photograph.

The left column uses cropped and resized overhead views from panels 3a and 3c of F. Kamoliddinov, I. U. Vakarelski and S. T. Thoroddsen, *Hydrodynamic regimes and drag on horizontally pulled floating spheres* (2021). The authors report Froude numbers of 0.28 and 0.97 based on sphere radius. The photographs have different lighting, water depth and surroundings from the demo. [Paper](https://doi.org/10.1063/5.0061768) · [Author’s thesis, figure 2.3, page 38](https://repository.kaust.edu.sa/bitstreams/998c1c2a-652b-4895-8794-b33a5f83dc2b/download#page=38) · [Article license, CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)

## What changed

A slowly dragged sphere transfers less momentum to the surface. As the sphere moves faster it rides slightly lower and excites alternating ripples along the rear waterline. Removing five dependent texture reads from the surface shader also softens the artificially sharpened reflections. All changes reuse the existing 256 × 256 fields and render passes.

The stills use two constant speeds and a fixed overhead camera, with both builds photographed at the same position. The video reuses the earlier 2.40 s and 0.80 s strokes with smooth acceleration, deceleration and 1.40 s of settling. Its speed changes during each stroke, so individual movie frames represent different conditions from the constant-speed stills.

## Reproduce the views

Apply patches 00 through [03](03-visual-wake.patch) in the order in the [experiment README](README.md), build and run CTest. On macOS the following commands also export both stills:

```sh
build/water.app/Contents/MacOS/water --wake-test slow "$PWD/slow.ppm"
build/water.app/Contents/MacOS/water --wake-test fast "$PWD/fast.ppm"
```

Each check starts with a flat pool, moves the sphere along the same straight line and compares the RGB image in a rectangle immediately behind the sphere with the image at rest. The selected stills averaged 16 and 27 levels of difference on the 0–255 scale; the previous version measured 27 and 28. The checks guard the separation between the two speeds and verify that the sphere returns to its starting height after it stops. The photographs provide the visual reference; the test thresholds only make regressions in this scene easier to catch.

## M2 Pro measurements

1760 × 1440 scene pixels, overhead camera, built-in display and 4× MSAA. The Mac was on battery power during this comparison. Both applications submitted about 120 FPS; ScreenCaptureKit observed 60 unique window frames per second for both speeds and builds. The earlier 120 FPS window capture used AC power. The reason for the capture cadence change was not isolated.

| Stroke | Build | Render time (ms) | Window FPS | Missing / submitted | GPU active above background (pp) | GPU above background (W) | Mac above background (W) |
|---|---|---:|---:|---:|---:|---:|---:|
| Slow | Previous | 3.86 | 60.00 | 576 / 1153 | 57.5 | 0.45 | 5.07 |
| Slow | Updated | 3.36 | 60.00 | 577 / 1153 | 45.7 | 0.60 | 4.36 |
| Fast | Previous | 3.90 | 60.00 | 577 / 1153 | 57.7 | 0.39 | 5.26 |
| Fast | Updated | 3.42 | 60.00 | 576 / 1153 | 47.2 | 0.48 | 6.64 |

Render time covers simulation, drawing, MSAA resolve and `glFinish` with swap pacing disabled (three alternating runs of 576 frames per condition). Window FPS and missing frame IDs come from a separate 9.6 s ScreenCaptureKit observation per condition. The observer sees frames delivered to the application window; it cannot verify physical panel scanout.

The GPU active counter, Apple GPU energy model, and whole-Mac power estimate were sampled during separate display-paced runs. Each active bout is compared with the interpolated idle background immediately before and after it, keeping the same window visible. Build order was previous, updated, updated, previous. Each build had two bouts per speed. Small wattage differences at this sample count are inconclusive. [Per-run readings](appearance-cost.csv) · [Counter definitions and background subtraction](power.md) · [Raw timing, sensor and window traces](appearance-traces.zip)

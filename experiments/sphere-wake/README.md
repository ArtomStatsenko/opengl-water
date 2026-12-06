# Sphere wake seen from above

[Current build with the view cube: M2 Pro measurements and raw data](current.md)

[Slow stroke (2.40 s)](top-slow.mp4) · [Fast stroke (0.80 s)](top-fast.mp4) · [Matched midpoint](top-midpoint.jpg) · [Frame pacing at 120 Hz](frame-pacing.md) · [GPU and energy above background](power.md)

Each video shows the previous horizontal-flow solver on the left, the submerged-section coupling in the middle, and that coupling plus dispersive waves on the right. The lower row shows the actual rendered surface elevation. Orange is a crest, blue is a trough, and the color scale saturates at ±0.14 scene units in all six runs. The gray disk masks the sphere. The pool is 2 units across.

[Compare the updated wake with real overhead photographs](appearance.md) · [Before/after video](appearance-motion.mp4)

[Fast bow wave against a laboratory tow](bow.md) · [Synchronized overhead replay](bow-fast.mp4)

## Same motion, two speeds

The sphere has radius 0.25. It starts at rest with its center at the still-water level, 0.04 off the pool centerline. After 0.20 s it moves from x = −0.56 to +0.56 along a straight line, then rests for 1.40 s. The slow and fast strokes use the same smoothstep trajectory. Average speeds are 0.467 and 1.40 scene units/s, with peaks of 0.70 and 2.10. The water starts flat every time.

The renderer uses a fixed orthographic overhead camera and a 1760 × 1440 OpenGL scene viewport. Each video panel shows the same square pool crop downsampled to 472 × 472. The replay advances in increments of 1/120 s and captures every fourth step. Both videos play at real speed at 30 FPS. They do not measure display or presentation rate.

## What changed

1. The sphere's submerged chord determines how much of each cell face it blocks, weighted by depth. The model transfers momentum normal to the sphere and allows tangential flow and flow underneath. In the fast pass the wake immediately behind the sphere narrows and deepens.
2. A narrow pressure source at the waterline drives a second 256 × 256 grid of linear gravity waves. Their elevation is added to the mesh, surface normals and caustics. During the slow pass, fine ripples become visible across the trailing reflections. During the fast pass the deep primary trough persists. This field does not feed momentum back into the main flow.

| Maximum crest / deepest trough anywhere in the pool across captured frames, scene units | Slow | Fast |
| --- | ---: | ---: |
| Previous surface flow | +0.078 / −0.047 | +0.268 / −0.115 |
| Submerged-section coupling | +0.064 / −0.067 | +0.223 / −0.225 |
| Coupling and dispersive waves | +0.071 / −0.089 | +0.224 / −0.234 |

The GPU standing-wave test measured a phase speed of 0.360 for wavelength 0.125 and 0.629 for wavelength 0.400, in scene units/s along both grid axes. The corresponding finite-depth gravity-wave reference values are 0.373 and 0.665. With the sphere above the water the surface stayed flat. Reversing the fast pass reproduced the peak heights within 0.002 units. [Elevation extrema](elevation.csv) · [Dispersion test](dispersion.csv)

## Rebuild a stage

The patches apply consecutively to the native port at commit `76abff1a129ed0ef3a7245261cb1143ca2f444ee`. In a clean checkout of that commit, apply the patches in order with `git apply /path/to/patch`, stopping at the target stage. Build the resulting source using the port's usual CMake instructions.

| Last patch applied | Stage |
| --- | --- |
| [00-surface-flow.patch](00-surface-flow.patch) | Baseline horizontal-flow solver |
| [01-sphere-section.patch](01-sphere-section.patch) | Sphere coupling |
| [02-dispersion.patch](02-dispersion.patch) | Sphere coupling and dispersive waves |
| [03-visual-wake.patch](03-visual-wake.patch) | Wake appearance tuned against real sphere tows |
| [04-bow-crest.patch](04-bow-crest.patch) | Fast bow wave concentrated at the shoulders |
| [05-view-cube.patch](05-view-cube.patch) | Labeled view cube with face, edge and corner snapping and drag to orbit |

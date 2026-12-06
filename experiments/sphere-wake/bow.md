# Fast bow wave

![Overhead laboratory photograph and matched mid-stroke renders before and after the bow-wave adjustment](bow-reference.jpg)

[Watch the synchronized overhead replay](bow-fast.mp4). Both builds start with a flat pool. After 0.20 s the ball moves from −0.56 to +0.56 along the same 0.80 s smoothstep stroke and settles for 1.40 s. Both rendered panels show the same camera, trajectory, radius, immersion response and lighting, with a 1/120 s simulation step and 30 FPS export. The still shows the midpoint, when the ball moves fastest. The laboratory photograph depicts a constant-speed tow; its speed and lighting differ from the animated pass.

The previous surface solver pushed a strong ridge across the nose, often covering most of the sphere in the overhead view. During fast horizontal motion the updated solver weights the transfer of momentum by position across the sphere. Near the nose more water can pass underneath; along the sides the surface still receives a strong impulse. Each adjacent cell uses the same weight on its shared face. The waterline ripple source uses the same profile. At mid-stroke the average surface rise in the nose strip (0.21–0.35 units forward, within 0.12 of the centerline) drops from 0.024 to 0.003 scene units. The trough 0.30–0.50 units behind the ball also becomes shallower, averaging −0.022 versus −0.055 before. The two trailing branches remain more symmetrical than in the photograph.

The existing constant-speed visual check now also counts neutral-colored sphere pixels in the leading half of the projected disk, with lighting and camera fixed. The exposed fraction rose from 36% to 72% in the fast test. This guards against a blue band covering the nose again. The separate check on the water behind the ball still requires a visible wake. To reproduce the test, apply [patch 04](04-bow-crest.patch) after the first four patches and run CTest. [Patch order](README.md)

Photograph adapted from figure 3c of F. Kamoliddinov, I. U. Vakarelski and S. T. Thoroddsen, *Hydrodynamic regimes and drag on horizontally pulled floating spheres* (2021), cropped and resized. [Paper](https://doi.org/10.1063/5.0061768) · [Figure in the author’s thesis, p. 38](https://repository.kaust.edu.sa/bitstreams/998c1c2a-652b-4895-8794-b33a5f83dc2b/download#page=38) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)

## M2 Pro, fast stroke

1760 × 1440 scene pixels, 4× MSAA, built-in display, battery power and the same repeated 0.80 s stroke.

| Build | Render time (ms) | Submitted FPS during power runs | Window FPS | Missed / submitted IDs | GPU active above background (pp) | GPU above background (W) | Mac above background (W) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Previous | 3.34 | 120.02 | 60.00 | 1152 / 2306 | 48.2 | 0.46 | 5.62 |
| Updated | 3.35 | 120.04 | 60.00 | 1153 / 2306 | 47.7 | 0.45 | 6.20 |

Frame time includes simulation, draw, MSAA resolve and GPU completion with display pacing disabled (four runs of 576 frames per build, alternating order). Each build had two display-paced fast bouts with the GPU counters sampled above the interpolated idle background. Two separate 9.6 s ScreenCaptureKit runs per build counted unique window frames. These short runs describe this Mac and session. [Per-run readings](bow-cost.csv) · [Power measurement method](power.md) · [Raw timing, sensor and window traces](bow-traces.zip)

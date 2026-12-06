# GPU activity and energy per frame

Apple M2 Pro, 19 GPU cores, built-in ProMotion display, AC power, 1760 × 1440 scene pixels, 4× MSAA. The camera looks straight down. The sphere moves repeatedly between x = −0.56 and +0.56 using the same smoothstep profile as the frame-pacing comparison. One stroke lasts 2.40 s (slow) or 0.80 s (fast).

## Measured cost above background

| Stroke | Model or change | GPU active (pp) | GPU (W) | GPU (mJ/frame) | Mac (W) | Mac (mJ/frame) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Slow | Previous surface flow | 54.05 | 0.77 | 6.46 | 6.52 | 54.31 |
| Slow | Submerged-section coupling | 52.77 | 0.76 | 6.35 | 6.41 | 53.43 |
| Slow | Coupling and dispersive waves | 55.32 | 0.51 | 4.25 | 6.65 | 55.39 |
| Fast | Previous surface flow | 55.39 | 0.52 | 4.36 | 6.74 | 56.17 |
| Fast | Submerged-section coupling | 54.24 | 0.38 | 3.17 | 6.46 | 53.87 |
| Fast | Coupling and dispersive waves | 57.34 | 0.45 | 3.75 | 6.77 | 56.44 |

## Difference between models

| Stroke | Model or change | GPU active (pp) | GPU (W) | GPU (mJ/frame) | Mac (W) | Mac (mJ/frame) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Slow | Add sphere coupling | −1.28 | −0.01 | −0.11 | −0.11 | −0.88 |
| Slow | Add dispersion | +2.55 | −0.25 | −2.10 | +0.23 | +1.96 |
| Slow | Both changes | +1.27 | −0.26 | −2.20 | +0.13 | +1.08 |
| Fast | Add sphere coupling | −1.15 | −0.14 | −1.19 | −0.28 | −2.30 |
| Fast | Add dispersion | +3.10 | +0.07 | +0.58 | +0.31 | +2.57 |
| Fast | Both changes | +1.95 | −0.07 | −0.61 | +0.03 | +0.27 |

## Uncertainty of individual changes

Approximate 95% paired t intervals across the six complete blocks. Pairing uses the same block and stroke speed. Intervals crossing zero leave the direction of the effect unresolved at this precision.

| Stroke | Change | GPU active (pp) | GPU (W) | Mac (W) |
| --- | --- | ---: | ---: | ---: |
| Slow | Add sphere coupling | −4.22 to +1.65 | −0.11 to +0.08 | −0.80 to +0.58 |
| Slow | Add dispersion | +0.42 to +4.69 | −0.57 to +0.06 | −0.66 to +1.13 |
| Fast | Add sphere coupling | −3.89 to +1.58 | −0.22 to −0.07 | −0.77 to +0.22 |
| Fast | Add dispersion | +0.98 to +5.22 | −0.01 to +0.15 | −0.23 to +0.85 |

## Method

Each of the six blocks runs all three native models in a different order. Both speeds run in every process and their order reverses in alternating blocks. Each 14.4 s motion period has a 7.2 s frozen period on either side. The same window, camera, image and display timer remain present during each freeze; simulation, rendering and swapping stop. After discarding 2.6 s at the start and 0.35 s at the end of each phase, analysis uses full hardware-counter intervals. Each active period has equal weight. The background for each period is interpolated between the centers of its two adjacent frozen readings. Stage differences are calculated within block after background subtraction. One attempt lost keyboard focus and was repeated in full; it is excluded from the statistics.

The app recorded 45,354 swaps across the measured active intervals. The 36 windows were focused and visible; their swap cadence ranged from 119.94 to 120.08 FPS. No screen capture ran during energy measurement. [Independent window-presentation timing](frame-pacing.md)

IOReport GPU Stats/GPUPH gives the percentage of elapsed time in active GPU performance states; differences are percentage points. IOReport Energy Model/GPU Energy provides a cumulative energy counter. Differences divided by elapsed time give GPU watts. AppleSMC PSTR samples give whole-Mac watts, integrated over the same window. Energy in mJ/frame equals 1000 times background-corrected watts divided by the measured FPS. Whole-Mac energy includes the GPU. Additional activity from other applications can fluctuate within a measurement period.

[Summary and confidence intervals](power-summary.csv) · [Per-period background and active readings](power-bouts.csv) · [Raw sensors, frame traces and analysis](power-raw.zip)

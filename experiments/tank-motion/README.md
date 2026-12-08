# Stationary and rocking pool on Apple M2 Pro

1760 × 1440 physical scene pixels, 4× MSAA, built-in Retina display, battery power, 19 GPU cores and a 120 FPS target. Both runs use the interactive camera, lighting, help panel, view cube, sphere position and deterministic ripple seed. The stationary pool continues simulating and drawing. The rocking pool alternates the two tilt keys every 0.8 s (1.6 s period, ±5° target) without translating.

| Pool | Submitted FPS | Unique window FPS | Unseen / submitted IDs | Window interval mean / p95 (ms) | Render mean (ms) | GPU active above background (pp) | GPU above background (W) | Whole Mac above background (W) | Whole Mac (mJ / observed frame) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Stationary | 119.99 | 119.72 | 2 / 3,450 (0.1%) | 8.35 / 9.18 | 1.76 | 40.37 | 1.024 | 6.11 | 51.1 |
| Rocking | 120.01 | 120.00 | 0 / 3,456 (0.0%) | 8.33 / 9.17 | 1.76 | 40.69 | 1.025 | 5.99 | 50.0 |

Over the capture intervals, the stationary pool showed approximately 8 fewer frames than a perfect 120 Hz cadence and the rocking pool showed 0 fewer. Gaps over 12.5 ms numbered 4 and 0, respectively. Target shortfall is rounded per capture from elapsed time. It includes missed submissions and unseen IDs.

## Difference from rocking

Differences are rocking minus stationary, after subtracting each bout’s own background. Approximate 95% paired t intervals use four matched pairs.

| Reading | Mean change | 95% interval |
| --- | ---: | ---: |
| GPU activity (pp) | +0.328 | -6.900 to +7.556 |
| GPU (W) | +0.001 | -0.036 to +0.038 |
| Whole Mac (W) | -0.120 | -0.657 to +0.417 |

## Measurement

Each mode ran four power bouts in alternating order within pairs. Each bout included a 7.2 s freeze, 14.4 s of active simulation and a final 7.2 s freeze. The same window and display timer stayed active throughout. Freezes held the last image and stopped simulation, drawing and swaps. Screen capture was off. The benchmark checked macOS window visibility and that the window was not minimized. Runs interrupted by occlusion or a stalled display clock were repeated and excluded from the table.

Analysis removed the first 2.6 s and last 0.35 s of each phase and used complete one-second hardware-counter intervals. Background was interpolated between the frozen readings before and after each active period. IOReport GPUPH active-state residency measures GPU activity, IOReport GPU Energy measures GPU joules, and AppleSMC PSTR measures whole-machine watts. The Mac figure includes the GPU. The averages give each bout equal weight. Energy per observed frame is the ratio of mean incremental Mac watts to independently observed window FPS, multiplied by 1,000.

Three separate 9.6 s capture intervals per mode followed 2.4 s warm-ups. ScreenCaptureKit observed the benchmark window and decoded a 16-bit ID drawn into each submitted buffer. Unseen IDs are counted between the first and last observed ID of each measurement interval. FPS uses distinct-frame intervals and their total duration. Intervals are pooled for the mean and p95. These timestamps describe delivery to the captured window. Physical panel scanout requires a separate measurement.

Three independent render runs per mode timed 576 frames each after 120 warm-up frames. They used fixed 1/120 s simulation steps, the interactive scene and camera overlay, full-frame MSAA resolve and glFinish, without a presentation wait.

[Individual runs](runs.csv) · [Raw readings, timing harness and analysis](raw.zip)

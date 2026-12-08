# Frame delivery with a wave-driven sphere

The pool rocked in both cases on the same Apple M2 Pro. The test alternated tilt targets of +5° and −5° every 0.8 s at 1760 × 1440 physical scene pixels, 4× MSAA and a 120 FPS target. Both modes used the interactive camera and the same initial sphere position and ripple seed.

| Sphere | Unique window FPS | Unseen / submitted IDs | Window interval, mean / p95 (ms) | Render time, mean / p95 (ms) |
| --- | ---: | ---: | ---: | ---: |
| Held (`G` off) | 120.00 | 0 / 3,456 | 8.33 / 9.31 | 1.71 / 1.84 |
| Free (`G` on) | 120.00 | 0 / 3,456 | 8.33 / 9.32 | 1.78 / 2.06 |

With buoyancy enabled, the sphere traveled about 0.45 of its diameter from side to side and 0.19 of its diameter vertically, measured relative to the pool across each 9.6 s capture. With buoyancy disabled, its center stayed fixed in the pool.

ScreenCaptureKit read a unique ID from each submitted frame in three 9.6 s intervals per mode after 2.4 s of warm-up. The runs alternated which mode went first within each pair. Counts span the first through last observed IDs. The longest gap stayed below 12.5 ms in both modes. These measurements describe frame delivery to the window.

Separate render measurements cover simulation, drawing the scene and view cube, multisample resolve, and GPU completion. Each mode ran three sets of 576 frames after 120 warm-up frames, with a fixed 1/120 s simulation step. [Frame IDs, sphere trajectories, render timings and per-run results](floating-sphere-raw.zip)

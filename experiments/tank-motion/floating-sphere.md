# Frame delivery with a wave-driven sphere

The pool rocked in both cases on the same Apple M2 Pro. The test alternated tilt targets of +5° and −5° every 0.8 s at 1760 × 1440 physical scene pixels, 4× MSAA and a 120 FPS target. Both modes used the interactive camera and the same initial sphere position and ripple seed.

| Sphere | Unique window FPS | Unseen / submitted IDs | Window interval, mean / p95 (ms) | Render time, mean / p95 (ms) |
| --- | ---: | ---: | ---: | ---: |
| Held (`G` off) | 119.98 | 0 / 3,456 | 8.33 / 9.28 | 2.00 / 4.38 |
| Free (`G` on) | 119.99 | 0 / 3,456 | 8.33 / 9.33 | 2.25 / 4.52 |

With buoyancy enabled, the sphere’s horizontal and vertical ranges of motion relative to the pool averaged 0.46 and 0.19 sphere diameters across three 9.6 s captures. With buoyancy disabled, its center stayed fixed in the pool.

ScreenCaptureKit read a unique ID from each submitted frame in three 9.6 s intervals per mode after 2.4 s of warm-up. The runs alternated which mode went first within each pair. Counts span the first through last observed IDs. All window intervals stayed below 12.5 ms in both modes. These measurements describe frame delivery to the window.

Separate render measurements cover simulation, drawing the scene and view cube, multisample resolve, and GPU completion. Each mode ran three sets of 576 frames after 120 warm-up frames, with a fixed 1/120 s simulation step. [Frame IDs, sphere trajectories, render timings and per-run results](floating-sphere-raw.zip)

During a fast tow, the water height around the sphere sets the contact line. The thin white arc along the crest disappears on the same trajectory. [Top view before (left) and after (right)](top-waterline.png)

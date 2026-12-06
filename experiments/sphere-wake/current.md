# Surface wake with the view cube

Apple M2 Pro (19 GPU cores), 1760 × 1440 physical scene pixels, 4× MSAA, built-in display and battery power. The test uses the interactive TOP camera, renders the labeled cube each frame and repeats the same horizontal sphere stroke in both directions. Each slow stroke takes 2.40 s and each fast stroke 0.80 s. The earlier wake experiments used a fixed orthographic research camera.

| Stroke | Render time (ms) | Submitted FPS | Unique window FPS | Mean window interval (ms) | P95 window interval (ms) | Unseen / submitted IDs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Slow | 3.75 | 120.02 | 60.00 | 16.67 | 17.85 | 1,154 / 2,306 |
| Fast | 3.65 | 120.00 | 60.00 | 16.67 | 17.97 | 1,152 / 2,306 |

| Stroke | Process CPU (% of one core) | Process footprint (MiB) | GPU active above background (pp) | GPU power above background (W) | Whole Mac power above background (W) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Slow | 8.0 | 329 | 40.9 | 0.52 | 3.91 |
| Fast | 7.9 | 330 | 40.3 | 0.57 | 3.66 |

Render time covers the simulation, scene, overlay, multisample resolve and GPU completion in three runs of 576 frames per speed after 120 warm-up frames. ScreenCaptureKit counted unique window IDs separately in two 9.6 s bouts per speed. Submitted FPS comes from the display-paced resource runs. The capture measures delivery to the window; panel scanout was not independently observed.

Each speed had four active power bouts, alternating which speed ran first. Background for device energy, GPU activity and whole-Mac power is interpolated from the same window frozen before and after each bout. Two of those bouts also sampled the process CPU time and physical footprint. The tables average the per-bout resource readings; frame intervals from window runs are pooled. [Per-run figures](current-runs.csv) · [Raw counters and frame IDs](current-raw.zip) · [Power counter definitions](power.md)

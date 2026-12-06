# Frame pacing during sphere motion

Apple M2 Pro (19 GPU cores), built-in ProMotion display, macOS 27.2.1, AC power, 1760 × 1440 scene pixels, 4× MSAA. The overhead camera and half-submerged sphere follow the geometry of the visual comparison. The trajectory runs from −0.56 to +0.56, then reverses, with smooth acceleration and deceleration. Each one-way stroke takes 2.40 s or 0.80 s. All three native versions use the same drawing and display-link code as their interactive builds.

| Native model | Stroke | Window FPS | Mean interval (ms) | P95 (ms) | P99 (ms) | Unseen / submitted IDs | Intervals >12.5 ms | Offscreen draw mean (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Previous surface flow | slow | 120.00 | 8.333 | 9.38 | 9.58 | 0 / 3459 | 0 | 1.858 |
| Previous surface flow | fast | 120.00 | 8.333 | 9.38 | 9.55 | 0 / 3459 | 0 | 1.892 |
| Submerged-section coupling | slow | 120.00 | 8.333 | 9.41 | 9.59 | 0 / 3459 | 0 | 1.859 |
| Submerged-section coupling | fast | 120.00 | 8.333 | 9.37 | 9.59 | 0 / 3459 | 0 | 1.906 |
| Coupling + dispersive waves | slow | 120.00 | 8.333 | 9.41 | 9.64 | 0 / 3459 | 0 | 1.951 |
| Coupling + dispersive waves | fast | 120.00 | 8.333 | 9.39 | 9.57 | 0 / 3459 | 0 | 1.987 |

Each visible-window condition had three interleaved runs of 9.60 s after 180 warm-up frames. The ball moved according to wall time. The simulation used the measured frame interval, matching the interactive update loop. A 16-bit marker identified each swap. ScreenCaptureKit sampled the focused, visible test window and decoded the marker. Window FPS is the number of intervals between distinct frames divided by their elapsed presentation time, summed within runs. An unseen ID means a submitted frame was absent from the window capture. A long interval is a gap over 12.5 ms between successive distinct frames. The counts describe the compositor capture, not physical panel scanout.

The separate offscreen series used a fixed 1/120 s simulation step. Each sample timed simulation, caustics, scene and panel drawing, 4× MSAA resolve and GPU completion (glFinish), with no presentation wait. Each condition contributed 3 × 576 samples after warm-up. These times include CPU submission and GPU execution.

[Window statistics](timing-window.csv) · [Raw window captures and frame IDs](timing-window-raw.zip) · [Offscreen statistics](timing-offscreen.csv) · [Raw offscreen timings](timing-offscreen-raw.zip)

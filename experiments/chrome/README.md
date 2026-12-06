# Original C port and Chrome on M2 Pro

The original native release and Chrome 158 used the same 1760 × 1440 scene, 4× MSAA, AC power and built-in 120 Hz display. ScreenCaptureKit tracked unique IDs in three runs of 3,600 submitted frames per implementation. In separate 30 s resource runs, CPU and memory were summed across the participating processes. Power is for the whole Mac.

| Window metric | Original native port | Chrome |
| --- | ---: | ---: |
| Unique FPS | 120.00 | 119.99 |
| Missing frame IDs / 10,800 submitted | 0 | 1 |
| Mean frame interval (ms) | 8.333 | 8.334 |
| P95 interval (ms) | 9.50 | 9.79 |
| P99 interval (ms) | 9.69 | 10.21 |

[Per-run window statistics](window-summary.json) · [CPU, GPU, memory and power](resources.json) · [Resource samples](resource-samples.csv) · [Frame traces](frame-traces.zip)

The trace archive includes the per-frame app and window observations used for this table. The original-loop and pacing-experiment CSVs also preserve the earlier swap-interval and display-link trials. Those earlier trials used different pacing modes.

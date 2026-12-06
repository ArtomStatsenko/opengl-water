# Particle pool benchmark

This separate CPU DFSPH experiment used SPlisHSPlasH 3.0.0 and the native pool renderer on an Apple M2 Pro. The experiment reconstructed the water surface from a 3D density field each frame. The sphere followed a prescribed trajectory. The figures below cover a 1760 × 1440 scene with 4× MSAA on the built-in display, on AC power.

| Water particles | Runs in the CSV | Observed window FPS | Physics time per frame |
| ---: | --- | ---: | ---: |
| 2,916 | flush18, flush18b, flush18c | 119.56–120.00 | 4.35–4.43 ms |
| 4,000 | flush20, 6 threads | 118.65 | 6.58 ms |
| 6,912 | paced24, 6 threads | 63.07 | 13.57 ms |

The three 2,916-particle runs used six threads, submitted GPU work before the display signal and reported zero missing IDs. One run still had 3 intervals above 12.5 ms; equal counts alone do not guarantee regular presentation. The CSV also covers other thread counts, scheduling modes and unpaced runs. The interactive app on the main branch uses the two-dimensional surface solver.

![Surface reconstructed from 2,048 particles and from 16,384 particles at the same point on the trajectory](pool-comparison.jpg)

[Complete run table](summary.csv) · [Original frame traces](frames.zip) · [SPlisHSPlasH source revision](https://github.com/InteractiveComputerGraphics/SPlisHSPlasH/tree/043c373094728d599f4b3999a043fe6520bae662)

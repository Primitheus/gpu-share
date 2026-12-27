# Benchmarks

## Linux guest (2026-12-27)

RTX 3070, NVIDIA 620.85.02, QEMU 11.2.0, guest Mesa 26.3.3, Resizable BAR on, desktop
running but nearly idle. `bench/b3.c`, 1 second per test, median of 3 interleaved rounds, ms per frame.
Stock is Arch's virglrenderer 1.3.0-2. Patched is virglrenderer `3103c75` plus our four patches, so the gain includes
upstream's own changes since 1.3.0.

| Test | Native | Stock | Patched |
|---|---|---|---|
| Empty submit + wait | 0.028 | 0.181 | 0.089 |
| 1,000 draws | 0.042 | 2.022 | 0.106 |
| 10,000 draws | 0.414 | 6.082 | 0.667 |
| 50,000 draws | 2.027 | 9.451 | 3.322 |
| GPU-heavy | 69.430 | 76.937 | 72.465 |
| GPU-heavy + 1440p readback | 67.740 | 70.507 | 68.337 |

Raw output: [bench/results](../bench/results). Reproduce a VM column with `BENCH=1 bench/vm/run.sh <build | stock> <driver>`.

## Windows 11 guest (2026-12-20)

Measured before patches 0002 to 0004 and with Resizable BAR off, so not comparable with the table above.

| Test | Result |
|---|---|
| Vulkan, empty submit + wait | 0.216 ms |
| Vulkan, 10,000 draws | 0.989 ms |
| Vulkan, 50,000 draws | 4.716 ms |
| Vulkan, GPU-heavy | 67.1 ms |
| Direct3D 11, 10,000 draws with a buffer update each | 7.5 to 14.6 ms (3 runs) |

Superposition, 1080p Medium: 122.2 fps average on Linux (OpenGL). The guest reached 101.9 fps in Direct3D 11, but that
result is not valid because of an NVIDIA driver bug at that preset ([known issues](known-issues.md)).

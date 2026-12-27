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

## Windows 11 guest (2026-12-27)

Same host, all four patches, Venera 0.2.5, 1440p desktop at 120 Hz.

Superposition 1.1, Direct3D 11, 1080p Extreme, average of 2 runs. Linux runs the same Windows program with Wine and DXVK 3.2.1.

| Setup | Min fps | Average fps | Of Linux |
|---|---|---|---|
| Linux | 37.5 | 55.5 | 100% |
| Guest, Venera's Direct3D 11 | 26.8 | 43.4 | 78% |
| Guest, standard DXVK 3.2.1 | 34.8 | 50.5 | 91% |

The Witcher 3 1.31, Direct3D 11, 1440p, one saved outdoor view without HairWorks, 15 s per run. DXVK row: 4 runs, others 2.

| Setup | 1% low fps | Average fps | Of Linux |
|---|---|---|---|
| Linux | 135 | 184.6 | 100% |
| Guest, Venera's Direct3D 11 | 89 | 115.5 | 63% |
| Guest, standard DXVK 3.2.1 | 109 | 154.1 | 83% |

See [Windows VM](windows-vm.md#use-standard-dxvk-for-direct3d-11) for why DXVK helps.

Cyberpunk 2077 2.51, Direct3D 12, built-in benchmark, 1440p Low with FSR 2, no ray tracing. Warmed up; last row 3 runs, others 2.

| Setup | Min fps | Average fps | Of Linux |
|---|---|---|---|
| Linux (Wine, vkd3d-proton) | 68.9 | 87.3 | 100% |
| Guest, default | 32.7 | 45.4 | 52% |
| Guest, `descriptor_heap` | 52.8 | 68.1 | 78% |

The first run after a guest restart is up to 25% slower. See [Windows VM](windows-vm.md#turn-on-descriptor_heap-for-direct3d-12)
for the setting.

Synthetic tests, ms per frame, median of 3 runs:

| Test | Result |
|---|---|
| Vulkan, 10,000 draws | 0.815 |
| Vulkan, 50,000 draws | 3.674 |
| Vulkan, GPU-heavy | 68.9 |
| Direct3D 11, 10,000 draws with a buffer update each | 6.6 |

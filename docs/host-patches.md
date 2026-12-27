# Host patches

Four patches for virglrenderer `3103c75`, applied in order. They only touch the Venus render server on the host.

| Patch | Problem | Change |
|---|---|---|
| `0001-object-lookup-cache` | Every handle in every command took a lock and a hash lookup, which saturated the decode thread. | Each decoder keeps a small cache of recent lookups. |
| `0002-nvidia-linear-targets` | NVIDIA loses the device (Xid 69) when it renders to a LINEAR image together with a depth buffer or a second colour target. Shared window surfaces are LINEAR. | Such passes are drawn in a private tiled image and copied back. Covers `vkCmdBeginRendering` only. |
| `0003-import-type-and-vram-overflow` | NVIDIA refuses to import another process's system memory as a VRAM type. Allocations also fail when VRAM is full, and the guest finds out too late. | The server picks a memory type the driver accepts, and falls back to system memory when VRAM is full. Failures are logged. |
| `0004-guest-heap-sizes` | Guests were told they had all 8 GB, and could use up the small CPU-visible VRAM heap that exists when Resizable BAR is off. | Each guest process is told what is free when it starts, minus 768 MB. The small heap is hidden. |

Use 0003 and 0004 together: with 0004 alone, the Windows desktop crash-loops.

## Already fixed upstream

NVIDIA's driver wakes waiters on SYNC_FD-exportable fences only every 10 ms, and virglrenderer 1.3.0 made every
fence exportable. Upstream commit `9dd1721` fixes this. `bench/w.c` measures it.

## Scanout

NVIDIA imports LINEAR dma-bufs only as external textures, so stock QEMU shows a black screen.
The Windows VM uses the `yttrium` branch of arehnman/yttrium-qemu (`3001a07`), which handles this.

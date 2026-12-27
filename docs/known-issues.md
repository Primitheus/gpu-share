# Known issues

- **Wrong Direct3D 11 shadows in Superposition** at shader quality High or lower. This is an NVIDIA driver bug, not ours:
  it also happens with DXVK on the host, without a VM ([DXVK #3405](https://github.com/doitsujin/dxvk/issues/3405)).
  Use the Extreme preset, which draws correctly.
- **Few games are tested.** The Witcher 3 and Cyberpunk 2077 run well. Another game crashed when VRAM ran out and then ran very slowly. Patches 0003 and 0004 target
  that, but have not been tested with the game since.
- **`vkCmdBeginRenderPass` is not covered** by the LINEAR image workaround (patch 0002).
- **Refresh rate** is fixed at 60 Hz in Venera unless the driver is patched and signed again.

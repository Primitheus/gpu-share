# Known issues

- **Wrong Direct3D 11 shadows.** In Superposition, shadow edges are jagged and the inside of some shadows is lit.
  OpenGL looks right. Standard DXVK 3.2.1 shows the same fault, so Venera's Direct3D layer is not the cause. DXVK, Venus and
  virglrenderer are all still possible. Next test: the Windows version on the host with Wine and the same DXVK.
- **Games are unconfirmed.** One game crashed when VRAM ran out and then ran very slowly. Patches 0003 and 0004 target
  that, but have not been tested with the game since.
- **`vkCmdBeginRenderPass` is not covered** by the LINEAR image workaround (patch 0002).
- **Refresh rate** is fixed at 60 Hz in Venera unless the driver is patched and signed again.

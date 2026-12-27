# Windows VM

Windows 11 under libvirt (`qemu:///session`), with the Venera 0.2.5 driver: yttrium's kernel driver plus DXVK and
vkd3d-proton. Test signing is on in the guest.

Copy `testvm/local.example.json` to `testvm/local.json` and set your own paths before using the scripts in `testvm/`.

| Script | Purpose |
|---|---|
| `qemu-boxed` | The emulator libvirt starts. Runs QEMU and the render server in bubblewrap: no home folder, no other processes, base disk read-only. |
| `virtiofsd-boxed` | Shares only the listed game folders with the guest. |
| `mkxml.py` | Rewrites the libvirt XML (`testvm/win11-gputest.xml`, not included) for the shared GPU: `spicegl` or `headless`. |
| `guest-exec.py` | Runs a PowerShell command in the guest through the guest agent. |
| `bench.ps1` | Runs the Direct3D 11 and Vulkan benchmarks in the guest. |
| `patch-refresh.py` | Changes the 60 Hz refresh rate compiled into Venera 0.2.5.193. The result must be signed again. |

## Use standard DXVK for Direct3D 11

Copy `d3d11.dll` and `dxgi.dll` from the x64 folder of [DXVK](https://github.com/doitsujin/dxvk/releases) next to a 64-bit
game's exe (x32 for a 32-bit game). Do not do this in games with anti-cheat.

Older programs show frames with the "blt" method. With Venera's own Direct3D 11, each of those frames is read back by the CPU
and uploaded again: about 1.5 GB/s over PCIe in Superposition, and 5 ms per frame. DXVK shows frames through Vulkan and
avoids it.

Games that use the newer "flip" method can gain too: The Witcher 3 went from 115 to 154 fps. The cause there is not known yet;
the GPU was 77% busy before and 91% after.

Moving the shared images to video memory does not help: the CPU still reads them, which is far slower from there.

## Notes

- The host kernel and NVIDIA driver are still shared with the guest, so this is not strong isolation.
- The disk is an overlay: never start the base VM while the overlay is in use.
- Do not run one Steam library from the host and the guest at the same time.

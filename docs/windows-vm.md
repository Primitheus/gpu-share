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

- The host kernel and NVIDIA driver are still shared with the guest, so this is not strong isolation.
- The disk is an overlay: never start the base VM while the overlay is in use.
- Do not run one Steam library from the host and the guest at the same time.

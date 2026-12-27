# gpu-share

Share one NVIDIA GPU between a Linux desktop and a virtual machine, with 3D acceleration in both at the same time.
No passthrough and no second GPU.

Guest Vulkan (or Direct3D through DXVK) → Venus over virtio-gpu → patched virglrenderer → NVIDIA's Vulkan driver.

**Status:** experimental. A Windows 11 guest runs its desktop on the shared GPU. Games are not tested yet;
see [known issues](docs/known-issues.md).

## Performance on an RTX 3070

Milliseconds per frame, lower is better. Linux guest, offscreen 2560x1440, median of 3 runs.

| Test | Native | VM, stock | VM, patched |
|---|---|---|---|
| 1,000 draws | 0.04 | 2.02 | 0.11 |
| 10,000 draws | 0.41 | 6.08 | 0.67 |
| 50,000 draws | 2.03 | 9.45 | 3.32 |
| GPU-heavy | 69.4 | 76.9 | 72.5 |
| GPU-heavy + CPU readback | 67.7 | 70.5 | 68.3 |

In a Windows 11 VM, Superposition (Direct3D 11, 1080p Extreme) reaches 50.5 fps against 55.5 on Linux, or 91%.
The Witcher 3 (1440p) reaches 154 fps against 185, or 83%. Cyberpunk 2077 (Direct3D 12, 1440p Low) reaches 68 against 87, or 78%.

The table shows synthetic tests, not games. "Patched" is upstream main plus our patches; "stock" is release 1.3.0. Setup, Windows numbers and raw results: [benchmarks](docs/benchmarks.md).

## Build

```sh
git clone https://gitlab.freedesktop.org/virgl/virglrenderer.git virglrenderer-next
cd virglrenderer-next && git checkout 3103c75
for p in ../patches/*.patch; do git apply "$p"; done
meson setup build-budget -Dvenus=true -Dbuildtype=release && ninja -C build-budget
```

Then run the benchmark and checks in a throwaway Linux guest (needs QEMU, KVM and Arch's `vulkan-virtio` package):

```sh
bench/vm/run.sh "$PWD/virglrenderer-next/build-budget" /usr/lib/libvulkan_virtio.so
```

## Docs

- [Host patches](docs/host-patches.md): what each patch changes and why
- [Windows VM](docs/windows-vm.md): how the guest is set up
- [Benchmarks](docs/benchmarks.md)
- [Known issues](docs/known-issues.md)

## License

[MIT](LICENSE). The files in `patches/` modify virglrenderer, which is also MIT (Copyright 2020-2021 Google LLC for the
files changed). QEMU, Venera and the other tools used are not included and have their own licenses.

## Support

Consider Contributing by running Benchmark tests and I welcome PRs.

[Support Me on Ko-fi](https://ko-fi.com/primitheus)

#!/bin/bash
# Boot a throwaway Linux guest (no disk, no window) and run the Venus benchmarks and checks in it.
# usage: run.sh <virglrenderer build dir | stock> <libvulkan_virtio.so from Arch's vulkan-virtio package>
# BENCH=<seconds per test>: only the timing benchmark, no checks.
set -e
H=$(cd "$(dirname "$0")" && pwd); V=$1; ICD=$2; O=$(mktemp -d); R=$O/root; K=/usr/lib/modules/$(uname -r)
[ -f "$ICD" ] || { sed -n 2,4p "$0"; exit 1; }
mkdir -p $R/{proc,sys,dev,tmp,usr/lib,t}; ln -s usr/lib $R/lib; ln -s usr/lib $R/lib64
for t in b3 bud churn coh lin w; do gcc -O2 $H/../$t.c -o $R/t/$t -lvulkan -lpthread; done
cp $H/../{v,f}.spv $R/t/; cp $ICD $R/usr/lib/libvulkan_virtio.so
echo '{"ICD":{"api_version":"1.4.0","library_path":"/usr/lib/libvulkan_virtio.so"},"file_format_version":"1.0.0"}' > $R/t/v.json
for b in $R/t/b3 $ICD; do ldd $b | grep -o '/[^ ]*'; done | sort -u | while read l; do cp -L $l $R/usr/lib/; done
zstd -dqf $K/kernel/drivers/virtio/virtio_dma_buf.ko.zst -o $R/a.ko
zstd -dqf $K/kernel/drivers/gpu/drm/virtio/virtio-gpu.ko.zst -o $R/b.ko
gcc -O2 -static $H/init.c -o $R/init; (cd $R && find . | cpio -o -H newc --quiet | zstd -3 -q > $O/initrd)
[ $V = stock ] || export LD_LIBRARY_PATH=$V/src RENDER_SERVER_EXEC_PATH=$V/server/virgl_render_server
timeout 150 qemu-system-x86_64 -name gpushare-test -enable-kvm -cpu host -smp 4 -m 3G \
  -object memory-backend-memfd,id=m,size=3G,share=on -machine q35,memory-backend=m -nodefaults -no-user-config -vga none \
  -device virtio-vga-gl,hostmem=4G,blob=true,venus=true -display egl-headless,rendernode=/dev/dri/renderD128 \
  -serial file:$O/log -kernel $K/vmlinuz -initrd $O/initrd -append "console=ttyS0 quiet loglevel=4 ${BENCH:+BENCH=$BENCH}" -no-reboot || echo "qemu failed: $?"
tr -d '\r' < $O/log; echo "log: $O/log"

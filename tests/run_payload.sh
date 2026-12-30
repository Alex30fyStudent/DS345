#!/bin/sh
# Builds the payloads for a fake kernel address and runs them in qemu.
# Needs: gcc-powerpc64-linux-gnu, qemu-user, python3
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cp -r src "$tmp/src"
P=powerpc64-linux-gnu-
rm -f "$tmp"/src/kernel/*.code
K='-DDS345_TEST_CLOCK -D"DS5K_K(x)=(0x40000000ULL+(x))"'
(cd "$tmp/src/kernel" && rm -f *.elf ds???.bin ds??.bin &&
 make -s ds5kl.bin ds4kl.bin ds5k.bin ds5p.bin ds4k.bin ds4p.bin ds5g.bin PREFIX=$P \
      EXTRA_CFLAGS="-mabi=elfv1 -fno-pic -no-pie -Wl,--no-warn-rwx-segments,--build-id=none $K")
${P}gcc -O1 -static -mabi=elfv1 -fno-strict-aliasing -DDS345_TEST_CLOCK -Wall '-DDS5K_K(x)=(0x40000000ULL+(x))' \
	tests/test_payload.c -o "$tmp/t"
qemu-ppc64 "$tmp/t" "$tmp/src/kernel/ds5k.bin" "$tmp/src/kernel/ds4k.bin" "$tmp/src/kernel/ds5g.bin"
# the lightbar builds of ds5k and ds4k
qemu-ppc64 "$tmp/t" "$tmp/src/kernel/ds5kl.bin" "$tmp/src/kernel/ds4kl.bin" "$tmp/src/kernel/ds5g.bin" light
# the same again, loaded by the plugin's own code
${P}gcc -O1 -static -mabi=elfv1 -fno-strict-aliasing -DDS345_TEST_CLOCK -DPLUGIN -Itests/plugin_stubs \
	'-DDS5K_K(x)=(0x40000000ULL+(x))' tests/test_payload.c -o "$tmp/p"
qemu-ppc64 "$tmp/p" "$tmp/src/kernel"

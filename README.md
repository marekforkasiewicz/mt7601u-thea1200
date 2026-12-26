# MT7601U (USB 148f:7601) Wi-Fi for THEA1200 / Pandory1200

Backport of the Linux 4.2 `mt7601u` driver to the stock THEA1200 kernel 3.10.65 (Allwinner H6, aarch64).

> Community / unofficial. Not from Retro Games Ltd or the Pandory authors. Use at your own risk — you are loading a kernel module into your console. Shared in case it helps others get a cheap USB Wi-Fi dongle working.

**Prebuilt module:** download `mt7601u.ko` from the [Releases](../../releases) page. Or build it yourself from `src/` (see Build below). This repo holds the source, patch, kernel config and symbol CRCs.

## Supported hardware
- USB ID `148f:7601` — MediaTek MT7601U, the chip in many cheap single-band 150 Mbit dongles.
- 2.4 GHz only (hardware limit). No 5 GHz.

## Firmware
- The chip firmware is compiled into the module (`src/mt7601u_fw_builtin.h`), so you do **not** need `mt7601u.bin` on disk even though `modinfo` lists it. Firmware licence: `LICENCE.firmware`.

Status: early. Tested on one console with one dongle: load, scan, WPA2-PSK association, DHCP, ping.
Rate control works: TX status is fed back to minstrel_ht. Raw TCP on a busy 2.4 GHz channel (-53 to -61 dBm): 3-22 Mbit/s sending with identical settings, 9-20 Mbit/s receiving. One few-minute spell of ~45% packet loss was seen with an earlier build, cause unknown.
The extra `CONFIG_*` flags make `struct device` 640 bytes, as in the stock kernel. debugfs is off on purpose: `struct inode` also differs from the public tree and opening the files caused an oops.
Not tested: long uptime, unplug/replug, 40 MHz channels, AP/monitor mode. Module unload and reload works.
2.4 GHz only (hardware limit). Autostart: works when `mt7601u.ko` is placed in `/lib/modules` of the Pandory image and added to the module list in `/bin/wifi-autostart` after `mac80211` (tested on one boot).

## Try it (one session, module not installed yet)
    insmod /lib/modules/average.ko; insmod /lib/modules/cfg80211.ko; insmod /lib/modules/mac80211.ko
    insmod mt7601u.ko
    wifi connect
Check: `dmesg | tail`, `ip link` (expect a `wlan*`), `iw dev`.

## Install (survives reboot)
On the Pandory image (USB stick):
1. Copy `mt7601u.ko` into `/lib/modules/` of the Pandory rootfs.
2. In `/bin/wifi-autostart`, add `mt7601u` to the module list **after** `mac80211` (it depends on `cfg80211`/`mac80211`).
3. Plug in the dongle, then power-cycle the console (unplug the power for about 5 seconds). `reboot -f` over SSH hung our console. Wi-Fi comes up when Pandory starts.

Verify the module matches your kernel before loading — see Pitfalls (`CONFIG_NR_CPUS` and CRCs are console-specific). The `.ko` here is built for `vermagic 3.10.65 SMP preempt mod_unload modversions aarch64`; if yours differs, rebuild from `src/`.

## Build
- Kernel tree: github.com/oleavr/rgl-a500-mini-linux-3.10 (commit 77b22827), config `kernel.config`
- `Module.symvers`: symbol CRCs collected from the stock modules of the console
- Compiler: AOSP aarch64-linux-android-4.9 (branch nougat-release)
- `make -C <kernel> ARCH=arm64 CROSS_COMPILE=aarch64-linux-android- M=$PWD/src CONFIG_MT7601U=m KCFLAGS="-fno-pic -DCC_HAVE_ASM_GOTO -DCONFIG_PINCTRL=1 -DCONFIG_DMA_CMA=1 -DCONFIG_IOMMU_API=1 -DCONFIG_ARM64_DMA_USE_IOMMU=1 -DCONFIG_NEED_SG_DMA_LENGTH=1" modules`, then `strip --strip-debug`

## Pitfalls we hit
- `CONFIG_NR_CPUS` must be 4. With 8, `queue_work()` from the module targets a CPU that does not exist and the kernel oopses in `__queue_work`. CRC checks do not catch this.
- Without `-DCC_HAVE_ASM_GOTO`, `struct module` has the wrong size with this compiler.
- 3.10 has no `status.status_driver_data`; the packet length is kept in `driver_data[4]`, which does not overlap the rate table.
- `skb_put_padto()` must be able to expand the skb.

## Checksums (`mt7601u.ko` in this package)
    sha256  460e47551f08a15b781623a19e228e46a48b98f7ffb792a14dd90260bb5bd64b
    md5     77fabbd394c4546a02f5c5adfd952a72

## Licences
Driver: GPL-2.0, full text in `COPYING` (Felix Fietkau, Jakub Kicinski and others, see file headers). Firmware: see `LICENCE.firmware`.

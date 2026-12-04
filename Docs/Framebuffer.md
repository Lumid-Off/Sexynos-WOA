# The sboot framebuffer

`SimpleFbDxe` does not program DECON or the DSI link. sboot has already brought
the panel up and left a linear surface scanning out, and the driver just writes
into it.

## Where the address comes from

**sboot publishes it.** It is on the kernel command line as
`s3cfb.bootloaderfb=0xcc000000`, read off a device running G950FXXUCDVG6:

```
adb shell cat /proc/cmdline
```

That is the authoritative value and is what `PcdFrameBufferBase` is set to. The
geometry checks out against the panel and `/sys/class/graphics/fb0/stride`
(1440x2960, 5760 bytes per line, 32 bpp).

Re-read the command line if the phone is ever moved to a different firmware
revision; there is no guarantee the carve-out stays put.

The register-based detection below is kept as a fallback (set
`PcdFrameBufferBase` to 0 to use it), and as a cross-check.

It is not in the device tree — the kernel never needs it, because the DECON
driver reprograms the display from scratch on probe and allocates its own
buffers. Nothing in `exynos8895.dtsi` or the dreamlte board files records where
the bootloader's surface was.

It is, however, still in the hardware while sboot's image is on screen. The DMA
channel feeding DECON_F holds the base address, the line pitch and the pixel
format, so the driver reads them at startup:

| Register | Offset | What we take from it |
|---|---|---|
| `IDMA_IN_BASE_ADDR_Y` | 0x40 | framebuffer base |
| `IDMA_SRC_SIZE` | 0x10 | line pitch (`SRC_WIDTH`, in pixels) |
| `IDMA_IMG_SIZE` | 0x18 | displayed width and height |
| `IDMA_IN_CON` | 0x08 | pixel format, bits [15:11] |

The channel is **idma_g0 at 0x12851000**: `exynos8895.dtsi` gives `decon_f` a
`default_idma = <0>`, and the `dpp0` alias resolves to `dpp@0x12851000`. Note
that this is *not* the DECON register block at 0x12860000 — the buffer address
lives in the DMA block, which is a separate node. Offsets come from
`drivers/video/fbdev/exynos/dpu/regs-dpp.h`, mirrored under `reference/dpu/`.

The kernel corroborates the format: `decon_core.c` sets up its own fb console
with `config.format = DECON_PIXEL_FORMAT_BGRA_8888`.

## What can still go wrong on first boot

**The IOMMU.** The DPU sits behind `sysmmu_dpu*`. If sboot leaves it enabled,
the value in `IDMA_IN_BASE_ADDR_Y` is an IO virtual address, and following it
with the CPU would land somewhere arbitrary. `IsWithinDram()` catches this: the
address is checked against the three DRAM banks, and detection fails cleanly
instead of corrupting memory. The serial log says so explicitly if it happens.

**The pixel format convention.** `regs-dpp.h` names formats from the most
significant byte of the 32-bit word down, so `ARGB8888` is a little-endian word
`0xAARRGGBB` — bytes B, G, R, A in memory, which is UEFI's
`PixelBlueGreenRedReserved8BitPerColor`. If the first boot comes up with red and
blue swapped, `TranslatePixelFormat()` is where that convention was misread;
swapping the two case groups fixes it.

**Detection failing entirely.** Then the PCDs take over. Setting

```
gExynos8895TokenSpaceGuid.PcdFrameBufferBase|0x<address>
```

in `[PcdsFixedAtBuild.common]` of `Exynos8895Pkg.dsc` overrides the detected
values wholesale; width, height and stride PCDs are already set for the s6e3ha6
panel (1440x2960, unpadded).

## Cross-checking from a running device

Worth doing once to confirm the detected address is sane. From a TWRP adb shell
(root, and it does not disturb the installed system):

```
cat /proc/iomem | grep -i -E 'fb|decon|dpu'
dmesg | grep -i -E 'bootloader|fb start addr|decon'
cat /sys/class/graphics/fb0/virtual_size /sys/class/graphics/fb0/stride
```

`decon_core.c` prints `fb start addr = 0x...` when it sets up its own console,
which is the kernel's buffer rather than sboot's — useful as a sanity check on
the geometry, not as the address to use.

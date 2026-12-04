# USB host on dreamlte

The goal is a USB keyboard and a USB stick: real arrow keys instead of the four
buttons, and somewhere to load an `.efi` from that is not the firmware volume.
Everything above the controller is stock edk2 - `XhciDxe`, `UsbBusDxe`,
`UsbKbDxe`, `UsbMassStorageDxe`, `PartitionDxe`, `FatPkg` - so the work is all
in getting the controller into host mode and handing it to `XhciDxe`.

## What the hardware is

| Block | Address | Source |
|---|---|---|
| DWC3 controller | 0x10C00000, 64 KB, SPI 337 | `exynos8895.dtsi` `udc: usb@10C00000` |
| USB-DRD PHY | 0x10E00000 and 0x10E10000, 256 B each | `usbdrd_phy0: phy@10E00000` |
| PHY refclk tweak | 0x10E50070 | `usbphy-refclk` subnode |
| PMU PHY control | 0x16480000 + 0x704 | `samsung,pmu-syscon`, `EXYNOS_USBDEV_PHY_CONTROL` |
| MUIC (OTG, VBUS) | max77865 on I2C, addr 0x66 | `exynos8895-dreamlte_common.dtsi` |
| PHY regulators | `vdd_ldo6` (HS), `vdd_ldo10` (SS) | `usb_notifier` node |

The controller itself is a stock Synopsys DWC3 - `compatible = "synopsys,dwc3"`
inside the Samsung wrapper - so its registers are exactly the ones in
`drivers/usb/dwc3/core.h`, and `GCTL[13:12]` is what selects host, device or OTG.
dreamlte asks for `dr_mode = "otg"`, `maximum-speed = "super-speed"`.

The PHY is the part that is Samsung's own. Mainline has no
`samsung,exynos8895-usbdrd-phy`; the driver only exists downstream, split in two:

- `drivers/phy/phy-exynos-usbdrd.c` - the platform glue, and
- `drivers/phy/phy-samsung-usb3-cal.c` - about 1500 lines of register sequence,
  tuning tables and OTP reads that do the actual work.

## What sboot leaves behind

Measured on hardware by the probe, first boot with it in:

```
PMU  PHY_CONTROL     0x00000000      DWC3 GSNPSID       0x5533280A
PHY  +0x00           0x00010000      DWC3 GCTL          0x30C12004
PHY  +0x04           0x00000000      DWC3 GSTS          0x3E800000
PHY  +0x08           0x0B000000      DWC3 GHWPARAMS0    0x4020400A
PHY  +0x10           0x00000000      DWC3 GUSB2PHYCFG0  0x40102540
PHY2 +0x00           0x00010000      DWC3 GUSB3PIPECTL0 0x010C0002
                                     DWC3 DCFG          0x00000804
                                     DWC3 DSTS          0x00520004
```

Which says:

- **The controller is clocked.** `GSNPSID` is 0x5533280A - a stock DWC3
  revision 2.80a - so the whole CMU question never arises. sboot leaves the
  block running.
- **It is in device mode.** `GCTL[13:12]` is 2, and `GSTS[1:0]` agrees. That is
  download mode's controller, left configured: `DCFG` says SuperSpeed, address
  0, and `DSTS` has the link in SS.Disabled with nothing attached.
- **The PHY register file answers**, and its first word is non-zero (0x00010000),
  which is the case the CAL layer handles by moving its whole register map four
  bytes up. Every Samsung offset in `PlatformConfig.h` already has that shift
  applied.
- **`LINKSYSTEM` (raw +0x08) reads 0x0B000000**, so `PHY_POWER_DOWN` (bit 30) is
  clear; this alone does not establish PHYTEST power state.
- **But the PMU still has it isolated** - `USBDEV_PHY_CONTROL` reads 0, so bit 0
  was never set or was put back. That is the first thing the driver does.

## Current bring-up sequence

The early inference that a responding PHY register file meant the analog PHY
was already running was disproved by PHYTEST 0x0C on the fifth test. The sixth
test cleared HSP power-down and detected a connection, but assigning a USB
address timed out. See HardwareValidation.md for per-image evidence.

1. Release PMU isolation at 0x16480704 bit0.
2. Select the DT reference source at 0x10E5007C bit24, force QACT, select the
   internal differential reference and UTMI free clock, pulse port reset and
   clear primary HSP power-down. PLL/analog tuning is inherited from sboot.
   SuperSpeed orientation/calibration remains unimplemented.
3. Reset DWC3 interfaces and core, select host role, set UTMI pull-downs and
   force link BVALID/VBUSVALID for this board's `is_not_vbus_pad`.
4. Negotiate a safe CCIC source state, route MUIC USB lines to the AP and enable
   charger OTG boost. Host controller PP alone does not establish physical VBUS.
5. Register a non-coherent xHCI MMIO device with the stock edk2 USB stack.

The ninth UEFI test logs successful address assignment and installation of
keyboard input protocols; the user reports illumination but no key response.
Console policy registers a USB boot-keyboard class path before asynchronous
enumeration. The tenth image (`boot-acpi-otg-conin10.img`) was confirmed by the
user to accept keyboard input in UEFI. The same
adapter and keyboard have also enumerated in the recovery kernel.

## Earlier VBUS investigation

With the core in host mode and the PHY told to pull D+ and D- down, both root
ports read `PORTSC` 0x000002A0: `PP` set, `CCS` clear, link in RxDetect. xHCI
thinks the ports are powered because `PP` is its own bit; on this board nothing
is wired to it. The 5 V comes from the max77865 MUIC, which is also the switch
deciding whether D+ and D- reach the PHY at all, and it is behind I2C at
`hsi2c@10970000`. There is an S2MM005 CC controller in the path as well -
`ccic-s2mm005_01.dtsi` is included by every dreamlte board file - which is what
decides the port role on a Type-C connector.

An externally powered OTG hub sidesteps the boost but not the switch, so it is
worth trying if one is to hand, and proves the D+/D- path in one go.

The probe reads the bus registers, and they say sboot never used it: `CTL`,
`CONF`, `TIMING_FS3` and `TRANS_STATUS` all read zero, but they *read* - no
abort - so the block is clocked and simply untouched. Nothing to inherit, so
`Library/ExynosI2cLib` sets the bus up itself.

That library has one thing the kernel driver does not have to guess at: the
input clock. It asks the clock framework; nothing here can, so the timing is
programmed for 200 MHz, the top of the plausible range. The error only runs one
way - a slower real clock gives a slower bus, and I2C has no minimum speed -
while guessing low would overrun it.

The first use of it is a scan rather than a read, because the address is not
obvious either: the device tree says 0x66, `max77865-private.h` calls the MUIC
block 0x4A as an eight-bit address, and the mfd driver invents more for the
sub-blocks. A scan turns "which address" and "does the bus work at all" into one
answer. It is read-only; enabling a 5 V boost into a connector that may have a
host or a charger on the other end is not a thing to do before the bus is known
to work.

## The probe

`Library/PlatformBootManagerLib/UsbProbe.c` reads the registers above and prints
them on the panel before the menu opens. It answers the one question the device
tree cannot: how much of this sboot already did.

Reads only, and every read is guarded. An unclocked block on this SoC does not
read as zero, it takes a synchronous external abort - the same fault that killed
the first flash when the UART was touched - so the probe installs its own
handler on the abort vector, steps the faulting load over by four bytes and
prints `-- no answer --` instead of taking the firmware down. Without that a
probe of a dead block would cost a reflash.

It now runs after `Dwc3HostDxe`, so what it prints is the state the driver left
things in, not sboot's. Measured with the switch in:

```
DWC3 GSTS        0x3E800001     CURMOD = 1, the core really is a host
XHCI CAPLENGTH   0x01000020     a valid xHCI 1.0 register file
XHCI HCSPARAMS1  0x02000140     2 root ports, 64 slots
PHY  LINKPORT    0x00002270     one U2 and one U3 port, neither disabled
```

Which leaves only what happens on the wire, and that is what the port rows are
for. They separate the two ways this can still fail:

- **no `connected` on any port** - nothing arrived electrically. VBUS first
  (see above), then the cable, then the PHY host configuration.
- **`connected` but zero devices enumerated** - the bus is live and the problem
  is above it, in xHCI or the USB bus driver, where the debug log has plenty to
  say.

Delete the probe, its header and the call in `PlatformBootManagerAfterConsole`
once the host driver is in.

## Current source corrections (2026-10-19)

The added OTG path uses the MAX77865-specific MUIC register map: CONTROL1 is
0x19, CONTROL2 is 0x1A, and Samsung's USB AP switch value is 0x89. The earlier
0x0C/0x0D map belongs to a different layout and cannot configure this chip.
Charger writes go only to slave 0x69, never the top-system address. The path
unlocks CHGPROT in CNFG_06, selects 5.020 V in CNFG_11, enters boost mode,
waits 100 ms and enables OTG. Register writes are read back and failures logged;
a failed mode transition attempts to restore the original mode.

The Type-C controller is on HSI2C30 (0x10950000, USI12_1, gpe4[6:7]), as
specified by Samsung's `ccic-s2mm005_01.dtsi`. HSI2C31 is not the CCIC bus.
S2MM005 needs a two-byte, high-byte-first register index. The driver reads
FUNC_STATE's upper byte at 0x0023 and permits boost only when ATTACH_DONE,
IS_SOURCE and IS_DFP are set, with no VBUS/CC short indication. An existing
CHGIN supply also prevents enabling boost. MUIC uses HSI2C32, with USI13's
UART preserved; pin configuration changes only the selected bus's pins.

This is boot-time initialization: attach the OTG adapter/device before boot.
There is no role-change or unplug state machine yet. If S2MM005 is not already
running/negotiating under sboot, role detection will fail closed and its
initialization needs further bring-up. Neither physical VBUS nor enumeration
has been validated with these changes. The old status sections above describe
previous experiments, not validation of this sequence.

Primary references used for corrections:

- https://github.com/jesec/android_kernel_samsung_universal8895/blob/tw-7.0/drivers/muic/universal/muic_regmap_max77865.c
- https://github.com/jesec/android_kernel_samsung_universal8895/blob/tw-7.0/drivers/battery_v2/max77865_charger.c
- https://github.com/jesec/android_kernel_samsung_universal8895/blob/tw-7.0/arch/arm64/boot/dts/exynos/ccic-s2mm005_01.dtsi
- https://github.com/jesec/android_kernel_samsung_universal8895/blob/tw-7.0/include/linux/ccic/s2mm005.h

For recovery diagnostics, connect the phone in TWRP and run
`python3 Tools/collect_device.py`. It reads identity, kernel logs, I2C device
names and exposed USB role attributes into `out/device-...`; it performs no
flashing, register writes or role changes. While connected to the Mac the phone
will normally be a USB device, not an OTG host; these logs establish board
wiring and kernel state, not successful host operation.


### First test: I2C timeout

The first hardware test reached the UEFI console but no MUIC address replied,
and the CCIC role read timed out. The downstream controller driver enables its
TRANSFER_DONE event even when polling; the previous firmware disabled all such
events. The second image enables completion/error events while leaving the GIC
source alone, uses the downstream MASTER-only control value, and resets the
controller after a failed transaction. It displays post-init controller and GPIO
registers and probes the four known PMIC subaddresses rather than all slaves.

`python3 Tools/check_i2c.py --edk2 /path/to/edk2` checks message framing,
repeated STARTs, polling-event enablement, error decoding and recovery against a
small MMIO model with sanitizers. It cannot validate physical clocks, pinmux or
I2C electrical behavior. A second hardware test remains necessary.


### Second test: I2C works, CCIC role blocks VBUS

The second boot found the MUIC/PMIC/charger/fuel-gauge addresses, and the CCIC
read succeeded with high byte 0x08. No USB peripherals enumerated. The current
source supersedes the earlier single-byte ATTACH_DONE/IS_SOURCE/IS_DFP gate:
it reads complete FUNC_STATE and LP_STATE blocks and uses source PD states
3..7, as Samsung's `process_cc_attach` does before enabling external 5 V.

A bounded Source request uses `03 12` (detach), a one-second delay, then `03 13`
(Source) at CCIC register 0x0010. Failed attachment requests DRP with
`02 01 00 50 03`. These are register commands, not a CCIC firmware update.
The path retains CHGIN, water and short checks. Source policy is still boot-time
only; this does not implement runtime unplug or role-swap handling.

The charger watchdog WDTEN bit is disabled while configuring OTG, since no
firmware service pets it. The panel prints full CCIC function/low-power words
and charger INPUT/MODE/PROTECT/VBYP to identify the remaining hardware state.


### Third test: missing power-negotiation start

The working recovery trace confirmed the AK820 (320f:505b) enumerates. Its
CCIC transitions from PD 14 to PD 3 immediately after the kernel's alternate
start / power-negotiation start commands. Role selection alone in the third
firmware did not reach a source-ready state, leaving charger MODE 0x15 and
VBYP zero.

The fourth image sends `03 31` followed by `03 42` to 16-bit register 0x0010,
then waits for the existing source-ready policy. It also clears MUIC
CONTROL1_BC bit 0 before routing D+/D- and preserves CONTROL2, following the
working kernel's register trace. Hardware success remains to be tested.

Reference: [Samsung ccic_alternate.c](https://github.com/jesec/android_kernel_samsung_universal8895/blob/tw-7.0/drivers/ccic/ccic_alternate.c).


### Fourth test: source established, link still sees no device

PD 3, MUIC 0x89 and charger VBYP 0x16 were reached, but neither xHCI port
reported a connection. The active DT contains `is_not_vbus_pad`: the fifth
image sets LINKSYSTEM FORCE_BVALID/FORCE_VBUSVALID, as Samsung PHY CAL does.
Host mode still clears the separate UTMI external-valid override. The fifth
image also retains charger BUCK, matching the working kernel mode without the
unserviced watchdog, and exposes PHY power/line state in the read-only probe.

Reference: [Samsung PHY CAL](https://github.com/jesec/android_kernel_samsung_universal8895/blob/tw-7.0/drivers/phy/phy-samsung-usb3-cal.c).


### USB2 power state after the fifth hardware test

PHYTEST reads 0x0C, so the earlier assumption that sboot left the PHY powered
was false. Dwc3HostDxe now restores QACT, digital supply and primary HSP power
before the DWC3 interface reset. The sequence follows Samsung CAL; PLL/analog
tuning and SSP orientation setup remain inherited/unimplemented. See
HardwareValidation.md for measured values and the sixth-image test status.

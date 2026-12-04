# Sexynos-WOA

**English** · [Русский](README.ru.md)

Windows 11 ARM64 on the Samsung Galaxy S8 (Exynos 8895, `dreamlte`).

![Galaxy S8 mockups showing the Sexynos-WOA boot menu and a Windows 11 desktop on the device](Docs/banner.png)

*Left: UEFI preview. Right: on-device Windows screenshot.* [Vector banner](Docs/banner.svg)

[Install Windows](Docs/INSTALL.md) · [Build UEFI and drivers](Docs/BUILD.md) · [Instructions for an installation agent](AGENTS.md)

## Tested configuration

| Component | Version or configuration |
| --- | --- |
| Device | Exynos Galaxy S8 (`dreamlte`). Project records cover SM-G950F and SM-G950N. |
| Windows | Windows 11 **Pro ARM64 22H2**, OS build **22621.1265** |
| Firmware | Samsung S-Boot → Sexynos-WOA EDK II UEFI in `BOOT` |
| Windows boot chain | ARM64 `bootmgfw.efi` on the ESP → `winload.efi` → Windows on UFS. The archived expanded ESP has `bootmgfw.efi` **22621.5337**. The staged, patched `winload.efi` reports **22621.1194** in its PE version resource. The embedded fallback `BOOTAA64.EFI` is **22621.1**. |
| Recovery | TWRP in `RECOVERY`, accessible from the boot menu |

## Hardware status

| Feature | Status | Details |
| --- | --- | --- |
| UEFI menu and UFS boot | Working | Boot Windows, open UEFI Settings or reboot to TWRP. |
| USB Host | Working | Windows uses its inbox xHCI driver. |
| Touchscreen | Working | Up to 10 simultaneous touches. |
| Wi-Fi | Working | BCM4361 scans 2.4/5 GHz and connects with WPA2. |
| Mali-G71 display and D3D11 | **Unstable** | Hardware rendering works. Desktop composition can trigger black screens, GPU timeouts and BSODs. Stable 60 FPS is unverified. |
| Hardware buttons | Working | Volume, Power and Bixby. |
| Battery and RGB LED | Working | Fuel gauge, charge state and notification LED. |
| Modern Standby | Partial | Windows reports S0 Low Power Idle. Sleep drain and resume reliability are unverified. |
| Internal audio and Bluetooth | Unavailable | The install packages exclude both drivers. |

**Turn off blur before testing Mali.** Open **Settings → Accessibility → Visual effects → Transparency effects** and set it to **Off**. This avoids a known trigger for GPU crashes. BSODs can still occur. [Microsoft settings reference](https://support.microsoft.com/en-us/accessibility/windows/magnifier/appendix-d-set-up-your-device-for-screen-comfort)

The source tree excludes Windows media and signing keys. See [driver versions](driver_status.md) and the [installation guide](Docs/INSTALL.md) for required inputs and checks.

[USB Host](Docs/Usb.md) · [Framebuffer](Docs/Framebuffer.md)

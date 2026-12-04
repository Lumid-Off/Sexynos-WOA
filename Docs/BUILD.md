# Build Sexynos-WOA

**English** · [Русский](BUILD.ru.md) · [README](../README.md)

## UEFI

Use EDK II, AArch64 GCC, ACPICA (`iasl`), Python 3 and mtools. The reference EDK II checkout is `b03a21a63e3bd001f52c527e5a57feddb53a690b`. Set `EDK2_DIR` to the prepared checkout and `GCC_AARCH64_PREFIX` to the installed cross-compiler prefix (`aarch64-elf-` on the reference Mac). Run from the repository root.

Create the embedded boot-media input from your own Windows ARM64 files. You can pass a BCD file as the optional third argument to `mkwinbootfat.py`. The embedded image and the phone's ESP are separate. See [installation](INSTALL.md) for the on-device BCD.

```sh
mkdir -p out/win11-features Exynos8895Pkg/WinBoot
python3 Tools/mkwinbootfat.py /path/to/mounted/Windows/media out/WinBoot.img
python3 Tools/mkwinbootgpt.py out/WinBoot.img out/WinBootGpt.img
python3 Tools/sparse_disk.py out/WinBootGpt.img Exynos8895Pkg/WinBoot/WinBootGpt.sparse
python3 Tools/build_acpi.py --check-source
bash build.sh -D GPU_ENABLE=1 -D GPU_546MHZ=1 -D RTC_BOOT_TRACE=1 \
  -D LOADER_EXEC_TRACE=1 -D LOADER_COUNTER_WORKAROUND=1
python3 Tools/mkbootimg.py \
  --kernel /path/to/edk2/Build/Exynos8895Pkg/DEBUG_GCC/FV/EXYNOS8895_UEFI.fd \
  --dt reference/dreamlte.dt --output out/win11-features/boot-win11.img
```

## Windows drivers

The scripts in `Tools/build_*_driver.py` expect the Windows SDK/WDK 10.0.26100.0 tree at `out/windows-toolchain/`, Clang and LLD. Signing requires your own code-signing certificate and key. The scripts use `out/ufs-driver/test-key.pem` with `cs-cert.pem` or `test-cert.pem`. Keep private keys local.

- UFS for the reference GPT uses `python3 Tools/build_ufs_driver.py --expanded-layout --boot-install`. Sign the SYS and build a matching signed CAT before installation.
- Wi-Fi requires your local [BCM4361 firmware, board NVRAM and CLM](../Drivers/Exynos8895Wifi/README.md).
- Mali requires the four matched Panfrost UMD DLLs. Pass their directory as `--umd-dir` or stage them in the output package. Install this driver after disabling transparency.

The prepared desktop checkout may already have signed packages and a BOOT image under `out/`. A clean clone requires you to build or supply them. See [driver versions](../driver_status.md).

## Prebuilt BOOT and public releases

The local image is at `out/win11-features/boot-win11.img`. This build embeds `WinBootGpt.sparse`, whose EFI partition contains Microsoft files including `EFI/BOOT/BOOTAA64.EFI` and `bootres.dll`. A public release of this BOOT requires confirmed redistribution rights for those files. The public source can be built locally using your own Windows media. A Microsoft-free UEFI image needs a separate build and on-device validation before release. [Windows 11 OEM license terms](https://www.microsoft.com/content/dam/microsoft/usetm/documents/windows/11/oem-%28pre-installed%29/UseTerms_OEM_Windows_11_English.pdf)

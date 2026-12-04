# Exynos8895 UFS — experimental read-only Windows ARM64 candidate

Adapted from ntdevlabs/exynos9810-woa commit
6e2cacf15f6b99b198ed12ad242da69eb2259bac, drivers/Exynos9810Ufs.
Retain upstream LICENSE and notices. This candidate is not hardware validated.

Changes for first8895 test:

- ACPI hardware ID EXYN8895; four resource windows from8895 DTS, INTID366.
- Original warm-state checks and polled UFS command/transfer implementation
  retained. No cold PHY/clock initialization: may refuse8895 warm state.
- Only read/query SCSI opcodes pass StartIo. DATA_OUT and all write/format/
  security/mode-select/vendor commands rejected. Only diagnostic-query IOCTL
  retained. GPT read-buffer rewriting disabled; no partition modification.
-9810 PRAM, PMU/watchdog and low-watchdog mappings disabled, bugcheck hook
  registration disabled; no firmware DMA-pool handoff assumed. These old
  routines/types remain for provenance but are unreachable in the candidate.
  Linked binary has no MmMapIoSpace/reset/watchdog imports.
- HwInitialize performs warm validation/transfer setup only; write mode stays
  DISARMED, no witness timer or automatic reset.
- DMA restricted below4GB and to90000000..BC800000. Uncached Storport allocation
  required; no false promise that allocation always lands inside this window.
- Matching UfsDiag.exe uses EXYNUFS8/E8890001/88950001 ABI and reports resources,
  host state, actual HCI version, DMA addresses and failure masks.

Build: python3 Tools/build_ufs_driver.py. Requires downloaded official Microsoft
WDK26100.6584/SDK26100.3916 under out/windows-toolchain and Apple clang plus
Rust's LLD with its LLVM dylib. No replacement kernel headers/import stubs.
Tool does not sign or load automatically. Candidate50 driver is signed with
local development certificate, test-signing enabled only in separate BCD.

Checks: python3 Tools/check_ufs_readonly.py exercises actual StartIo with
ASAN/UBSAN for256 opcodes × direction, capacity service-action and completion.
Imports checked against actual WinPE22621.1 ntoskrnl/storport exports; ARM64
PE/native subsystem, no writable executable section, Authenticode verification
and signed-section/WIM readback comparisons performed.

WinPE50 runs drvload X:\UFS\Exynos8895Ufs.inf, then UfsDiag and DiskPart listing.
Logs in X:\ufs-load.txt and X:\ufs-diag.txt. Package staging/signature policy,
controller version, warm handoff, DMA reachability and actual reads remain
hardware tests. No successful disk visibility claim before those pass.

Candidate51 fixes missing-catalog errorE000022F from50. Same SYS bytes; ARM64 SDK tools create/sign/verify catalog inside WinPE before drvload; UfsTrust imports only development cert into ephemeral WinPE stores. Package/hardware success still pending actual test.

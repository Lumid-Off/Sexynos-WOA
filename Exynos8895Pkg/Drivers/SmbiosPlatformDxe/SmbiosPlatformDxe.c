/** @file
  Basic SMBIOS inventory for dreamlte. Unknown serials, UUIDs, clock rates and
  memory vendor details are deliberately left unspecified. The eight-core SoC
  currently exposes one enabled core through this firmware's single-core ACPI.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <IndustryStandard/SmBios.h>
#include <Protocol/Smbios.h>
#include <Library/ArmLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>

STATIC EFI_STATUS
AddRecord (EFI_SMBIOS_PROTOCOL *Smbios, SMBIOS_STRUCTURE *Header, UINT8 Type,
           UINT8 Length, CONST CHAR8 *Strings, UINTN StringSize,
           EFI_SMBIOS_HANDLE *Handle)
{
  EFI_STATUS Status;
  SMBIOS_STRUCTURE *Record;
  if (Length < sizeof (*Header) || StringSize < 2 ||
      Strings[StringSize - 1] != 0 || Strings[StringSize - 2] != 0) {
    return EFI_INVALID_PARAMETER;
  }
  Record = AllocateZeroPool (Length + StringSize);
  if (Record == NULL) { return EFI_OUT_OF_RESOURCES; }
  Header->Type = Type;
  Header->Length = Length;
  Header->Handle = SMBIOS_HANDLE_PI_RESERVED;
  CopyMem (Record, Header, Length);
  CopyMem ((UINT8 *)Record + Length, Strings, StringSize);
  *Handle = SMBIOS_HANDLE_PI_RESERVED;
  Status = Smbios->Add (Smbios, NULL, Handle, (EFI_SMBIOS_TABLE_HEADER *)Record);
  FreePool (Record); // SmbiosDxe owns its own copy after Add returns.
  return Status;
}

EFI_STATUS EFIAPI
SmbiosPlatformInitialize (EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_SMBIOS_PROTOCOL *Smbios;
  EFI_SMBIOS_HANDLE Handles[8];
  EFI_STATUS Status;
  UINTN Count;
  UINT32 Midr;
  SMBIOS_TABLE_TYPE0 Bios = {0};
  SMBIOS_TABLE_TYPE1 System = {0};
  SMBIOS_TABLE_TYPE3 Chassis = {0};
  SMBIOS_TABLE_TYPE2 Board = {0};
  SMBIOS_TABLE_TYPE4 Cpu = {0};
  SMBIOS_TABLE_TYPE16 Array = {0};
  SMBIOS_TABLE_TYPE17 Memory = {0};
  SMBIOS_TABLE_TYPE32 Boot = {0};

  Status = gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, (VOID **)&Smbios);
  if (EFI_ERROR (Status)) { return Status; }
  Count = 0;
#define ADD(Table, Type, Length, Strings) \
  do { \
    Status = AddRecord (Smbios, &(Table).Hdr, Type, Length, Strings, sizeof (Strings), &Handles[Count]); \
    if (EFI_ERROR (Status)) { goto Rollback; } \
    Count++; \
  } while (0)

  Bios.Vendor = 1;
  Bios.BiosVersion = 2;
  Bios.BiosReleaseDate = 3;
  Bios.BiosSize = 127; // 8 MiB firmware image, encoded in 64 KiB units minus one.
  Bios.BIOSCharacteristicsExtensionBytes[1] = BIT3; // UEFI supported.
  Bios.SystemBiosMinorRelease = 1;
  Bios.EmbeddedControllerFirmwareMajorRelease = 0xFF;
  Bios.EmbeddedControllerFirmwareMinorRelease = 0xFF;
  ADD (Bios, 0, OFFSET_OF (SMBIOS_TABLE_TYPE0, ExtendedBiosSize),
       "UEFI-8895\0" "0.1\0" "10/20/2026\0");

  System.Manufacturer = 1;
  System.ProductName = 2;
  System.Family = 3;
  System.WakeUpType = 2; // Unknown; no fabricated UUID/serial.
  ADD (System, 1, sizeof (System), "Samsung\0" "Galaxy S8 (dreamlte)\0" "Galaxy S\0");

  Chassis.Manufacturer = 1;
  Chassis.Type = 0x0B; // Hand held.
  Chassis.BootupState = 2;
  Chassis.PowerSupplyState = 2;
  Chassis.ThermalState = 2;
  Chassis.SecurityStatus = 2;
  // No contained elements; byte at offset21 is the zero SKU string index.
  ADD (Chassis, 3, 22, "Samsung\0");

  Board.Manufacturer = 1;
  Board.ProductName = 2;
  Board.FeatureFlag.Motherboard = 1;
  Board.ChassisHandle = Handles[2];
  Board.BoardType = 0x0A; // Motherboard, soldered components.
  ADD (Board, 2, OFFSET_OF (SMBIOS_TABLE_TYPE2, ContainedObjectHandles),
       "Samsung\0" "dreamlte\0");

  Cpu.Socket = 1;
  Cpu.ProcessorManufacturer = 2;
  Cpu.ProcessorVersion = 3;
  Cpu.ProcessorType = 3;
  Cpu.ProcessorFamily = 0xFE;
  Cpu.ProcessorFamily2 = ProcessorFamilyARMv8;
  Midr = ArmReadMidr ();
  CopyMem (&Cpu.ProcessorId, &Midr, sizeof (Midr));
  Cpu.Status = 0x41; // Populated, enabled.
  Cpu.ProcessorUpgrade = 6; // None, soldered SoC.
  Cpu.L1CacheHandle = Cpu.L2CacheHandle = Cpu.L3CacheHandle = 0xFFFF;
  Cpu.CoreCount = Cpu.CoreCount2 = 8;
  Cpu.EnabledCoreCount = Cpu.EnabledCoreCount2 = 8;
  Cpu.ThreadCount = Cpu.ThreadCount2 = 8;
  Cpu.ProcessorCharacteristics = BIT2 | BIT3; // 64-bit, multicore.
  ADD (Cpu, 4, OFFSET_OF (SMBIOS_TABLE_TYPE4, ThreadEnabled),
       "SoC\0" "Samsung\0" "Exynos 8895\0");

  Array.Location = 3; // System board.
  Array.Use = 3; // System memory.
  Array.MemoryErrorCorrection = 2; // Unknown.
  Array.MaximumCapacity = 4 * 1024 * 1024; // Installed 4 GiB, in KiB.
  Array.MemoryErrorInformationHandle = 0xFFFE;
  Array.NumberOfMemoryDevices = 1;
  ADD (Array, 16, sizeof (Array), "\0");

  Memory.MemoryArrayHandle = Handles[5];
  Memory.MemoryErrorInformationHandle = 0xFFFE;
  Memory.TotalWidth = Memory.DataWidth = 0xFFFF; // Unknown.
  Memory.Size = 4096; // MiB installed; OS-usable ranges come from UEFI memory map.
  Memory.FormFactor = MemoryFormFactorDie;
  Memory.DeviceLocator = 1;
  Memory.BankLocator = 2;
  Memory.MemoryType = MemoryTypeLpddr4;
  Memory.MemoryTechnology = 3; // DRAM.
  Memory.MemoryOperatingModeCapability.Uint16 = BIT3; // Volatile memory.
  Memory.VolatileSize = 4ULL * 1024 * 1024 * 1024;
  ADD (Memory, 17, OFFSET_OF (SMBIOS_TABLE_TYPE17, ExtendedSpeed),
       "Onboard RAM\0" "SoC\0");

  ADD (Boot, 32, sizeof (Boot), "\0");
  DEBUG ((DEBUG_INFO, "SMBIOS inventory: %u records, 4GiB installed, 8 enabled cores\n", Count));
  return EFI_SUCCESS;

Rollback:
  // Do not leave partial inventory or stale cross-record references on error.
  while (Count != 0) {
    EFI_STATUS RemoveStatus;
    RemoveStatus = Smbios->Remove (Smbios, Handles[--Count]);
    if (EFI_ERROR (RemoveStatus)) {
      DEBUG ((DEBUG_ERROR, "SMBIOS rollback handle %x: %r\n", Handles[Count], RemoveStatus));
    }
  }
  return Status;
#undef ADD
}

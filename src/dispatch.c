/* Launch only after exactly one existing model + BIOS predicate matches. */
#include <Uefi.h>
#include "select_target.h"

int Match320(EFI_BOOT_SERVICES *);
int Match321(EFI_BOOT_SERVICES *);
EFI_STATUS EFIAPI Start320(EFI_HANDLE, EFI_SYSTEM_TABLE *);
EFI_STATUS EFIAPI Start321(EFI_HANDLE, EFI_SYSTEM_TABLE *);

EFI_STATUS EFIAPI EfiMain(EFI_HANDLE image, EFI_SYSTEM_TABLE *st) {
    if (!image || !st || !st->BootServices || !st->BootServices->LocateProtocol)
        return EFI_INVALID_PARAMETER;
    int v320 = Match320(st->BootServices);
    int v321 = Match321(st->BootServices);
    switch (select_target(v320, v321)) {
    case 320: return Start320(image, st);
    case 321: return Start321(image, st);
    default:
        if (st->ConOut && st->ConOut->OutputString)
            st->ConOut->OutputString(st->ConOut, L"G615Setup: unsupported or ambiguous system. No changes made.\r\n");
        return EFI_UNSUPPORTED;
    }
}

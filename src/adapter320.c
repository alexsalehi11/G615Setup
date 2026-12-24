#define EfiMain Start320
#include "320/runtime_app.c"
int Match320(EFI_BOOT_SERVICES *bs) { return identity(bs); }

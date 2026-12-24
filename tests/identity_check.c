/* Exercise the actual target-specific identity check with synthetic records. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char UINT8, EFI_SMBIOS_TYPE;
typedef unsigned short EFI_SMBIOS_HANDLE;
typedef size_t UINTN;
typedef char CHAR8;
typedef void VOID;
typedef struct { UINT8 Type, Length; } EFI_SMBIOS_TABLE_HEADER;
typedef struct Protocol EFI_SMBIOS_PROTOCOL;
struct Protocol {
    int (*GetNext)(EFI_SMBIOS_PROTOCOL *, EFI_SMBIOS_HANDLE *, EFI_SMBIOS_TYPE *,
                   EFI_SMBIOS_TABLE_HEADER **, void *);
};
typedef struct { int (*LocateProtocol)(int *, void *, void **); } EFI_BOOT_SERVICES;
static int smbios_guid;
#define EFI_ERROR(s) ((s) != 0)
#include "identity.h"

static unsigned char records[2][512];
static int missing;
static int next(EFI_SMBIOS_PROTOCOL *s, EFI_SMBIOS_HANDLE *h, EFI_SMBIOS_TYPE *t,
                EFI_SMBIOS_TABLE_HEADER **out, void *ignored) {
    (void)s; (void)ignored;
    if (*t > 1 || *h != 0xfffe || missing == 1 + *t) return 1;
    *h = 1;
    *out = (EFI_SMBIOS_TABLE_HEADER *)records[*t];
    return 0;
}
static EFI_SMBIOS_PROTOCOL protocol = {next};
static int locate(int *id, void *unused, void **p) {
    (void)unused;
    if (id != &smbios_guid || missing == 3) return 1;
    *p = &protocol;
    return 0;
}
static void record(unsigned i, const char *s) {
    memset(records[i], 0, sizeof records[i]);
    records[i][0]=(UINT8)i; records[i][1]=6; records[i][5]=1;
    memcpy(records[i]+6, s, strlen(s));
}
int main(int argc, char **argv) {
    if (argc!=2) return 2;
    EFI_BOOT_SERVICES boot = {locate};
    record(1,"ROG Strix G16 G615JPR_G615JPR");
    const char *versions[] = {"G615JPR.320","G615JPR.321","G615JPR.322","G615JPR.320x",""};
    for (unsigned i=0;i<5;i++) {
        record(0,versions[i]);
        if (identity(&boot) != (strcmp(argv[1],versions[i])==0)) return 3;
    }
    record(0,argv[1]);
    for (missing=1;missing<=3;missing++) if (identity(&boot)) return 4;
    missing=0;
    record(1,"Different model");
    if (identity(&boot)) return 5;
    records[1][1]=4;
    if (identity(&boot)) return 6;
    record(1,"  rog STRIX g16 g615jpr_G615JPR\t");
    if (!identity(&boot)) return 7;
    record(0,argv[1][10]=='0'?" g615jpr.320 ":" g615jpr.321 ");
    if (!identity(&boot)) return 8;
    record(1,"ROG Strix G16 G615JPR_G615JPRX");
    if (identity(&boot)) return 9;
    puts("PASS: 13 synthetic SMBIOS cases");
    return 0;
}

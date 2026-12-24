/* Experimental G615JPR.321 runtime menu entry. No SPI, SetVariable,
 * driver loading, memory-unprotect or reset calls. Native registration
 * installs ESA and companion notification interfaces through ASUS code.
 * The native ASUS UI executes OEM code; its behavior is outside this app.
 */
#include <Uefi.h>
#include <Protocol/Smbios.h>
#include <Protocol/DevicePath.h>
#include <Protocol/MemoryAttribute.h>
#include <Protocol/WatchdogTimer.h>
#include "usb_logger.h"
#include "expected_runtime.h"
static EFI_GUID smbios_guid=EFI_SMBIOS_PROTOCOL_GUID;
static EFI_GUID image_guid=EFI_LOADED_IMAGE_PROTOCOL_GUID;
static EFI_GUID memattr_guid=EFI_MEMORY_ATTRIBUTE_PROTOCOL_GUID;
static EFI_GUID module_guid={0xb1da0adf,0x4f77,0x4070,{0xa8,0x8e,0xbf,0xfe,0x1c,0x60,0x52,0x9a}};
static EFI_GUID esa_guid={0x113fd31a,0xbe8b,0x418b,{0xb0,0x34,0x7e,0xaf,0xe5,0xc6,0x0c,0x99}};
static EFI_SYSTEM_TABLE *screen;
static EFI_BOOT_SERVICES *boot;
static int watchdog_disabled;
#include "identity.h"
static int equal(const void *a,const void *b,UINTN n) {
    UINTN i;for(i=0;i<n;i++)if(((const UINT8*)a)[i]!=((const UINT8*)b)[i])return 0;return 1;
}
static UINT32 u32(const UINT8 *p) {return p[0]|((UINT32)p[1]<<8)|((UINT32)p[2]<<16)|((UINT32)p[3]<<24);}
static void line(CHAR16 *s) {out(screen,s);}
static void hex_status(CHAR16 *label,EFI_STATUS s) {
    CHAR16 t[]=L"0x0000000000000000\r\n";const CHAR16 h[]=L"0123456789ABCDEF";UINTN i;
    for(i=0;i<16;i++)t[2+i]=h[(s>>(60-i*4))&15];line(label);line(t);
}
/* A boot-manager-launched UEFI application inherits a five-minute watchdog.
 * This standard boot-service disarm is session-only, not a BIOS setting write.
 * Do not install handlers, poke watchdog hardware, or bypass a failing service. */
static EFI_STATUS disable_boot_watchdog(CHAR16 *phase) {
    EFI_GUID guid=EFI_WATCHDOG_TIMER_ARCH_PROTOCOL_GUID;
    EFI_WATCHDOG_TIMER_ARCH_PROTOCOL *arch=0;EFI_STATUS s,query;UINT64 period=0;
    watchdog_disabled=0;line(phase);line(L"\r\n");
    query=boot->LocateProtocol(&guid,0,(VOID**)&arch);
    if(!EFI_ERROR(query) && arch && arch->GetTimerPeriod) {
        query=arch->GetTimerPeriod(arch,&period);
        hex_status(L"Watchdog period query status before disarm: ",query);
        if(!EFI_ERROR(query))hex_status(L"Watchdog period before disarm (100 ns units): ",period);
    } else arch=0;
    if(!boot->SetWatchdogTimer){line(L"BLOCKED: no standard watchdog service.\r\n");return EFI_UNSUPPORTED;}
    s=boot->SetWatchdogTimer(0,0,0,0);
    hex_status(L"UEFI SetWatchdogTimer(0) result: ",s);
    if(EFI_ERROR(s)){line(L"BLOCKED: boot watchdog could not be disabled.\r\n");return s;}
    if(arch && arch->GetTimerPeriod) {
        period=0;query=arch->GetTimerPeriod(arch,&period);
        hex_status(L"Watchdog period query status after disarm: ",query);
        if(!EFI_ERROR(query)) {
            hex_status(L"Watchdog period after disarm (100 ns units): ",period);
            if(period){line(L"BLOCKED: watchdog still reports an armed timer.\r\n");return EFI_DEVICE_ERROR;}
        }
    }
    watchdog_disabled=1;return EFI_SUCCESS;
}
static int path_has_guid(EFI_DEVICE_PATH_PROTOCOL *path,EFI_GUID *wanted) {
    UINTN at=0;unsigned nodes=0;int found=0;
    if(!path)return 0;
    while(at<=4096-4 && nodes++<64) {
        const UINT8 *p=(const UINT8*)path+at;UINTN n=(UINTN)p[2]+((UINTN)p[3]<<8);
        if(n<4 || n>4096-at)return 0;
        if(p[0]==0x7f && p[1]==0xff)return n==4?found:0;
        /* MEDIA_PIWG_FW_FILE_DP: GUID identifies the firmware file, not UI name. */
        if(p[0]==4 && p[1]==6 && n==20 && equal(p+4,wanted,16))found=1;
        at+=n;
    }
    return 0;
}
static EFI_STATUS find_named_module(EFI_GUID *wanted,EFI_LOADED_IMAGE_PROTOCOL **chosen) {
    EFI_HANDLE *handles=0;UINTN count=0,i;unsigned hits=0;EFI_STATUS s;
    *chosen=0;
    s=boot->LocateHandleBuffer(ByProtocol,&image_guid,0,&count,&handles);
    if(EFI_ERROR(s))return s;
    if(!handles || !count || count>4096){if(handles)boot->FreePool(handles);return EFI_COMPROMISED_DATA;}
    for(i=0;i<count;i++) {
        EFI_LOADED_IMAGE_PROTOCOL *li=0;
        if(EFI_ERROR(boot->HandleProtocol(handles[i],&image_guid,(VOID**)&li)) || !li)continue;
        if(path_has_guid(li->FilePath,wanted)){hits++;*chosen=li;}
    }
    boot->FreePool(handles);
    return hits==1?EFI_SUCCESS:hits?EFI_COMPROMISED_DATA:EFI_NOT_FOUND;
}
static int reference_bytes(UINT8 *base,UINTN rva,const UINT8 *ref,UINTN n,CHAR16 *label) {
    UINTN i;
    for(i=0;i<n;i++)if(base[rva+i]!=ref[i]) {
        line(label);hex_status(L" first mismatch RVA: ",rva+i);
        hex_status(L"Live byte: ",base[rva+i]);hex_status(L"Expected byte: ",ref[i]);return 0;
    }
    return 1;
}
static int reference_ok(UINT8 *base) {
    UINT32 pe;
    if(base[0]!='M' || base[1]!='Z')return 0;
    pe=u32(base+0x3c);
    if(pe>4096 || pe+0x80>REF_IMAGE_SIZE || !equal(base+pe,"PE\0\0",4))return 0;
    if(base[pe+4]!=0x64 || base[pe+5]!=0x86 || base[pe+24]!=0x0b || base[pe+25]!=0x02 || u32(base+pe+8)!=REF_TIMESTAMP ||
       u32(base+pe+24+56)!=REF_IMAGE_SIZE)return 0;
    return reference_bytes(base,REF_NAV_RVA,ref_nav,sizeof(ref_nav),L"Navigation records") &&
           reference_bytes(base,REF_ROOT_RVA,ref_root,sizeof(ref_root),L"Root records") &&
           reference_bytes(base,REF_INIT_RVA,ref_init,sizeof(ref_init),L"Initialization code") &&
           reference_bytes(base,REF_REENTRY_RVA,ref_reentry,sizeof(ref_reentry),L"Reentry lifecycle code") &&
           reference_bytes(base,REF_SHOW_RVA,ref_show,sizeof(ref_show),L"UI entry code");
}
static int descriptor_allows(EFI_MEMORY_DESCRIPTOR *d,UINTN start,UINTN n) {
    UINT64 end;
    if(d->NumberOfPages>((~(UINT64)0-d->PhysicalStart)>>12))return 0;
    end=d->PhysicalStart+(d->NumberOfPages<<12);
    if(start<d->PhysicalStart || (UINT64)start+n>end)return 0;
    if(d->Type!=EfiLoaderCode && d->Type!=EfiLoaderData &&
       d->Type!=EfiBootServicesCode && d->Type!=EfiBootServicesData)return 0;
    return !(d->Attribute&(EFI_MEMORY_RO|EFI_MEMORY_RP));
}
static EFI_STATUS writable_data(UINT8 *base) {
    UINTN needed=0,capacity=0,key=0,stride=0,at,attempt;UINT32 version=0;
    UINT8 *map=0;EFI_STATUS s;unsigned good=0;EFI_MEMORY_ATTRIBUTE_PROTOCOL *ma=0;
    s=boot->GetMemoryMap(&needed,0,&key,&stride,&version);
    if(s!=EFI_BUFFER_TOO_SMALL || !stride || stride>4096 || needed>1024*1024)return EFI_UNSUPPORTED;
    for(attempt=0;attempt<3;attempt++) {
        if(needed>1024*1024 || !stride || stride>4096)return EFI_COMPROMISED_DATA;
        capacity=needed+stride*8;
        s=boot->AllocatePool(EfiBootServicesData,capacity,(VOID**)&map);
        if(EFI_ERROR(s) || !map)return EFI_OUT_OF_RESOURCES;
        needed=capacity;s=boot->GetMemoryMap(&needed,(EFI_MEMORY_DESCRIPTOR*)map,&key,&stride,&version);
        if(s==EFI_BUFFER_TOO_SMALL){boot->FreePool(map);map=0;continue;}
        if(EFI_ERROR(s) || needed>capacity || stride<sizeof(EFI_MEMORY_DESCRIPTOR) || needed%stride) {
            boot->FreePool(map);return EFI_COMPROMISED_DATA;
        }
        for(at=0;at<needed;at+=stride) {
            EFI_MEMORY_DESCRIPTOR *d=(EFI_MEMORY_DESCRIPTOR*)(map+at);
            if(descriptor_allows(d,(UINTN)base+0x167470,2))good|=1;
            if(descriptor_allows(d,(UINTN)base+0x167680,2))good|=2;
        }
        boot->FreePool(map);map=0;break;
    }
    if(good!=3)return EFI_WRITE_PROTECTED;
    s=boot->LocateProtocol(&memattr_guid,0,(VOID**)&ma);
    if(!EFI_ERROR(s) && ma && ma->GetMemoryAttributes) {
        UINT64 attributes=0;UINTN page=((UINTN)base+0x167470)&~(UINTN)4095;
        s=ma->GetMemoryAttributes(ma,page,4096,&attributes);
        if(EFI_ERROR(s) || (attributes&(EFI_MEMORY_RO|EFI_MEMORY_RP)))return EFI_WRITE_PROTECTED;
        /* Both menu fields must be covered by the queried page. */
        if(((UINTN)base+0x167681)>=page+4096)return EFI_UNSUPPORTED;
        line(L"Memory map and memory-attribute query permit the data-page write.\r\n");
    } else if(s==EFI_NOT_FOUND || s==EFI_UNSUPPORTED) {
        line(L"Memory map reports writable boot-services RAM; optional attribute protocol absent.\r\n");
    } else return EFI_UNSUPPORTED;
    return EFI_SUCCESS;
}
static int candidate_bytes(UINT8 *b) {
    return b[0x167470]==0x12 && b[0x167471]==0x27 && b[0x167680]==0 && b[0x167681]==0;
}
/* Restore a partial transaction too, but only when every byte is still
 * either our exact original or our exact replacement. Never overwrite OEM data. */
static EFI_STATUS restore(UINT8 *b,const UINT8 saved[4]) {
    const UINTN at[4]={0x167470,0x167471,0x167680,0x167681};
    const UINT8 edited[4]={0x12,0x27,0,0};UINTN i;EFI_STATUS s;
    volatile UINT8 *v=b;
    s=writable_data(b);
    if(EFI_ERROR(s)){line(L"RESTORE REFUSED: writable RAM no longer confirmed.\r\n");return s;}
    for(i=0;i<4;i++)if(b[at[i]]!=saved[i] && b[at[i]]!=edited[i]) {
        line(L"RESTORE REFUSED: OEM changed an edited field; no blind overwrite.\r\n");return EFI_COMPROMISED_DATA;
    }
    for(i=0;i<4;i++)v[at[i]]=saved[i];
    for(i=0;i<4;i++)if(b[at[i]]!=saved[i]) {
        line(L"RAM restoration could not be verified.\r\n");return EFI_DEVICE_ERROR;
    }
    line(L"Original four menu-navigation bytes restored in RAM.\r\n");return EFI_SUCCESS;
}
static EFI_STATUS drain_pending_keys(void) {
    EFI_INPUT_KEY key;UINTN n;EFI_STATUS s;
    if(!screen->ConIn || !screen->ConIn->ReadKeyStroke)return EFI_UNSUPPORTED;
    for(n=0;n<64;n++) {
        s=screen->ConIn->ReadKeyStroke(screen->ConIn,&key);
        if(s==EFI_NOT_READY)return EFI_SUCCESS;
        if(EFI_ERROR(s))return s;
    }
    line(L"BLOCKED: keyboard queue did not become empty within 64 reads.\r\n");
    return EFI_NOT_READY;
}
static UINT16 u16(const UINT8 *p){return (UINT16)(p[0]|((UINT16)p[1]<<8));}
static void configuration_snapshot(void) {
    EFI_GUID cpu={0xb08f97ff,0xe6e8,0x4193,{0xa9,0x97,0x5e,0x9e,0x9b,0x0a,0xdb,0x32}};
    EFI_GUID asus={0xd763220a,0x8214,0x4f10,{0x86,0x58,0xde,0x40,0xef,0x17,0x69,0xe1}};
    UINT8 data[0x3c1];UINTN n=sizeof(data);UINT32 attrs=0;EFI_STATUS s;
    if(!screen->RuntimeServices || !screen->RuntimeServices->GetVariable)return;
    line(L"Read-only setup-variable snapshot; stored values do not prove CPU application.\r\n");
    s=screen->RuntimeServices->GetVariable(L"CpuSetup",&cpu,&attrs,&n,data);
    hex_status(L"CpuSetup read status: ",s);hex_status(L"CpuSetup length: ",n);
    if(!EFI_ERROR(s) && n==0x3c1) {
        hex_status(L"CpuSetup attributes: ",attrs);
        hex_status(L"Stored OC Lock raw: ",data[0x10e]);hex_status(L"Stored UVP raw: ",data[0x381]);
        hex_status(L"Stored IA AC loadline raw: ",u16(data+0x132));
        hex_status(L"Stored IA DC loadline raw: ",u16(data+0x13c));
        hex_status(L"Stored IA VR voltage limit raw: ",u16(data+0x1be));
        hex_status(L"Stored P-core offset magnitude raw: ",u16(data+0x1e0));
        hex_status(L"Stored P-core offset sign raw: ",data[0x1e2]);
    }
    n=sizeof(data);attrs=0;
    s=screen->RuntimeServices->GetVariable(L"AsusSetupItemVariable",&asus,&attrs,&n,data);
    hex_status(L"AsusSetupItemVariable read status: ",s);hex_status(L"ASUS variable length: ",n);
    if(!EFI_ERROR(s) && n==0xea) {
        hex_status(L"ASUS variable attributes: ",attrs);
        hex_status(L"Stored ASUS offset enable raw: ",data[0xac]);
        hex_status(L"Stored ASUS offset magnitude raw: ",data[0xad]);
        hex_status(L"Stored ASUS offset sign raw: ",data[0xae]);
    }
}

#include "oem_resource.h"

typedef EFI_STATUS(EFIAPI *ESA_INIT)(EFI_HANDLE,EFI_SYSTEM_TABLE*);
typedef EFI_STATUS(EFIAPI *ESA_SHOW)(VOID);
static EFI_STATUS runtime(EFI_HANDLE image,int normal) {
    EFI_LOADED_IMAGE_PROTOCOL *li=0;UINT8 *base;VOID *esa=0;EFI_STATUS s;UINTN *table;
    volatile UINT8 *v;UINT8 saved[4]={0};EFI_STATUS cleanup;int navigation_edited=0;
    if(!identity(boot)){line(L"BLOCKED: exact BIOS/model identity missing.\r\n");return EFI_UNSUPPORTED;}
    line(L"Exact BIOS/model match. Finding ASUSTSE by firmware-file GUID.\r\n");
    s=find_named_module(&module_guid,&li);if(EFI_ERROR(s)){line(L"BLOCKED: unique loaded ASUSTSE not found.\r\n");return s;}
    if(!li->ImageBase || li->ImageSize!=REF_IMAGE_SIZE || (UINTN)li->ImageBase>~(UINTN)0-REF_IMAGE_SIZE)
        return EFI_COMPROMISED_DATA;
    base=li->ImageBase;
    if(!reference_ok(base)){line(L"BLOCKED: ASUSTSE reference data/code differ.\r\n");return EFI_COMPROMISED_DATA;}
    line(L"Exact navigation records and native Setup function signatures match.\r\n");
    /* The exact live module was confirmed by v4. Validate the native registration
     * path, native service globals and native table before calling OEM code. */
    /* Cached OEM service ownership must match on BOTH ESA-present and
     * ESA-absent paths before any native registration/init/UI call. */
    if(*(UINTN*)(base+0x191198)!=(UINTN)boot ||
       *(UINTN*)(base+0x1911a8)!=(UINTN)screen->RuntimeServices) {
        line(L"BLOCKED: native service ownership mismatch.\r\n");return EFI_COMPROMISED_DATA;
    }
    table=(UINTN*)(base+0x14f440);
    if(table[12]!=(UINTN)base+REF_INIT_RVA || table[13]!=(UINTN)base+REF_SHOW_RVA)
        return EFI_COMPROMISED_DATA;
    if(progress_failed || !progress_file)return EFI_DEVICE_ERROR;
    s=boot->LocateProtocol(&esa_guid,0,&esa);
    hex_status(L"Initial ESA lookup result: ",s);
    if(s==EFI_NOT_FOUND) {
        EFI_STATUS registration;
        if(!equal(base+REF_REGISTER_RVA,ref_register,sizeof(ref_register)) ||
           !equal(base+REF_NOTIFY_INIT_RVA,ref_notify_init,sizeof(ref_notify_init)) ||
           !equal(base+REF_NOTIFY_REPLACE_RVA,ref_notify_replace,sizeof(ref_notify_replace)) ||
           !equal(base+REF_READ_VARIABLE_RVA,ref_read_variable,sizeof(ref_read_variable)) ||
           *(UINTN*)(base+0x191198)!=(UINTN)boot ||
           *(UINTN*)(base+0x1911a8)!=(UINTN)screen->RuntimeServices) {
            line(L"BLOCKED: native registration code or service ownership differs.\r\n");
            return EFI_COMPROMISED_DATA;
        }
        s=writable_data(base);
        if(EFI_ERROR(s))return s;
        line(L"Exact registration path matched. Calling ASUS native ESA registration.\r\n");
        if(progress_failed)return EFI_DEVICE_ERROR;
        registration=((ESA_SHOW)((UINTN)base+REF_REGISTER_RVA))();
        hex_status(L"ASUS registration returned: ",registration);
        esa=0;s=boot->LocateProtocol(&esa_guid,0,&esa);
        hex_status(L"ESA lookup after native registration: ",s);
        /* Re-query even when the final companion-install returned an error:
         * ESA may already be published. Any error still stops before menu edits. */
        if(EFI_ERROR(registration))return registration;
    }
    if(EFI_ERROR(s) || !esa){line(L"BLOCKED: native ESA interface still unavailable.\r\n");return EFI_UNSUPPORTED;}
    if((UINTN)esa!=(UINTN)base+0x14f440){line(L"BLOCKED: ESA interface ownership mismatch.\r\n");return EFI_COMPROMISED_DATA;}
    table=esa;
    if(table[12]!=(UINTN)base+REF_INIT_RVA || table[13]!=(UINTN)base+REF_SHOW_RVA)
        return EFI_COMPROMISED_DATA;
    line(L"Native ESA interface and both function pointers belong to exact ASUSTSE.\r\n");
    s=writable_data(base);if(EFI_ERROR(s)){line(L"BLOCKED: data not confirmed writable RAM. No protection bypass attempted.\r\n");return s;}
    if(progress_failed || !progress_file){line(L"BLOCKED: progress log unavailable.\r\n");return EFI_DEVICE_ERROR;}
    configuration_snapshot();
    /* Read diagnostics only: never clear OEM initialized-state flags. */
    hex_status(L"Native initialized flag raw: ",base[0x1e2c00]);
    hex_status(L"OEM session flag before entry handling: ",base[0x167ae0]);
    if(base[0x1e2c00]>1)return EFI_COMPROMISED_DATA;
    /* Recheck immediately before the only four RAM writes. */
    if(!reference_ok(base))return EFI_COMPROMISED_DATA;
    if(!normal)line(L"Applying four RAM navigation bytes: ASUS Advanced -> Intel Advanced; root FormId 2710 -> 0000.\r\n");
    if(progress_failed)return EFI_DEVICE_ERROR;
    if(!normal) {
    saved[0]=base[0x167470];saved[1]=base[0x167471];saved[2]=base[0x167680];saved[3]=base[0x167681];
    navigation_edited=1;
    v=base;v[0x167470]=0x12;v[0x167471]=0x27;v[0x167680]=0;v[0x167681]=0;
    if(!candidate_bytes(base)){line(L"RAM edit failed readback.\r\n");s=EFI_DEVICE_ERROR;goto cleanup;}
    }
    if(normal) {
        s=extend_oem_resource();
        if(EFI_ERROR(s)){hex_status(L"BLOCKED: normal ASUS resource extension unavailable: ",s);goto cleanup;}
    }
    line(L"Checking native Setup session lifecycle.\r\n");
    if(progress_failed){s=EFI_DEVICE_ERROR;goto cleanup;}
    /* ASUS init clears 0x167ae0 before checking initialized-state 0x1e2c00.
     * Do not repeat it when launched from an already initialized BIOS session.
     * Preserve ASUS globals; never force an initialized flag or free UI objects. */
    if(base[0x1e2c00]==0) {
        line(L"Fresh Setup session: calling native initialization.\r\n");
        s=((ESA_INIT)table[12])(image,screen);
        hex_status(L"Native initialization result: ",s);
        if(EFI_ERROR(s))goto cleanup;
    } else if(base[0x1e2c00]==1) {
        line(L"Existing Setup session: skip redundant initialization; preserve OEM state.\r\n");
        s=EFI_SUCCESS;
    } else {
        line(L"BLOCKED: unexpected ASUS initialized-state value.\r\n");
        s=EFI_COMPROMISED_DATA;goto cleanup;
    }
    hex_status(L"OEM session flag after entry handling: ",base[0x167ae0]);

    /* Native init may itself arm a boot-services watchdog. Disarm again
     * before handing control to the long-running interactive Setup UI. */
    s=disable_boot_watchdog(L"Watchdog check after native initialization");
    if(EFI_ERROR(s))goto cleanup;
    if(table[13]!=(UINTN)base+REF_SHOW_RVA || !equal(base+REF_SHOW_RVA,ref_show,sizeof(ref_show))) {
        s=EFI_COMPROMISED_DATA;goto cleanup;
    }
    if(!normal && !candidate_bytes(base)) {
        line(L"BLOCKED: native initialization changed the navigation fields.\r\n");
        s=EFI_COMPROMISED_DATA;goto cleanup;
    }
    if(normal) {
        line(L"Opening normal ASUS BIOS. Voltage magnitude now accepts 0-255 mV; original minus-only prefix retained.\r\n");
        line(L"Stock help text may still say 0-80. The new input maximum is 255.\r\n");
        line(L"No voltage is applied automatically. Saving in BIOS changes persistent settings.\r\n");
    } else line(L"Opening hidden BIOS menus. Saving changes persistent settings.\r\n");
    line(L"This app requests no flash, voltage, lock, security or settings-save writes. OEM Setup callbacks still execute.\r\n");
    if(progress_failed){s=EFI_DEVICE_ERROR;goto cleanup;}
    s=drain_pending_keys();
    if(EFI_ERROR(s))goto cleanup;
    if(progress_failed){s=EFI_DEVICE_ERROR;goto cleanup;}
    s=((ESA_SHOW)table[13])();
    hex_status(L"Native Setup returned (raw return value): ",s);
    configuration_snapshot();
cleanup:
    /* All paths after the first byte edit share checked cleanup, including
     * partial readback failure and native-init errors. Preserve the OEM status. */
    cleanup=navigation_edited?restore(base,saved):EFI_SUCCESS;
    { EFI_STATUS h=restore_oem_resource();if(EFI_ERROR(h))cleanup=h; }
    hex_status(L"Cleanup result: ",cleanup);
    if(EFI_ERROR(cleanup))return cleanup;
    return s;
}
/* The optional sibling is an application, loaded under normal firmware policy. */
static EFI_STATUS launch_uv(EFI_HANDLE image) {
    EFI_LOADED_IMAGE_PROTOCOL *li=NULL;
    EFI_GUID dp=EFI_DEVICE_PATH_PROTOCOL_GUID;
    UINT8 *src=NULL, *buf=NULL;
    EFI_HANDLE child=NULL;
    static CHAR16 file[]=L"\\EFI\\G615UV\\uv.efi";
    if(EFI_ERROR(boot->HandleProtocol(image,&loaded_guid,(VOID**)&li)) || !li || !li->DeviceHandle ||
       EFI_ERROR(boot->HandleProtocol(li->DeviceHandle,&dp,(VOID**)&src)) || !src)return EFI_NOT_FOUND;
    UINTN i=0, len=4+sizeof(file);
    while(i<=4092) {
        UINTN n=src[i+2]+256u*src[i+3];
        if(n<4 || n>4096-i)return EFI_LOAD_ERROR;
        if(src[i]==END_DEVICE_PATH_TYPE){
            if(n!=4 || src[i+1]!=END_ENTIRE_DEVICE_PATH_SUBTYPE)return EFI_LOAD_ERROR;
            break;
        }
        i+=n;
    }
    if(!i || i>4092)return EFI_LOAD_ERROR;
    EFI_STATUS s=boot->AllocatePool(EfiBootServicesData,i+len+4,(VOID**)&buf);
    if(EFI_ERROR(s)||!buf)return EFI_OUT_OF_RESOURCES;
    boot->CopyMem(buf,src,i);
    buf[i]=MEDIA_DEVICE_PATH;buf[i+1]=MEDIA_FILEPATH_DP;
    buf[i+2]=(UINT8)len;buf[i+3]=(UINT8)(len>>8);
    boot->CopyMem(buf+i+4,file,sizeof(file));
    boot->CopyMem(buf+i+len,src+i,4);
    s=boot->LoadImage(FALSE,image,(EFI_DEVICE_PATH_PROTOCOL*)buf,NULL,0,&child);
    boot->FreePool(buf);
    if(EFI_ERROR(s)){
        if(child && child!=image)boot->UnloadImage(child);
        return s;
    }
    if(!child || child==image)return EFI_LOAD_ERROR;
    return boot->StartImage(child,NULL,NULL);
}
static EFI_STATUS choose_route(int *normal,int *cancel,int allow_uv) {
    EFI_STATUS s;EFI_INPUT_KEY k;UINTN which;
    *cancel=0;*normal=0;
    line(L"\r\nG615JPR BIOS 321 - choose a BIOS interface\r\n");
    line(L"1 - Hidden BIOS menus (existing route)\r\n");
    line(L"2 - Normal ASUS BIOS, extended Core offset: magnitude 0-255 mV, original minus-only prefix\r\n");
    if(allow_uv)line(L"3 - Run optional G615UV from this USB (applies profile and starts Windows)\r\n");
    line(L"0 - Exit USB (firmware may continue booting Windows)\r\n");
    line(L"No automatic choice. No offsets are applied by this launcher.\r\n");
    line(L"The range is an input limit, not a stability recommendation.\r\n");
    if(!screen->ConIn || !screen->ConIn->ReadKeyStroke || !screen->ConIn->WaitForKey || !boot->WaitForEvent)return EFI_UNSUPPORTED;
    s=drain_pending_keys();if(EFI_ERROR(s))return s;
    for(;;) {
        s=boot->WaitForEvent(1,&screen->ConIn->WaitForKey,&which);if(EFI_ERROR(s))return s;
        s=screen->ConIn->ReadKeyStroke(screen->ConIn,&k);
        if(s==EFI_NOT_READY)continue;if(EFI_ERROR(s))return s;
        if(k.ScanCode==0 && (k.UnicodeChar==L'1' || k.UnicodeChar==L'2')) {
            *normal=k.UnicodeChar==L'2';return EFI_SUCCESS;
        }
        if(allow_uv && !k.ScanCode && k.UnicodeChar==L'3'){*normal=3;return EFI_SUCCESS;}
        if(k.ScanCode==0 && k.UnicodeChar==L'0'){*cancel=1;return EFI_SUCCESS;}
    }
}
EFI_STATUS EFIAPI EfiMain(EFI_HANDLE image,EFI_SYSTEM_TABLE *st) {
    EFI_STATUS s,watchdog;CHAR16 saved[64]={0};EFI_INPUT_KEY key;UINTN which=0;int normal=0,cancel=0;
    if(!st || !st->BootServices)return EFI_INVALID_PARAMETER;
    if (!image || !st->BootServices->LocateProtocol || !identity(st->BootServices))
        return EFI_UNSUPPORTED;
    screen=st;boot=st->BootServices;
    line(L"G615 RUNTIME v14 STARTED - experimental native Setup route.\r\n");
    /* Capture this status in RAM first; save_log then flushes the captured
     * watchdog result into the new USB log. Never enter Setup on failure. */
    watchdog=disable_boot_watchdog(L"Watchdog check at launcher entry");
    s=save_log(image,st,saved);
    if(EFI_ERROR(s)){line(L"BLOCKED: could not open progress log on own USB.\r\n");goto done;}
    line(L"Progress log: ");line(saved);line(L"\r\n");
    if(EFI_ERROR(watchdog)){s=watchdog;goto done;}
    int first=1;
    for(;;) {
        s=choose_route(&normal,&cancel,first);
        if(EFI_ERROR(s) || cancel)goto done;
        if(normal==3){
            flush_progress();
            if(progress_failed || !progress_file){s=EFI_DEVICE_ERROR;goto done;}
            s=progress_file->Close(progress_file);progress_file=NULL;
            if(!EFI_ERROR(s))s=launch_uv(image);
            hex_status(L"G615UV returned or unavailable. Check EFI\\G615UV\\uv.efi: ",s);
            goto done;
        }
        first=0;
        line(normal?L"Selected: normal ASUS BIOS with extended OEM offset range.\r\n":L"Selected: hidden BIOS menus.\r\n");
        s=runtime(image,normal);hex_status(L"Runtime result: ",s);
        if(!EFI_ERROR(s) || progress_failed)break;
        line(L"BIOS was not opened successfully. Remaining in USB menu; no automatic boot continuation.\r\n");
    }
done:
    if(watchdog_disabled)line(L"Finished. Release keys, then press ENTER to return to firmware. Esc is ignored here.\r\n");
    else line(L"Watchdog disarm failed. Returning to the boot manager without an indefinite wait.\r\n");
    flush_progress();
    if(progress_failed && !EFI_ERROR(s)) {
        s=EFI_DEVICE_ERROR;
        if(st->ConOut)st->ConOut->OutputString(st->ConOut,L"Progress log failed; complete logging was not verified.\r\n");
    }
    if(progress_file){
        EFI_STATUS closed=progress_file->Close(progress_file);progress_file=0;
        if(EFI_ERROR(closed)) {
            if(!EFI_ERROR(s))s=closed;
            if(st->ConOut)st->ConOut->OutputString(st->ConOut,L"Progress log close returned an error.\r\n");
        }
    }
    if(watchdog_disabled && st->ConIn && st->ConIn->ReadKeyStroke && st->ConIn->WaitForKey && boot->WaitForEvent) {
        EFI_STATUS input;int waiting_for_empty=1;
        if(boot->Stall)boot->Stall(250000);
        for(;;) {
            input=st->ConIn->ReadKeyStroke(st->ConIn,&key);
            if(input==EFI_SUCCESS) {
                /* Do not accept an Enter that was queued before an empty read. */
                if(!waiting_for_empty && key.ScanCode==0 && key.UnicodeChar==L'\r')break;
                continue;
            }
            if(input!=EFI_NOT_READY) {
                if(!EFI_ERROR(s))s=input;break;
            }
            waiting_for_empty=0;
            input=boot->WaitForEvent(1,&st->ConIn->WaitForKey,&which);
            if(EFI_ERROR(input)){if(!EFI_ERROR(s))s=input;break;}
        }
    }
    return s;
}

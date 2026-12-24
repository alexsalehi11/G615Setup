#include "oem_form_reference.h"
static EFI_GUID resource_setup_guid={0x899407d7,0x99fe,0x43d8,{0x9a,0x21,0x79,0xec,0x32,0x8c,0xac,0x21}};
static UINT8 *resource_base;
static int resource_changed;
#define OEM_IMAGE_SIZE 0x273280u
#define OEM_FORM_RVA 0x147f56u
#define OEM_STORE_RVA 0x134ed5u
#define OEM_LIMIT_A 0x147fa5u
#define OEM_LIMIT_B 0x147fc8u

/* Locate an exact loaded firmware image by file GUID. Check the data region
 * through standard memory-map/attribute APIs; never clear page protections. */
static EFI_STATUS resource_writable(UINT8 *base) {
    UINTN needed=0,stride=0,key=0,capacity,attempt,at;UINT32 version=0;
    EFI_STATUS s;UINT8 *map=0;int good=0;EFI_MEMORY_ATTRIBUTE_PROTOCOL *ma=0;
    s=boot->GetMemoryMap(&needed,0,&key,&stride,&version);
    if(s!=EFI_BUFFER_TOO_SMALL || !stride || stride>4096 || needed>1024*1024)return EFI_UNSUPPORTED;
    for(attempt=0;attempt<3;attempt++) {
        if(needed>1024*1024 || !stride || stride>4096)return EFI_COMPROMISED_DATA;
        capacity=needed+stride*8;
        s=boot->AllocatePool(EfiBootServicesData,capacity,(VOID**)&map);
        if(EFI_ERROR(s)||!map)return EFI_OUT_OF_RESOURCES;
        needed=capacity;s=boot->GetMemoryMap(&needed,(EFI_MEMORY_DESCRIPTOR*)map,&key,&stride,&version);
        if(s==EFI_BUFFER_TOO_SMALL){boot->FreePool(map);map=0;continue;}
        if(EFI_ERROR(s)||needed>capacity||stride<sizeof(EFI_MEMORY_DESCRIPTOR)||needed%stride) {
            boot->FreePool(map);return EFI_COMPROMISED_DATA;
        }
        for(at=0;at<needed;at+=stride) {
            EFI_MEMORY_DESCRIPTOR *d=(EFI_MEMORY_DESCRIPTOR*)(map+at);
            if(descriptor_allows(d,(UINTN)base+OEM_FORM_RVA,sizeof(oem_original_form)))good=1;
        }
        boot->FreePool(map);map=0;break;
    }
    if(!good)return EFI_WRITE_PROTECTED;
    s=boot->LocateProtocol(&memattr_guid,0,(VOID**)&ma);
    if(!EFI_ERROR(s)&&ma&&ma->GetMemoryAttributes) {
        UINT64 attrs=0;UINTN page=((UINTN)base+OEM_FORM_RVA)&~(UINTN)4095;
        if((UINTN)base+OEM_FORM_RVA+sizeof(oem_original_form)>page+4096)return EFI_UNSUPPORTED;
        s=ma->GetMemoryAttributes(ma,page,4096,&attrs);
        if(EFI_ERROR(s)||(attrs&(EFI_MEMORY_RO|EFI_MEMORY_RP)))return EFI_WRITE_PROTECTED;
    } else if(s!=EFI_NOT_FOUND && s!=EFI_UNSUPPORTED)return EFI_UNSUPPORTED;
    return EFI_SUCCESS;
}
static int resource_identity(UINT8 *base,UINTN size) {
    UINT32 pe;
    if(size!=OEM_IMAGE_SIZE || base[0]!='M'||base[1]!='Z')return 0;
    pe=u32(base+0x3c);
    if(pe>4096 || pe+0x80>size || !equal(base+pe,"PE\0\0",4))return 0;
    if(base[pe+4]!=0x64 || base[pe+5]!=0x86 || base[pe+24]!=0x0b ||
       base[pe+25]!=0x02 || u32(base+pe+8)!=0 || u32(base+pe+24+56)!=OEM_IMAGE_SIZE)return 0;
    return equal(base+OEM_STORE_RVA,oem_varstore_reference,sizeof(oem_varstore_reference)) &&
           equal(base+OEM_FORM_RVA,oem_original_form,sizeof(oem_original_form));
}
static EFI_STATUS extend_oem_resource(void) {
    EFI_LOADED_IMAGE_PROTOCOL *li=0;EFI_STATUS s;
    line(L"Normal route: locating the original ASUS Setup loaded-image resource.\r\n");
    s=find_named_module(&resource_setup_guid,&li);
    hex_status(L"Exact ASUS Setup image lookup: ",s);
    if(EFI_ERROR(s)||!li)return EFI_ERROR(s)?s:EFI_NOT_FOUND;
    if(!li->ImageBase || (UINTN)li->ImageBase>~(UINTN)0-OEM_IMAGE_SIZE ||
       !resource_identity(li->ImageBase,li->ImageSize))return EFI_COMPROMISED_DATA;
    resource_base=li->ImageBase;
    s=resource_writable(resource_base);
    hex_status(L"ASUS resource writable-memory check: ",s);
    if(EFI_ERROR(s))return s;
    /* Recheck immediately before the only two resource writes. */
    if(!resource_identity(resource_base,li->ImageSize))return EFI_COMPROMISED_DATA;
    line(L"Exact ASUS form/store matched. Changing two RAM maximum bytes to 255.\r\n");
    if(progress_failed)return EFI_DEVICE_ERROR;
    resource_changed=1;
    ((volatile UINT8*)resource_base)[OEM_LIMIT_A]=255;
    ((volatile UINT8*)resource_base)[OEM_LIMIT_B]=255;
    if(!equal(resource_base+OEM_FORM_RVA,oem_extended_form,sizeof(oem_extended_form)))return EFI_DEVICE_ERROR;
    line(L"Two-byte resource change verified; sign, width and other form bytes unchanged.\r\n");
    return EFI_SUCCESS;
}
static EFI_STATUS restore_oem_resource(void) {
    EFI_STATUS s=EFI_SUCCESS;
    if(resource_changed) {
        UINTN i;UINT8 *form=resource_base+OEM_FORM_RVA;
        s=resource_writable(resource_base);
        if(EFI_ERROR(s))return s;
        for(i=0;i<sizeof(oem_original_form);i++) {
            int limit=i==OEM_LIMIT_A-OEM_FORM_RVA || i==OEM_LIMIT_B-OEM_FORM_RVA;
            if((!limit && form[i]!=oem_original_form[i]) ||
               (limit && form[i]!=oem_original_form[i] && form[i]!=255)) {
                line(L"RESTORE REFUSED: ASUS source form changed externally.\r\n");return EFI_COMPROMISED_DATA;
            }
        }
        ((volatile UINT8*)resource_base)[OEM_LIMIT_A]=oem_original_form[OEM_LIMIT_A-OEM_FORM_RVA];
        ((volatile UINT8*)resource_base)[OEM_LIMIT_B]=oem_original_form[OEM_LIMIT_B-OEM_FORM_RVA];
        if(!equal(form,oem_original_form,sizeof(oem_original_form)))return EFI_DEVICE_ERROR;
        line(L"Original ASUS source-form limits restored in RAM.\r\n");
    }
    resource_base=0;resource_changed=0;return s;
}

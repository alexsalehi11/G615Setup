/* SMBIOS protocol owns these records; cap traversal of its string area. */
static int record_string(EFI_SMBIOS_TABLE_HEADER *r,unsigned index,CHAR8 out[256]) {
    const UINT8 *p; UINTN used=0,n=0; unsigned current=1;
    if(!r || r->Length<4 || !index) return 0;
    p=(const UINT8*)r+r->Length;
    while(used<4096) {
        UINT8 c=*p++; used++;
        if(current==index) {
            if(!c) { out[n]=0; return n>0; }
            if(n>=255) return 0;
            out[n++]=(CHAR8)c;
        } else if(!c) {
            if(used>=4096 || !*p) return 0;
            current++;
        }
    }
    return 0;
}
static int ascii_eq(const CHAR8 *a,const CHAR8 *b) {
    /* Ignore OEM padding and ASCII case only. Keep the full model and revision. */
    while (*a==' ' || *a=='\t') ++a;
    while (*b) {
        CHAR8 x=*a++, y=*b++;
        if (x>='a' && x<='z') x-=32;
        if (y>='a' && y<='z') y-=32;
        if (x!=y) return 0;
    }
    while (*a==' ' || *a=='\t') ++a;
    return !*a;
}
static int identity(EFI_BOOT_SERVICES *bs) {
    EFI_SMBIOS_PROTOCOL *smb=0; EFI_SMBIOS_TABLE_HEADER *rec=0;
    EFI_SMBIOS_HANDLE h=0xfffe; EFI_SMBIOS_TYPE type=0;
    CHAR8 bios[256],model[256];
    if(EFI_ERROR(bs->LocateProtocol(&smbios_guid,0,(VOID**)&smb)) || !smb || !smb->GetNext) return 0;
    if(EFI_ERROR(smb->GetNext(smb,&h,&type,&rec,0)) || !rec || rec->Length<=5 ||
       !record_string(rec,((UINT8*)rec)[5],bios) || !ascii_eq(bios,"G615JPR.320")) return 0;
    h=0xfffe; type=1; rec=0;
    if(EFI_ERROR(smb->GetNext(smb,&h,&type,&rec,0)) || !rec || rec->Length<=5 ||
       !record_string(rec,((UINT8*)rec)[5],model)) return 0;
    return ascii_eq(model,"ROG Strix G16 G615JPR_G615JPR");
}

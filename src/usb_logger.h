#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include "log_directory.h"

static EFI_GUID loaded_guid=EFI_LOADED_IMAGE_PROTOCOL_GUID;
static EFI_GUID fs_guid=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
static CHAR8 text_log[65536];
static UINTN text_used;
static UINTN text_written;
static EFI_FILE_PROTOCOL *progress_file;
static int progress_failed;
static void flush_progress(void) {
    UINTN n;
    EFI_STATUS s;
    if(!progress_file || progress_failed || text_written==text_used) return;
    n=text_used-text_written;
    s=progress_file->Write(progress_file,&n,text_log+text_written);
    if(EFI_ERROR(s) || n!=text_used-text_written) {progress_failed=1;return;}
    text_written=text_used;
    if(EFI_ERROR(progress_file->Flush(progress_file))) progress_failed=1;
}
static void capture(CHAR16 *s) {
    UINTN i=0;int newline=0;
    while(s[i] && text_used<sizeof(text_log)-1) {
        if(s[i]=='\n') newline=1;
        text_log[text_used++]=(s[i]<128)?(CHAR8)s[i]:'?';i++;
    }
    /* Never claim a complete audit trail after silently truncating it. */
    if(s[i]) progress_failed=1;
    text_log[text_used]=0;
    if(newline) flush_progress();
}
static void out(EFI_SYSTEM_TABLE *st,CHAR16 *s) {
    capture(s);
    if(st && st->ConOut) st->ConOut->OutputString(st->ConOut,s);
}
static EFI_STATUS save_log(EFI_HANDLE image,EFI_SYSTEM_TABLE *st,CHAR16 saved[64]) {
    EFI_LOADED_IMAGE_PROTOCOL *loaded=0; EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs=0;
    EFI_FILE_PROTOCOL *root=0,*file=0; EFI_STATUS s; UINTN i; CHAR16 name[64];
    const CHAR16 prefix[]=L"\\G615-Logs\\RUNRT-000.TXT";
    s=st->BootServices->HandleProtocol(image,&loaded_guid,(VOID**)&loaded);
    if(EFI_ERROR(s) || !loaded || !loaded->DeviceHandle) return EFI_NOT_FOUND;
    /* No scan/fallback to ANY other filesystem or disk. */
    s=st->BootServices->HandleProtocol(loaded->DeviceHandle,&fs_guid,(VOID**)&fs);
    if(EFI_ERROR(s) || !fs) return EFI_NOT_FOUND;
    s=fs->OpenVolume(fs,&root);if(EFI_ERROR(s) || !root) return EFI_NOT_FOUND;
    s=ensure_log_directory(root);
    if(EFI_ERROR(s)){root->Close(root);return s;}
    for(i=0;i<1000;i++) {
        UINTN j;for(j=0;j<sizeof(prefix)/sizeof(prefix[0]);j++) name[j]=prefix[j];
        name[17]=(CHAR16)('0'+i/100);name[18]=(CHAR16)('0'+(i/10)%10);name[19]=(CHAR16)('0'+i%10);
        /* Existing logs are never opened for writing or truncated. */
        s=root->Open(root,&file,name,EFI_FILE_MODE_READ,0);
        if(!EFI_ERROR(s)) { file->Close(file);file=0;continue; }
        if(s!=EFI_NOT_FOUND) {root->Close(root);return s;}
        s=root->Open(root,&file,name,EFI_FILE_MODE_CREATE|EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE,0);
        if(EFI_ERROR(s) || !file) {root->Close(root);return EFI_DEVICE_ERROR;}
        progress_file=file;root->Close(root);
        for(j=0;j<sizeof(prefix)/sizeof(prefix[0]);j++) saved[j]=name[j];
        flush_progress();
        return progress_failed?EFI_DEVICE_ERROR:EFI_SUCCESS;
    }
    root->Close(root);return EFI_VOLUME_FULL;
}

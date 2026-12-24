#include <stdio.h>
#include <stdint.h>
#include <wchar.h>
#include "select_target.h"
typedef int EFI_STATUS;
typedef struct File EFI_FILE_PROTOCOL;
struct File {
    int (*Open)(struct File *,struct File **,const wchar_t *,int,int);
    int (*Close)(struct File *);
};
enum {EFI_NOT_FOUND=1,EFI_INVALID_PARAMETER=2,EFI_DEVICE_ERROR=3,EFI_FILE_MODE_READ=1,
      EFI_FILE_MODE_WRITE=2,EFI_FILE_MODE_CREATE=4,EFI_FILE_DIRECTORY=16};
#define EFI_ERROR(e) ((e)!=0)
#include "log_directory.h"
static int mode, calls, closes;
static int release(struct File *p) { ++closes; return mode==4?8:0; }
static int open_dir(struct File *p,struct File **out,const wchar_t *path,int flags,int attr) {
    if (wcscmp(path,L"\\G615-Logs")) return 99;
    ++calls;
    if (calls==1) {
        if (flags!=1 || attr!=0) return 99;
        if (mode==1 || mode==2) return EFI_NOT_FOUND;
        if (mode==3) return 9;
    } else {
        if (flags!=7 || attr!=16) return 99;
        if (mode==2) return 9;
    }
    *out=mode==5?NULL:p;
    return 0;
}
int main(void) {
    for (int a=-1;a<=2;a++) for (int b=-1;b<=2;b++)
        if (select_target(a,b)!=(a==1&&b==0?320:a==0&&b==1?321:0)) return 1;
    int expected[]={0,0,9,9,8,3};
    struct File root={open_dir,release};
    for (mode=0;mode<6;mode++){
        calls=closes=0;
        if (ensure_log_directory(&root)!=expected[mode] ||
            calls!=1+(mode==1||mode==2) || closes!=(mode==0||mode==1||mode==4)) return 2;
    }
    puts("PASS: 16 dispatch and 6 log-directory cases");
    return 0;
}

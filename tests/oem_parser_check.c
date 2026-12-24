#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t UINT8;typedef uint32_t UINT32;typedef size_t UINTN;typedef int EFI_STATUS;
#define EFI_COMPROMISED_DATA 1
#define EFI_SUCCESS 0
#define EFI_NOT_FOUND 2
#define EFI_HII_PACKAGE_FORMS 2
#include "oem_form_reference.h"
static UINT32 u32(const UINT8*p){return (UINT32)p[0]|((UINT32)p[1]<<8)|((UINT32)p[2]<<16)|((UINT32)p[3]<<24);}
static unsigned u16(const UINT8*p){return p[0]|((unsigned)p[1]<<8);}
static int equal(const void*a,const void*b,UINTN n){return !memcmp(a,b,n);}
static void put32(UINT8*p,UINT32 v){p[0]=(UINT8)v;p[1]=(UINT8)(v>>8);p[2]=(UINT8)(v>>16);p[3]=(UINT8)(v>>24);}
static EFI_STATUS locate_oem_form(const UINT8 *b,UINTN n,UINTN *where,UINTN *package) {
    UINTN at=20,hits=0,stores=0;int ended=0;
    if(n<24 || u32(b+16)!=n)return EFI_COMPROMISED_DATA;
    while(at<n) {
        UINTN len,pos;UINT8 type;
        if(n-at<4)return EFI_COMPROMISED_DATA;
        len=u32(b+at)&0xffffff;type=b[at+3];
        if(len<4 || len>n-at)return EFI_COMPROMISED_DATA;
        if(type==0xdf) {
            if(len!=4 || at+len!=n)return EFI_COMPROMISED_DATA;
            ended=1;break;
        }
        if(type==EFI_HII_PACKAGE_FORMS) {
            for(pos=at+4;pos<at+len;) {
                UINTN step;
                if(at+len-pos<2)return EFI_COMPROMISED_DATA;
                step=b[pos+1]&0x7f;
                if(step<2 || step>at+len-pos)return EFI_COMPROMISED_DATA;
                if(b[pos]==0x24 && step==sizeof(oem_varstore_reference) && equal(b+pos,oem_varstore_reference,sizeof(oem_varstore_reference)))stores++;
                if(b[pos]==1 && step==6 && u16(b+pos+2)==0x2ab3) {
                    /* Form IDs are local to a form set; an unrelated package
                     * may reuse 2AB3. Only the complete exact form is a hit. */
                    if(sizeof(oem_original_form)<=at+len-pos &&
                       equal(b+pos,oem_original_form,sizeof(oem_original_form))) {
                        hits++;*where=pos;*package=at;
                    }
                }
                pos+=step;
            }
        }
        at+=len;
    }
    if(!ended)return EFI_COMPROMISED_DATA;
    if(hits && stores!=1)return EFI_COMPROMISED_DATA;
    return hits==1?EFI_SUCCESS:hits?EFI_COMPROMISED_DATA:EFI_NOT_FOUND;
}
int main(void){
 UINT8 b[4096]={0},old[4096];UINTN n=20+4+sizeof(oem_varstore_reference)+sizeof(oem_original_form)+4,p=0,q=0;unsigned count=0;
 put32(b+16,(UINT32)n);put32(b+20,(UINT32)(4+sizeof(oem_varstore_reference)+sizeof(oem_original_form))|(2u<<24));
 memcpy(b+24,oem_varstore_reference,sizeof(oem_varstore_reference));memcpy(b+24+sizeof(oem_varstore_reference),oem_original_form,sizeof(oem_original_form));put32(b+n-4,4u|(0xdfu<<24));
 if(locate_oem_form(b,n,&p,&q)!=0||p!=24+sizeof(oem_varstore_reference)||q!=20)return 1;count++;
 memcpy(old,b,sizeof b);
 for(UINTN i=0;i<n;i++){if(locate_oem_form(b,i,&p,&q)==0)return 2;count++;}
 b[24+sizeof(oem_varstore_reference)+10]^=1;if(locate_oem_form(b,n,&p,&q)==0)return 3;count++;memcpy(b,old,sizeof b);
 put32(b+20,(2u<<24)|0xffffffu);if(locate_oem_form(b,n,&p,&q)==0)return 4;count++;memcpy(b,old,sizeof b);
 b[25+sizeof(oem_varstore_reference)]=0;if(locate_oem_form(b,n,&p,&q)==0)return 5;count++;memcpy(b,old,sizeof b);
 b[n-1]=0;if(locate_oem_form(b,n,&p,&q)==0)return 6;count++;memcpy(b,old,sizeof b);
 memcpy(b+24+sizeof(oem_varstore_reference)+sizeof(oem_original_form),oem_original_form,sizeof(oem_original_form));n+=sizeof(oem_original_form);
 put32(b+16,(UINT32)n);put32(b+20,(UINT32)(4+sizeof(oem_varstore_reference)+2*sizeof(oem_original_form))|(2u<<24));put32(b+n-4,4u|(0xdfu<<24));
 if(locate_oem_form(b,n,&p,&q)==0)return 7;count++;
 printf("Parser boundary and malformed-package checks passed: %u\n",count);return 0;
}

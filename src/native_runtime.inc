// Native helpers shared by the two extension builds.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

#include <stdlib.h>

typedef struct { union {char small[16];char *ptr;};size_t len,cap; } Str;
static uintptr_t base;
static HMODULE module;
static Str strview(const char *s) {Str v={0};v.len=strlen(s);if(v.len<=15){memcpy(v.small,s,v.len+1);v.cap=15;}else{v.ptr=(char*)s;v.cap=v.len;}return v;}
static const char *chars(const Str*s) {return s->cap>15?s->ptr:s->small;}
static Str view(const char*s){return strview(s);}

static bool readmem(uintptr_t at,void*out,size_t size){SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),(void*)at,out,size,&got)&&got==size;}
static uintptr_t ptr(uintptr_t at){uintptr_t v=0;readmem(at,&v,8);return v;}
static int integer(uintptr_t at){int v=0;readmem(at,&v,4);return v;}

static void absoluteJump(unsigned char *at,void *to) {at[0]=0xff;at[1]=0x25;memset(at+2,0,4);memcpy(at+6,&to,8);}
static void* hook(uintptr_t rva,int length,void*fn) {
 unsigned char *at=(unsigned char*)(base+rva),*block=0;
 for(uintptr_t distance=0x10000;distance<0x70000000;distance+=0x10000) {block=VirtualAlloc((void*)((base+distance)&~0xffffull),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(block)break;}
 if(!block)return 0;
 if(at[0]==0xe9){int32_t oldDelta;memcpy(&oldDelta,at+1,4);absoluteJump(block,at+5+oldDelta);}else{memcpy(block,at,length);absoluteJump(block+length,at+length);}absoluteJump(block+64,fn);
 DWORD old;VirtualProtect(block,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),block,4096);
 unsigned char replacement[8]={0xe9,0,0,0,0,0x90,0x90,0x90};int32_t delta=(int32_t)((block+64)-(at+5));memcpy(replacement+1,&delta,4);
 if(!VirtualProtect(at,8,PAGE_EXECUTE_READWRITE,&old))return 0;
 InterlockedExchange64((volatile LONG64*)at,*(LONG64*)replacement);DWORD tmp;VirtualProtect(at,8,old,&tmp);FlushInstructionCache(GetCurrentProcess(),at,8);return block;
}
static void* vtableReplace(uintptr_t at,void*fn){DWORD old,tmp;void*previous=*(void**)at;if(!VirtualProtect((void*)at,8,PAGE_READWRITE,&old))return 0;InterlockedExchangePointer((void*volatile*)at,fn);VirtualProtect((void*)at,8,old,&tmp);return previous;}

static void controlBool(void*c,int slot,bool b){if(c)((void(*)(void*,bool))(*(uintptr_t**)c)[slot])(c,b);}
static void controlRect(void*c,int *r){if(c)((void(*)(void*,int*))(*(uintptr_t**)c)[8])(c,r);}

typedef struct {void**vt;int unused,status;const unsigned char*bytes;size_t len,pos;} FormInput;
static intptr_t formRead(FormInput*i,void*out,size_t n){size_t remain=i->len-i->pos;if(n>remain){n=remain;i->status=3;}memcpy(out,i->bytes+i->pos,n);i->pos+=n;return n;}
static intptr_t formNop(void*a,...){return 0;}
static void nglVisibleRect(void*c,bool visible,int*rect){
 if(!c)return;int empty[4]={0};int*target=visible?rect:empty;
 // Remove the old drawing before moving; never expose a zero-sized control.
 if(!visible)controlBool(c,12,false);
 if(memcmp((char*)c+0x48,target,16))controlRect(c,target);
 if(visible)controlBool(c,12,true);
}

#define SCALING_RELEASE
#include "native_runtime.inc"
#include "native_menu_show.inc"
#include "ui_scaling.inc"

__declspec(dllexport) DWORD WINAPI Install(void*unused){
 base=(uintptr_t)GetModuleHandleW(0);
 if(memcmp((void*)(base+0x227bf000),"TWSCALE001",10))return 1;
 return installScaleProbe()?0:8;
}

BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,void*reserved){
 if(reason==DLL_PROCESS_ATTACH){
  module=instance;
  DisableThreadLibraryCalls(instance);
 }
 return TRUE;
}

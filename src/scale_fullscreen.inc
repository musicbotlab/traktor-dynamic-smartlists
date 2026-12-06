// Register fullscreen with the Shell and raise the active fullscreen window.
static void*scaleTaskbar;
static bool scaleTaskbarOwnCOM;
static bool scaleFullscreenRaised;
static void scaleFitFullscreenWindow(void){
 HWND h=scaleSubclassWindow;if(!h)return;
 LONG_PTR style=GetWindowLongPtrW(h,GWL_STYLE);if(!(style&WS_POPUP)||(style&(WS_CAPTION|WS_THICKFRAME))||IsIconic(h))return;
 DPI_AWARENESS_CONTEXT previous=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(h));
 MONITORINFO mi={.cbSize=sizeof(mi)};if(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi))SetWindowPos(h,0,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOSENDCHANGING);
 if(previous)SetThreadDpiAwarenessContext(previous);
}
static void scaleNotifyFullscreen(HWND h,bool destroying){
 bool fullscreen=false;
 if(!destroying&&!IsIconic(h)){
  DPI_AWARENESS_CONTEXT previous=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(h));
  RECT r;MONITORINFO mi={.cbSize=sizeof(mi)};
  LONG_PTR style=GetWindowLongPtrW(h,GWL_STYLE);
  // At large scales Traktor's native minimum layout can exceed the monitor.
  // Such a fullscreen window still covers the display and needs Shell handling.
  fullscreen=(style&WS_POPUP)&&!(style&(WS_CAPTION|WS_THICKFRAME))
    &&GetWindowRect(h,&r)&&GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi)
    &&r.left<=mi.rcMonitor.left+2&&r.top<=mi.rcMonitor.top+2&&r.right>=mi.rcMonitor.right-2&&r.bottom>=mi.rcMonitor.bottom-2;
  if(previous)SetThreadDpiAwarenessContext(previous);
 }
 // Keep only the foreground fullscreen window above the taskbar. Release the
 // flag when focus leaves Traktor, on minimization, and on fullscreen exit.
 HWND foreground=GetForegroundWindow();bool active=foreground&&(foreground==h||GetAncestor(foreground,GA_ROOTOWNER)==h);
 bool raise=fullscreen&&active&&!destroying;
 if(raise!=scaleFullscreenRaised&&SetWindowPos(h,raise?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE))scaleFullscreenRaised=raise;
 if(!scaleTaskbar&&!destroying){
  static const GUID cls={0x56fdf344,0xfd6d,0x11d0,{0x95,0x8a,0,0x60,0x97,0xc9,0xa0,0x90}};
  static const GUID iid={0x602d4995,0xb13a,0x429b,{0xa6,0x6e,0x19,0x35,0xe4,0x4f,0x43,0x17}};
  HMODULE ole=GetModuleHandleW(L"ole32.dll");if(!ole)ole=LoadLibraryW(L"ole32.dll");
  HRESULT(WINAPI*create)(const GUID*,void*,DWORD,const GUID*,void**)=ole?(void*)GetProcAddress(ole,"CoCreateInstance"):0;
  HRESULT hr=create?create(&cls,0,1,&iid,&scaleTaskbar):E_FAIL;
  if(hr==(HRESULT)0x800401f0){HRESULT(WINAPI*init)(void*,DWORD)=(void*)GetProcAddress(ole,"CoInitializeEx");if(init&&SUCCEEDED(init(0,2))){scaleTaskbarOwnCOM=true;hr=create(&cls,0,1,&iid,&scaleTaskbar);}}
  if(SUCCEEDED(hr)&&scaleTaskbar){hr=((HRESULT(WINAPI*)(void*))(*(void***)scaleTaskbar)[3])(scaleTaskbar);if(FAILED(hr)){((ULONG(WINAPI*)(void*))(*(void***)scaleTaskbar)[2])(scaleTaskbar);scaleTaskbar=0;}}
 }
 if(scaleTaskbar){
  HRESULT result=((HRESULT(WINAPI*)(void*,HWND,BOOL))(*(void***)scaleTaskbar)[8])(scaleTaskbar,h,fullscreen);
#ifdef UI_SCALE_DIAGNOSTICS
  char path[2048];GetModuleFileNameA(module,path,sizeof(path));char*s=strrchr(path,'\\');strcpy(s+1,"ui-scale-fullscreen.txt");FILE*f=fopen(path,"a");if(f){fprintf(f,"hwnd=%p foreground=%p fullscreen=%d result=%lx\n",h,GetForegroundWindow(),fullscreen,(unsigned long)result);fclose(f);}
#endif
  if(destroying){((ULONG(WINAPI*)(void*))(*(void***)scaleTaskbar)[2])(scaleTaskbar);scaleTaskbar=0;}
 }
 if(destroying)scaleFullscreenRaised=false;
 if(destroying&&scaleTaskbarOwnCOM){HMODULE ole=GetModuleHandleW(L"ole32.dll");void(WINAPI*uninit)(void)=ole?(void*)GetProcAddress(ole,"CoUninitialize"):0;if(uninit)uninit();scaleTaskbarOwnCOM=false;}
}

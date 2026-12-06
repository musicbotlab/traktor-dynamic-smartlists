// Traktor window, Preferences, and Favorites scaling.
static float (*scaleOriginalRatio)(void*);
static float (*scaleOriginalGeometryRatio)(void*,bool);
static uintptr_t (*scaleOriginalCreate)(void*,void*,int,unsigned,unsigned);
static uintptr_t (*scaleOriginalDialogCreate)(void*,void*);
static UINT (WINAPI *scaleOriginalWindowDpi)(HWND);
static UINT (WINAPI *scaleOriginalSystemDpi)(void);
static intptr_t (*scaleOriginalMessage)(void*,unsigned,uintptr_t,intptr_t);
static intptr_t (*scaleOriginalMainMessage)(void*,unsigned,uintptr_t,intptr_t);
static float scaleOverride;
static bool scaleCustomMode;
static void* scaleObjects[128];
static HWND scaleHandles[128];
static unsigned scaleSeen;
static void(*scaleOriginalAttach)(void*,HWND);
static bool scaleObjectLive(unsigned i){
 HWND h=scaleHandles[i];uintptr_t fields[4];SIZE_T got=0;
 if(!h||!IsWindow(h)||!ReadProcessMemory(GetCurrentProcess(),scaleObjects[i],fields,sizeof(fields),&got)||got!=sizeof(fields)||fields[3]!=(uintptr_t)h)return false;
 return fields[0]==base+0x21025648||fields[0]==base+0x21025348||fields[0]==base+0x21024df8;
}
static HWND scaleTextDialogHost,scaleLastCheckedHost;
static unsigned scaleTextDialogKind;
static HWND scaleSplashWindow;
static void*scaleSplashObject;
static unsigned scaleSplashDepth;
static bool scaleSplashCentered;
static bool(*scaleOriginalStartupSplashEvent)(void*,int,void*);
static bool(*scaleOriginalAboutSplashEvent)(void*,int,void*);
static void scaleAttachProbe(void*o,HWND h){
 if(!h){
  if(o==scaleSplashObject){scaleSplashObject=0;scaleSplashWindow=0;scaleSplashCentered=false;}
  HWND old=*(HWND*)((char*)o+0x18);
  HWND root=old?GetAncestor(old,GA_ROOT):0;
  if(root==scaleTextDialogHost){scaleTextDialogHost=0;scaleTextDialogKind=0;}
  if(root==scaleLastCheckedHost)scaleLastCheckedHost=0;
 }
 if(!h)for(unsigned i=0;i<scaleSeen;i++)if(scaleObjects[i]==o){scaleObjects[i]=0;scaleHandles[i]=0;}
 scaleOriginalAttach(o,h);
}
static WNDPROC scalePreviousProc;
static HWND scaleSubclassWindow;
static DWORD scaleUiThread;
#include "scale_fullscreen.inc"
static char scaleSettingsPath[2048];
static void scaleRefreshPreferences(void);
static void*scalePreferencesRoot(void);
static void*scaleQuickPlaylistsForm;
static void scaleRefreshQuickPlaylists(void);
static unsigned scaleTextDepth;
static int scaleMenuPercent=100;
static int scaleCommittedTextPercent=100;
static bool scaleBatchResize;
#define SCALE_TEXT_REDRAW (WM_APP+0x348)
#define SCALE_PROBE_MESSAGE (WM_APP+0x345)
#define SCALE_FULLSCREEN_UPDATE (WM_APP+0x347)
static bool scaleTextRedrawPending,scaleFullscreenPending;

static void scaleQueueFullscreenUpdate(HWND window){
 if(!scaleFullscreenPending&&window)
  scaleFullscreenPending=PostMessageW(window,SCALE_FULLSCREEN_UPDATE,0,0)!=0;
}

// Both the canvas and its pointer coordinates use the native window ratio.
enum { ScalePreferences=1, ScaleSmartList, ScaleAdvancedSearch };
static unsigned scaleDialogKind(HWND window){
 if(!window||window==scaleSubclassWindow)return 0;
 HWND host=GetAncestor(window,GA_ROOT);
 if(!host)return 0;
 if(host==scaleTextDialogHost)return scaleTextDialogKind;
 if(host==scaleLastCheckedHost)return 0;
 wchar_t title[48];
 if(!GetWindowTextW(host,title,48))return 0;
 scaleLastCheckedHost=host;
 unsigned kind=0;
 if(!wcscmp(title,L"Preferences"))kind=ScalePreferences;
 else if(!_wcsicmp(title,L"Smartlist"))kind=ScaleSmartList;
 else if(!wcscmp(title,L"Track Collection Advanced Search")||
         !wcscmp(title,L"Beatport Advanced Search"))kind=ScaleAdvancedSearch;
 if(kind){scaleTextDialogHost=host;scaleTextDialogKind=kind;}
 return kind;
}

static float scaleFitDialogRatio(HWND window,unsigned kind,float baseRatio,int percent){
 if(!kind||percent==100||(kind==ScalePreferences&&percent<100))return baseRatio;
 float target=baseRatio*percent/100.0f;
 if(percent<100)return target;
 const int widths[]={0,654,625,620},heights[]={0,750,400,406};
 MONITORINFO monitor={.cbSize=sizeof(monitor)};
 if(GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor)){
  // Reserve room for the Windows title bar and frame.
  float width=(monitor.rcWork.right-monitor.rcWork.left-32)/(float)widths[kind];
  float height=(monitor.rcWork.bottom-monitor.rcWork.top-72)/(float)heights[kind];
  target=fminf(target,fminf(width,height));
 }
 return fmaxf(baseRatio,target);
}
static float scaleDialogRatio(HWND window,float baseRatio,int percent){
 return scaleFitDialogRatio(window,scaleDialogKind(window),baseRatio,percent);
}
static void scaleInvalidateText(void){
 if(!scaleTextRedrawPending&&scaleSubclassWindow)
  scaleTextRedrawPending=PostMessageW(scaleSubclassWindow,SCALE_TEXT_REDRAW,0,0)!=0;
}
static void scaleCenterSplash(HWND window){
 HWND host=GetAncestor(window,GA_ROOT);
 if(!host||host==scaleSubclassWindow)return;
 DPI_AWARENESS_CONTEXT previous=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(host));
 HWND owner=GetWindow(host,GW_OWNER);
 HMONITOR monitor=MonitorFromWindow(owner?owner:host,MONITOR_DEFAULTTONEAREST);
 MONITORINFO info={.cbSize=sizeof(info)};
 RECT rect;
 if(GetWindowRect(host,&rect)&&GetMonitorInfoW(monitor,&info)){
  int width=rect.right-rect.left,height=rect.bottom-rect.top;
  if(width>0&&height>0){
   RECT work=info.rcMonitor;
   int x=work.left+((work.right-work.left)-width)/2;
   int y=work.top+((work.bottom-work.top)-height)/2;
   scaleSplashCentered=true;
   SetWindowPos(host,0,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
  }
 }
 if(previous)SetThreadDpiAwarenessContext(previous);
}
static bool scaleIsSplashObject(void*object){
 if(!object)return false;
 if(object==scaleSplashObject)return true;
 void*owner=*(void**)((char*)object+8);
 if(!owner)return false;
 uintptr_t type=*(uintptr_t*)owner-base;
 return type==0x32075e0||type==0x32077a8;
}
static bool scaleSplashEvent(void*self,int message,void*data,bool about){
 void*object=*(void**)((char*)self+8);
 HWND window=object?*(HWND*)((char*)object+0x18):0;
 if(window&&IsWindow(window)&&window!=scaleSplashWindow){
  scaleSplashObject=object;scaleSplashWindow=window;scaleSplashCentered=false;
 }
 scaleSplashDepth++;
 if(window&&message==2&&!scaleSplashCentered)scaleCenterSplash(window);
 bool result=(about?scaleOriginalAboutSplashEvent:scaleOriginalStartupSplashEvent)(self,message,data);
 scaleSplashDepth--;
 return result;
}
static bool scaleStartupSplashEvent(void*self,int message,void*data){return scaleSplashEvent(self,message,data,false);}
static bool scaleAboutSplashEvent(void*self,int message,void*data){return scaleSplashEvent(self,message,data,true);}
static bool installScalePreferences(void);
static LRESULT CALLBACK scaleWindowProc(HWND,UINT,WPARAM,LPARAM);
static void scaleAttachMain(void*o){
 HWND h=*(HWND*)((char*)o+0x18);if(!h||*(uintptr_t*)o!=base+0x21025648||scaleSubclassWindow==h)return;
 scalePreviousProc=(WNDPROC)SetWindowLongPtrW(h,GWLP_WNDPROC,(LONG_PTR)scaleWindowProc);
 if(scalePreviousProc){scaleSubclassWindow=h;scaleUiThread=GetCurrentThreadId();}
}
static bool scaleVirtualDpiCaller(uintptr_t caller){return caller>=base+0x1e90000&&caller<base+0x1ea0000&&!(caller>=base+0x1e93400&&caller<base+0x1e93450);}
static UINT WINAPI scaleWindowDpiProbe(HWND h){if(!scaleSplashDepth&&h!=scaleSplashWindow&&scaleOverride>0&&scaleVirtualDpiCaller((uintptr_t)__builtin_return_address(0)))return (UINT)(scaleDialogRatio(h,scaleOverride,scaleCommittedTextPercent)*96.0f+0.5f);return scaleOriginalWindowDpi(h);}
static UINT WINAPI scaleSystemDpiProbe(void){if(!scaleSplashDepth&&scaleOverride>0&&scaleVirtualDpiCaller((uintptr_t)__builtin_return_address(0)))return (UINT)(scaleOverride*96.0f+0.5f);return scaleOriginalSystemDpi();}
static void scaleReport(void){
#ifdef UI_SCALE_DIAGNOSTICS
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*s=strrchr(path,'\\');if(!s)return;strcpy(s+1,"ui-scale-probe.txt");FILE*f=fopen(path,"w");if(!f)return;
 fprintf(f,"objects=%u override=%g\n",scaleSeen,scaleOverride);
 for(unsigned i=0;i<scaleSeen;i++){void*o=scaleObjects[i];HWND h=scaleHandles[i];if(!scaleObjectLive(i))continue;
  HWND top=GetAncestor(h,GA_ROOT);RECT r;GetClientRect(h,&r);fprintf(f,"object=%p hwnd=%p root=%p rootAwareness=%d vt=%llx supports=%d dpi=%u awareness=%d originalRatio=%g client=%ldx%ld\n",o,h,top,GetAwarenessFromDpiAwarenessContext(GetWindowDpiAwarenessContext(top)),(unsigned long long)(*(uintptr_t*)o-base),*((unsigned char*)o+0x59),GetDpiForWindow(h),GetAwarenessFromDpiAwarenessContext(GetWindowDpiAwarenessContext(h)),scaleOriginalRatio(o),r.right,r.bottom);
  DPI_AWARENESS_CONTEXT previous=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(top));RECT wr;GetWindowRect(top,&wr);MONITORINFO mi={.cbSize=sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(top,MONITOR_DEFAULTTONEAREST),&mi);fprintf(f,"style=%llx exstyle=%llx rect=%ld,%ld,%ld,%ld monitor=%ld,%ld,%ld,%ld\n",(unsigned long long)GetWindowLongPtrW(top,GWL_STYLE),(unsigned long long)GetWindowLongPtrW(top,GWL_EXSTYLE),wr.left,wr.top,wr.right,wr.bottom,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right,mi.rcMonitor.bottom);if(previous)SetThreadDpiAwarenessContext(previous);
 }fclose(f);
#endif
}
static float scaleRatioProbe(void*o){
 float natural=scaleOriginalRatio(o);
 if(scaleSplashDepth||scaleIsSplashObject(o))return natural;
 unsigned i,freeSlot=128;for(i=0;i<scaleSeen;i++){if(scaleObjects[i]==o)break;if(!scaleObjects[i]&&freeSlot==128)freeSlot=i;}
 if(i==scaleSeen){if(freeSlot<128)i=freeSlot;else if(scaleSeen<128)i=scaleSeen++;if(i<128)scaleObjects[i]=o;}
 if(i<scaleSeen)scaleHandles[i]=*(HWND*)((char*)o+0x18);
 return scaleDialogRatio(*(HWND*)((char*)o+0x18),scaleOverride>0?scaleOverride:natural,scaleCommittedTextPercent);
}
static float scaleGeometryRatioProbe(void*o,bool client){if(scaleSplashDepth||scaleIsSplashObject(o))return scaleOriginalGeometryRatio(o,client);return scaleDialogRatio(*(HWND*)((char*)o+0x18),scaleOverride>0?scaleOverride:scaleOriginalGeometryRatio(o,client),scaleCommittedTextPercent);}
static void scaleTextDialogCreateBounds(unsigned char*options,HWND reference){
 if(scaleCommittedTextPercent==100)return;
 // This creator receives a UTF-8 caption before a dialog HWND exists.
 unsigned flags;
 const char*title;
 memcpy(&flags,options,sizeof(flags));
 if(!(flags&1))return;
 memcpy(&title,options+0x20,sizeof(title));
 if(!title)return;
 unsigned kind=0;
 if(!strcmp(title,"Preferences"))kind=ScalePreferences;
 else if(!_stricmp(title,"Smartlist"))kind=ScaleSmartList;
 else if(!strcmp(title,"Track Collection Advanced Search")||
         !strcmp(title,"Beatport Advanced Search"))kind=ScaleAdvancedSearch;
 if(!kind)return;

 float natural=(reference?(float)scaleOriginalWindowDpi(reference):scaleOriginalSystemDpi())/96.0f;
 float baseRatio=scaleOverride>0?scaleOverride:natural;
 if(baseRatio<=0)return;
 float factor=scaleFitDialogRatio(reference,kind,baseRatio,scaleCommittedTextPercent)/baseRatio;
 if(fabsf(factor-1.0f)<0.001f)return;
 RECT bounds;
 memcpy(&bounds,options+0xc,sizeof(bounds));
 int width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;
 bounds.right=bounds.left+lroundf(width*factor);
 bounds.bottom=bounds.top+lroundf(height*factor);
#ifdef UI_SCALE_DIAGNOSTICS
 char path[2048];
 GetModuleFileNameA(module,path,sizeof(path));
 char*slash=strrchr(path,'\\');
 if(slash){
  strcpy(slash+1,"ui-scale-dialog-open.txt");
  FILE*log=fopen(path,"a");
  if(log){
   fprintf(log,"%s TextScale=%d client %dx%d -> %ldx%ld\n",title,
           scaleCommittedTextPercent,width,height,bounds.right-bounds.left,bounds.bottom-bounds.top);
   fclose(log);
  }
 }
#endif
 memcpy(options+0xc,&bounds,sizeof(bounds));
}
static uintptr_t scaleCreateProbe(void*o,void*cfg,int show,unsigned style,unsigned exstyle){
 if(scaleSplashDepth||scaleIsSplashObject(o)){
  scaleSplashDepth++;
  uintptr_t result=scaleOriginalCreate(o,cfg,show,style,exstyle);
  scaleSplashDepth--;
  return result;
 }
 unsigned char options[0x48];memcpy(options,cfg,sizeof(options));options[8]=1;options[10]=0;options[11]=0;
 scaleTextDialogCreateBounds(options,scaleSubclassWindow);
 uintptr_t result=scaleOriginalCreate(o,options,show,style,exstyle);scaleAttachMain(o);return result;
}
static uintptr_t scaleDialogCreateProbe(void*o,void*cfg){
 if(scaleSplashDepth||scaleIsSplashObject(o)){
  scaleSplashDepth++;
  uintptr_t result=scaleOriginalDialogCreate(o,cfg);
  scaleSplashDepth--;
  return result;
 }
 unsigned char options[0x48];memcpy(options,cfg,sizeof(options));options[8]=1;options[10]=0;options[11]=0;
 scaleTextDialogCreateBounds(options,scaleSubclassWindow);
 return scaleOriginalDialogCreate(o,options);
}
static void scaleResizeWindows(float previous,int previousText,bool textDialogsOnly){
 scaleBatchResize=true;
 unsigned count=scaleSeen;
 for(unsigned i=0;i<count;i++){
  if(!scaleObjectLive(i))continue;
  void*object=scaleObjects[i];HWND window=scaleHandles[i];
  if(object==scaleSplashObject)continue;
  if(textDialogsOnly&&!scaleDialogKind(window))continue;
  DPI_AWARENESS_CONTEXT context=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(window));
  float natural=(float)scaleOriginalWindowDpi(window)/96.0f;
  float oldRatio=scaleDialogRatio(window,previous>0?previous:natural,previousText);
  float ratio=scaleDialogRatio(window,scaleOverride>0?scaleOverride:natural,scaleCommittedTextPercent);
  HWND top=GetAncestor(window,GA_ROOT);
  RECT client,outer,topRect;
  if(!top||!GetClientRect(window,&client)||!GetWindowRect(window,&outer)||!GetWindowRect(top,&topRect)){
   if(context)SetThreadDpiAwarenessContext(context);
   continue;
  }
  if(fabsf(ratio-oldRatio)>0.001f){
   ((bool(*)(void*,int,void*,void*))(*(uintptr_t**)object)[0x1e8/8])(object,0xf424f,&ratio,0);
   if(top!=scaleSubclassWindow&&oldRatio>0){
    int childWidth=(int)(client.right*ratio/oldRatio+0.5f);
    int childHeight=(int)(client.bottom*ratio/oldRatio+0.5f);
    int width=topRect.right-topRect.left+childWidth-client.right;
    int height=topRect.bottom-topRect.top+childHeight-client.bottom;
    POINT childPos={outer.left,outer.top};
    if(window!=top)ScreenToClient(GetParent(window),&childPos);
    int x=(topRect.left+topRect.right-width)/2,y=(topRect.top+topRect.bottom-height)/2;
    MONITORINFO monitor={.cbSize=sizeof(monitor)};
    if(GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor)){
     if(x+width>monitor.rcWork.right)x=monitor.rcWork.right-width;
     if(y+height>monitor.rcWork.bottom)y=monitor.rcWork.bottom-height;
     if(x<monitor.rcWork.left)x=monitor.rcWork.left;
     if(y<monitor.rcWork.top)y=monitor.rcWork.top;
    }
    const UINT flags=SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOREDRAW;
    SetWindowPos(top,0,x,y,width,height,flags);
    if(window!=top)SetWindowPos(window,0,childPos.x,childPos.y,childWidth,childHeight,flags);
   }else{
    SendMessageW(window,WM_SIZE,SIZE_RESTORED,MAKELPARAM(client.right,client.bottom));
   }
  }
  RedrawWindow(top,0,0,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
  if(context)SetThreadDpiAwarenessContext(context);
 }
 scaleBatchResize=false;
}
static void scaleRedrawTextWindows(void){
 scaleTextRedrawPending=false;
 int previous=scaleCommittedTextPercent;
 scaleCommittedTextPercent=scaleMenuPercent;
 scaleResizeWindows(scaleOverride,previous,true);
 scaleRefreshQuickPlaylists();
 void*root=scalePreferencesRoot();
 if(root){
  int rect[4]={0,0,*(int*)((char*)root+0x30),*(int*)((char*)root+0x34)};
  ((void(*)(void*,int*))(*(uintptr_t**)root)[0xa0/8])(root,rect);
 }
}
static intptr_t scaleMessageProbe(void*o,unsigned msg,uintptr_t wp,intptr_t lp){
 if(msg==SCALE_PROBE_MESSAGE){
  if(wp&&(wp<100||wp>300))return 0;
  float previous=scaleOverride;
  scaleOverride=wp?(float)wp/100.0f:0;
  scaleResizeWindows(previous,scaleCommittedTextPercent,false);
  scaleFitFullscreenWindow();
  char number[16];snprintf(number,sizeof(number),"%u",(unsigned)wp);
  WritePrivateProfileStringA("Interface","Scale",number,scaleSettingsPath);
  WritePrivateProfileStringA("Interface","Custom",scaleCustomMode?"1":"0",scaleSettingsPath);
  scaleRefreshPreferences();
  scaleQueueFullscreenUpdate(scaleSubclassWindow);
  return 1;
 }
 if(msg==WM_DPICHANGED&&!scaleSplashDepth&&!scaleIsSplashObject(o)&&scaleOverride>0){unsigned dpi=(unsigned)(scaleDialogRatio(*(HWND*)((char*)o+0x18),scaleOverride,scaleCommittedTextPercent)*96+0.5f);wp=MAKELONG(dpi,dpi);}
 return scaleOriginalMessage(o,msg,wp,lp);
}
static intptr_t scaleMainMessageProbe(void*o,unsigned msg,uintptr_t wp,intptr_t lp){
 if(msg==SCALE_PROBE_MESSAGE)return scaleMessageProbe(o,msg,wp,lp);
 if(msg==WM_DPICHANGED&&scaleOverride>0){unsigned dpi=(unsigned)(scaleOverride*96+0.5f);wp=MAKELONG(dpi,dpi);}
 return scaleOriginalMainMessage(o,msg,wp,lp);
}
static LRESULT CALLBACK scaleWindowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==SCALE_PROBE_MESSAGE){return scaleMessageProbe(0,msg,wp,lp);}
 if(msg==SCALE_TEXT_REDRAW){scaleRedrawTextWindows();return 0;}
 if(msg==SCALE_FULLSCREEN_UPDATE){scaleFullscreenPending=false;scaleNotifyFullscreen(h,false);return 0;}
 if(msg==WM_NCDESTROY){
  scaleNotifyFullscreen(h,true);
  scaleFullscreenPending=scaleTextRedrawPending=false;
  scaleSubclassWindow=0;
  scaleUiThread=0;
 }
 LRESULT result=CallWindowProcW(scalePreviousProc,h,msg,wp,lp);
 if(msg==WM_WINDOWPOSCHANGED||msg==WM_STYLECHANGED||msg==WM_ACTIVATE||msg==WM_DISPLAYCHANGE||msg==WM_DPICHANGED)scaleQueueFullscreenUpdate(h);
 return result;
}
#include "scale_menu_font.inc"
static bool installScaleProbe(void){
 SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
#ifdef UI_SCALE_ISOLATED
 GetModuleFileNameA(module,scaleSettingsPath,sizeof(scaleSettingsPath));char*slash=strrchr(scaleSettingsPath,'\\');if(!slash)return false;strcpy(slash+1,"TraktorUiScaling.ini");
#else
 char folder[1800];DWORD n=GetEnvironmentVariableA("LOCALAPPDATA",folder,sizeof(folder));if(!n||n>=sizeof(folder))return false;
 snprintf(scaleSettingsPath,sizeof(scaleSettingsPath),"%s\\TraktorExtensions",folder);if(!CreateDirectoryA(scaleSettingsPath,0)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;strcat(scaleSettingsPath,"\\UiScaling.ini");
#endif
 int saved=GetPrivateProfileIntA("Interface","Scale",0,scaleSettingsPath);if(saved>=100&&saved<=300)scaleOverride=saved/100.0f;scaleCustomMode=GetPrivateProfileIntA("Interface","Custom",0,scaleSettingsPath)!=0;
 scaleOriginalRatio=hook(0x1e91c20,9,scaleRatioProbe);
 scaleOriginalAttach=hook(0x1e96370,10,scaleAttachProbe);
 scaleOriginalGeometryRatio=hook(0x1e90cc0,10,scaleGeometryRatioProbe);
 scaleOriginalCreate=hook(0x1e91280,8,scaleCreateProbe);
 scaleOriginalDialogCreate=hook(0x1e92be0,8,scaleDialogCreateProbe);
 scaleOriginalWindowDpi=vtableReplace(base+0x317a038,scaleWindowDpiProbe);
 scaleOriginalSystemDpi=vtableReplace(base+0x317a208,scaleSystemDpiProbe);
 scaleOriginalMessage=hook(0x1e996c0,9,scaleMessageProbe);
 scaleOriginalMainMessage=hook(0x1e9ae90,8,scaleMainMessageProbe);
 scaleOriginalStartupSplashEvent=vtableReplace(base+0x32075e0+3*8,scaleStartupSplashEvent);
 scaleOriginalAboutSplashEvent=vtableReplace(base+0x32077a8+3*8,scaleAboutSplashEvent);
 return scaleOriginalStartupSplashEvent&&scaleOriginalAboutSplashEvent&&scaleOriginalRatio&&scaleOriginalAttach&&scaleOriginalGeometryRatio&&scaleOriginalCreate&&scaleOriginalDialogCreate&&scaleOriginalMessage&&scaleOriginalMainMessage&&scaleOriginalWindowDpi&&scaleOriginalSystemDpi&&installScaleMenuFont()&&installScalePreferences();
}
#ifdef UI_SCALE_DIAGNOSTICS
__declspec(dllexport) DWORD WINAPI ScaleDiagnostics(void*unused){scaleReport();return 0;}
__declspec(dllexport) DWORD WINAPI ScaleSet(void*percent){
 unsigned n=(unsigned)(uintptr_t)percent;if(n&&(n<100||n>300))return 2;
 for(unsigned i=0;i<scaleSeen;i++){HWND h=scaleHandles[i];if(scaleObjectLive(i)&&!GetParent(h)){
  if(scaleSubclassWindow!=h){scalePreviousProc=(WNDPROC)SetWindowLongPtrW(h,GWLP_WNDPROC,(LONG_PTR)scaleWindowProc);if(!scalePreviousProc)return 5;scaleSubclassWindow=h;}
  return PostMessageW(h,SCALE_PROBE_MESSAGE,n,0)?0:3;}}
 return 4;
}
#endif
#include "scale_preferences.inc"

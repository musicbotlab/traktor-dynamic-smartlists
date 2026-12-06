#include "advanced_native_form.h"
#include "offline_locker_controls.h"
#include <stdlib.h>
#include <math.h>
static void*nativeDialogObject,*nativeFormObject;static bool advancedDialogOpen;
static void*nglControl(int id){if(!nativeFormObject)return 0;return ((void*(*)(void*,int))(base+0x1e0fea0))(nativeFormObject,id);}
static void nglText(int id,const char*text,bool edit){void*c=nglControl(id);if(!c)return;Str s=view(text);((void(*)(void*,Str*))(base+(edit?0x1e04e40:0x1e04d40)))(c,&s);}
static void nglEnable(int id,bool enabled){void*c=nglControl(id);if(c){*((unsigned char*)c+0x55e)=!enabled;*((unsigned char*)c+0x55f)=1;((void(*)(void*,bool))(*(uintptr_t**)c)[11])(c,enabled);}}
static void nglCheck(int id,bool checked){void*c=nglControl(id);if(c)((void(*)(void*,int))(base+0x1e02ea0))(c,checked?1:0);}
static void nglRead(int id,char*out,size_t n){void*c=nglControl(id);const Str*s=c?((const Str*(*)(void*))(base+0x1deaa10))(c):0;if(!s||s->len>=n){*out=0;return;}memcpy(out,chars(s),s->len);out[s->len]=0;size_t len=strlen(out);while(len&&((unsigned char)out[len-1]<=32))out[--len]=0;char*first=out;while(*first&&((unsigned char)*first<=32))first++;if(first!=out)memmove(out,first,strlen(first)+1);}
static void nglRepaintForm(void){
 if(!nativeFormObject)return;
 // Form::invalidate takes a rectangle, unlike Control::invalidate(bool).
 int rect[4]={0,0,620,406};((void(*)(void*,int*))(*(uintptr_t**)nativeFormObject)[0xa0/8])(nativeFormObject,rect);
}
static void nglRefreshMaster(int i){
 bool master=editing.useMaster[i],source=master&&(i==2||i==3);int y=48+i*40,rect[4]={100,y,450,y+32},sourceRect[4]={100,y+8,450,y+24};
 void*entry=nglControl(100+i),*menu=(i==2||i==3)?nglControl(500+i):0;
 // A popup may still be open when Master is toggled off. Close it before
 // hiding its button so no popup pixels survive the control transition.
 if(menu&&!source&&*((unsigned char*)menu+0x95))((void(*)(void*,bool))(base+0x1e0df80))((char*)menu+0x1e0,true);
 if(source&&menu){((void(*)(void*,int))(base+0x1e02ea0))(menu,editing.useCurrent[i]?1:0);Str caption=view(editing.useCurrent[i]?"Current":"Original");((void(*)(void*,Str*))(base+0x1e04dc0))(menu,&caption);}
 nglEnable(100+i,!master);nglVisibleRect(entry,!source,rect);nglVisibleRect(menu,source,sourceRect);
 if(advancedMasterField(i))nglCheck(200+i,master);
}
static void nglInitSource(int i,void*listener){
 void*c=nglControl(500+i);if(!c)return;void*menu=(char*)c+0x1e0;((void(*)(void*,int))(*(uintptr_t**)menu)[5])(menu,500+i);
 const char*names[]={"Original","Current"};for(int j=0;j<2;j++){int index=((int(*)(void*))(base+0x1e0d510))(menu);((bool(*)(void*,int,const char*,void*))(base+0x1e19420))(menu,index,names[j],0);}
 // Native ButtonMenu updates its caption after delivering a selection event.
 *((unsigned char*)c+0x3bc)=1;
 ((void(*)(void*,int))(base+0xb93220))(nativeFormObject,500+i);
 ((void(*)(void*,void*))(*(uintptr_t**)c)[0xe8/8])(c,listener);
}
static bool nglAppendControl(void*form,const unsigned char*bytes,size_t length){
 void*ioVt[16];
 for(int i=0;i<16;i++)ioVt[i]=formNop;
 ioVt[2]=formRead;
 FormInput io={.vt=ioVt,.status=1,.bytes=bytes,.len=length};
 struct{void*vt;FormInput*io;int little;}reader={0,&io,1};
 return ((bool(*)(void*,void*,bool))(base+0x1e172a0))(form,&reader,false);
}
static void nglLockerChoices(void*form,void*listener){
 if(!nglAppendControl(form,offlineLockerLabel,sizeof(offlineLockerLabel))||
    !nglAppendControl(form,offlineLockerMenu,sizeof(offlineLockerMenu)))return;
 void*control=nglControl(507);
 if(!control)return;
 void*menu=(char*)control+0x1e0;
 ((void(*)(void*,int))(*(uintptr_t**)menu)[5])(menu,507);
 for(int i=0;i<2;i++){
  int index=((int(*)(void*))(base+0x1e0d510))(menu);
  ((bool(*)(void*,int,const char*,void*))(base+0x1e19420))(menu,index,lockerChoices[i],0);
 }
 *((unsigned char*)control+0x3bc)=1;
 ((void(*)(void*,int))(base+0xb93220))(form,507);
 ((void(*)(void*,void*))(*(uintptr_t**)control)[0xe8/8])(control,listener);
}
static void nglRefreshOfflineLocker(void){
 // Use the same positions and height as the other label and dropdown rows.
 int y=48+7*40;
 int caption[4]={20,y+6,95,y+26},dropdown[4]={100,y+8,450,y+24};
 int status[4]={20,dialogScope?336:355,600,dialogScope?360:371};
 nglVisibleRect(nglControl(407),!dialogScope,caption);
 void*menu=nglControl(507);
 nglVisibleRect(menu,!dialogScope,dropdown);
 controlRect(nglControl(300),status);
 if(menu&&!dialogScope){
  int selected=editing.offlineLocker-1;
  ((void(*)(void*,int))(base+0x1e02ea0))(menu,selected);
  Str text=view(selected<0?"":lockerChoices[selected]);
  ((void(*)(void*,Str*))(base+0x1e04dc0))(menu,&text);
 }
}
static bool nativeAccept(void){
 AdvancedFilters next=editing;int count=0;
 if(!dialogScope&&next.offlineLocker)count++;
 for(int i=0;i<7;i++){if(next.useMaster[i]){next.value[i][0]=0;count++;}else{nglRead(100+i,next.value[i],513);if(*next.value[i])count++;}}
 if(!next.useMaster[2]&&*next.value[2]){char*end;float bpm=strtof(next.value[2],&end);if(*end||!isfinite(bpm)||bpm<=0||bpm>999){nglText(300,"Enter a single BPM, for example 174 or 128.4.",false);return false;}}
 if(!next.useMaster[3]&&*next.value[3]){int k=-1;for(int i=0;i<24;i++){char code[12];snprintf(code,sizeof(code),"%d%c",wheel[i],i<12?'d':'m');if(!_stricmp(next.value[3],keyNames[i])||!_stricmp(next.value[3],code)){k=i;break;}}if(k<0){nglText(300,"Enter a Traktor key such as 1m, or a key name such as A Minor.",false);return false;}strcpy(next.value[3],keyNames[k]);}
 AdvancedFilters resolved=next;if(!resolveMaster(&resolved)){nglText(300,"A selected master field is unavailable. Load a track and select its deck as master.",false);return false;}
 strcpy(next.summary,count?"Advanced: ":"");const char*names[]={"Artist","Title","BPM","Key","Mix","Genre","Label"};for(int i=0;i<7;i++)if(next.useMaster[i]||next.value[i][0]){size_t n=strlen(next.summary);snprintf(next.summary+n,sizeof(next.summary)-n,"%s%s %s",n>10?", ":"",names[i],next.useMaster[i]?((i==2||i==3)?(next.useCurrent[i]?"Master (Current)":"Master (Original)"):"Master"):next.value[i]);}
 if(!dialogScope&&next.offlineLocker){
  size_t n=strlen(next.summary);
  snprintf(next.summary+n,sizeof(next.summary)-n,"%sLocker %s",n>10?", ":"",lockerChoices[next.offlineLocker-1]);
 }
 EnterCriticalSection(&filtersLock);next.revision=filters.revision+1;filters=next;LeaveCriticalSection(&filtersLock);editing=next;saveAdvancedState(&next);
 ((bool(*)(void*))(base+0xadeb70))(nativeDialogObject);return true;
}
static bool nativeDialogAccept(void*self){return nativeAccept();}
static unsigned char nativeControlEvent(void*self,int id,int kind,void*value){
 if(kind!=0x186a1)return 0;
 if(id>=200&&id<207){int i=id-200;if(!advancedMasterField(i))return 0;editing.useMaster[i]=!editing.useMaster[i];if(editing.useMaster[i])editing.useCurrent[i]=false;nglText(100+i,"",true);nglRefreshMaster(i);nglRepaintForm();return 1;}
 if((id==502||id==503)&&value){int i=id-500;if(!editing.useMaster[i])return 0;int selected=integer((uintptr_t)value+0x10);if(selected<0||selected>1)return 0;editing.useCurrent[i]=selected==1;return 1;}
 if(id==507&&value&&!dialogScope){
  unsigned choice=(unsigned)integer((uintptr_t)value+0x10);
  if(choice<2)editing.offlineLocker=choice+1;
  return 1;
 }
 if(id==12){editing.offlineLocker=0;nglRefreshOfflineLocker();}
 if(id==10){nativeAccept();return 1;}
 if(id==11){((bool(*)(void*))(base+0xadad50))(nativeDialogObject);return 1;}
 if(id==12){for(int i=0;i<7;i++){editing.useMaster[i]=editing.useCurrent[i]=false;nglText(100+i,"",true);nglRefreshMaster(i);}nglText(300,"",false);nglRepaintForm();return 1;}
 return 0;
}
static void showAdvanced(void*browser){
 if(advancedDialogOpen)return;dialogScope=streamingFields(browser)?1:0;loadAdvancedState();
 unsigned char*object=nativeDialogObject;void*form=nativeFormObject;char line[160];
 if(!object){object=calloc(1,0x800);if(!object)return;
 ((void*(*)(void*))(base+0xacdcc0))(object);
 static uintptr_t dialogVt[12];memcpy(dialogVt,(*(uintptr_t**)object)-1,sizeof(dialogVt));dialogVt[10]=(uintptr_t)nativeDialogAccept;*(uintptr_t**)object=dialogVt+1;*(unsigned short*)(object+0x370)=0x101;form=object+0x380;((void*(*)(void*))(base+0x1e0bfc0))(form);
 *(void**)((char*)form+0x78)=*(void**)(object+0x48);
 void*ioVt[16];for(int i=0;i<16;i++)ioVt[i]=formNop;ioVt[2]=formRead;FormInput io={.vt=ioVt,.status=1,.bytes=nativeFormData,.len=sizeof(nativeFormData)};
 struct{void*vt;FormInput*io;int little;} reader={0,&io,1};
 bool loaded=((bool(*)(void*,void*))(base+0x1e16ba0))(form,&reader);snprintf(line,sizeof(line),"NATIVE FORM load=%d bytes=%llu/%llu status=%d",loaded,(unsigned long long)io.pos,(unsigned long long)io.len,io.status);logline(line);
 if(!loaded){logline("NATIVE FORM refused; no search submitted");return;}
 *(int*)((char*)form+0xc)=0x1466;
 ((void(*)(void*))(base+0x1e11540))(form);
 nativeDialogObject=object;nativeFormObject=form;
 static void*listenerVt[]={nativeControlEvent};static struct{void**vt;} listener={listenerVt};
 int ids[]={10,11,12,200,202,203,205,206};for(int i=0;i<8;i++){void*c=nglControl(ids[i]);if(c)((void(*)(void*,void*))(*(uintptr_t**)c)[0xe8/8])(c,&listener);}
 nglInitSource(2,&listener);nglInitSource(3,&listener);
 nglLockerChoices(form,&listener);
 void*window=*(void**)(object+0x40);((void(*)(void*,void*,bool))(*(uintptr_t**)window)[4])(window,form,true);
 }
 EnterCriticalSection(&filtersLock);editing=filters;LeaveCriticalSection(&filtersLock);
 for(int i=0;i<7;i++){void*c=nglControl(100+i);if(c)*((unsigned char*)c+0x55e)=0;nglText(100+i,editing.useMaster[i]?"":editing.value[i],true);nglRefreshMaster(i);}
 nglText(300,"",false);
 nglRefreshOfflineLocker();
 Str options=view(dialogScope?"Beatport Advanced Search":"Track Collection Advanced Search");unsigned char dialogOptions[40]={0};memcpy(dialogOptions,&options,32);*(int*)(dialogOptions+32)=4;
 unsigned before=filters.revision;advancedDialogOpen=true;((bool(*)(void*,void*))(base+0xad5960))(object,dialogOptions);advancedDialogOpen=false;
 if(filters.revision!=before){char marker[80];snprintf(marker,sizeof(marker),"tdynadvanced%d_%u",dialogScope,filters.revision);bool empty=!filters.summary[0];Str s=view(empty?"":marker);bool ok=((bool(*)(void*,Str*,int,bool))(base+0xa6de80))(browser,&s,18,true);if(ok){Str summary=view(filters.summary);((void(*)(void*,Str*))(base+0xa66970))(browser,&summary);}snprintf(line,sizeof(line),empty?"ADVANCED CLEARED rev=%u native_result=%d; no catalogue request":"ADVANCED SUBMITTED rev=%u native_result=%d",filters.revision,ok);logline(line);}
 else logline("ADVANCED CANCELLED; no request submitted");
 // Reuse the native form and its persistent listener on subsequent opens.
}


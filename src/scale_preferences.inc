#include "scale_preferences_control.h"
static bool(*scaleOriginalPreferencesInit)(void*);
static void*(*scaleOriginalPreferencesDestroy)(void*,unsigned);
static void*scalePreferencesForm;
// Preference pages are held by a panel in the category stack. Walk those
// two known owner interfaces to find the form that also owns the sidebar.
static void*scalePreferencesRoot(void){
 void*form=scalePreferencesForm;
 for(unsigned depth=0;form&&depth<4;depth++){
  void*owner=*(void**)((char*)form+0x80);
  if(!owner)return 0;
  uintptr_t type=*(uintptr_t*)owner-base;
  if(type==0x31f6e60)return form;
  if(type!=0x3201988&&type!=0x3201c50)return 0;
  form=*(void**)((char*)owner-0xc8+0xa8);
 }
 return 0;
}
static int scalePreferencesY;
static const int scaleChoices[]={0,100,125,150,175,200,225,250,275,300,-1};
static const char*scaleChoiceNames[]={"Follow Windows","100%","125%","150%","175%","200%","225%","250%","275%","300%","Custom"};
static void*scalePreferenceControl(int id){return scalePreferencesForm?((void*(*)(void*,int))(base+0x1e0fea0))(scalePreferencesForm,id):0;}
static void scalePreferenceText(int id,const char*text,bool edit){void*c=scalePreferenceControl(id);if(c){Str s=view(text);((void(*)(void*,Str*))(base+(edit?0x1e04e40:0x1e04d40)))(c,&s);}}
static void scaleRefreshPreferences(void){
 if(!scalePreferencesForm)return;void*menu=scalePreferenceControl(0x5a05);if(!menu)return;
 int current=(int)(scaleOverride*100+0.5f),index=scaleCustomMode?10:0;
 if(!scaleCustomMode){for(int i=1;i<10;i++)if(current==scaleChoices[i])index=i;if(current&&index==0)index=10;}
 ((void(*)(void*,int))(base+0x1e02ea0))(menu,index);Str caption=view(scaleChoiceNames[index]);((void(*)(void*,Str*))(base+0x1e04dc0))(menu,&caption);
 int y=scalePreferencesY,r[4]={132,y,scaleCustomMode?250:351,y+16};controlRect(menu,r);
 int input[4]={258,y-8,343,y+24},apply[4]={364,y,443,y+16},percent[4]={346,y,360,y+16};
 nglVisibleRect(scalePreferenceControl(0x5a06),scaleCustomMode,input);nglVisibleRect(scalePreferenceControl(0x5a07),scaleCustomMode,apply);nglVisibleRect(scalePreferenceControl(0x5a08),scaleCustomMode,percent);
 char number[16];snprintf(number,sizeof(number),"%d",current?current:(int)(GetDpiForWindow(scaleSubclassWindow)*100/96));scalePreferenceText(0x5a06,number,true);
 char textPercent[16];snprintf(textPercent,sizeof(textPercent),"%d%%",scaleMenuPercent);scalePreferenceText(0x5a0b,textPercent,false);
 int rect[4]={0,0,*(int*)((char*)scalePreferencesForm+0x30),*(int*)((char*)scalePreferencesForm+0x34)};((void(*)(void*,int*))(*(uintptr_t**)scalePreferencesForm)[0xa0/8])(scalePreferencesForm,rect);
}
static void scaleUpdateTextPercent(float ratio){
 if(!isfinite(ratio))return;
 ratio=fmaxf(0.0f,fminf(1.0f,ratio));
 int chosen=50+5*(int)(50*ratio+0.5f);
 if(chosen==scaleMenuPercent)return;
 scaleMenuPercent=chosen;
 char caption[16];snprintf(caption,sizeof(caption),"%d%%",chosen);
 scalePreferenceText(0x5a0b,caption,false);
}
static void scaleCommitTextPercent(void){
 if(scaleMenuPercent==scaleCommittedTextPercent)return;
 char number[16];snprintf(number,sizeof(number),"%d",scaleMenuPercent);
 WritePrivateProfileStringA("Interface","TextScale",number,scaleSettingsPath);
 scaleInvalidateText();
}
static unsigned char(*scaleOriginalSliderEvent)(void*,int,void*,void*);
static void(*scaleOriginalSliderPaintA)(void*,void*);
static void(*scaleOriginalSliderPaintB)(void*,void*);
static void*scaleTextSlider;
static bool scaleSliderDragging;
static void scalePaintSlider(void*slider,void*graphics){
 int*r=(int*)((char*)slider+0x48);
 int left=r[0],top=r[1],width=r[2]-left,height=r[3]-top;
 int travel=width-12;
 if(travel<1||height<8)return;
 int thumbX=left+6+(int)(travel*(scaleMenuPercent-50)/250.0f+0.5f);
 int thumbHeight=height-4;
 void(*fill)(void*,int,int,int,int,unsigned)=(void*)(base+0x1eda550);
 fill(graphics,left,top,width,height,0xff151515);
 fill(graphics,thumbX-2,top+2,4,thumbHeight,0xffd1d1d1);
 fill(graphics,thumbX-3,top+3,6,thumbHeight-2,0xffd1d1d1);
}
static void scaleSliderPaintA(void*slider,void*graphics){if(slider==scaleTextSlider)scalePaintSlider(slider,graphics);else scaleOriginalSliderPaintA(slider,graphics);}
static void scaleSliderPaintB(void*slider,void*graphics){if(slider==scaleTextSlider)scalePaintSlider(slider,graphics);else scaleOriginalSliderPaintB(slider,graphics);}
static unsigned char scaleSliderEvent(void*slider,int kind,void*event,void*extra){
 if(slider==scaleTextSlider&&event&&kind>=1000&&kind<=1003){
#ifdef UI_SCALE_DIAGNOSTICS
  char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);strcpy(strrchr(path,'\\')+1,"ui-scale-slider.txt");FILE*f=fopen(path,"a");if(f){int*r=(int*)((char*)slider+0x48);fprintf(f,"kind=%d xy=%d,%d rect=%d,%d,%d,%d\n",kind,((int*)event)[0],((int*)event)[1],r[0],r[1],r[2],r[3]);fclose(f);}
#endif
  int x=((int*)event)[0],*r=(int*)((char*)slider+0x48);
  bool pressed=(GetKeyState(VK_LBUTTON)&0x8000)!=0;
  if(kind==1000)scaleSliderDragging=pressed;
  if(kind==1000||(kind==1002&&scaleSliderDragging&&pressed)){
   float ratio=(float)(x-r[0]-6)/(r[2]-r[0]-12);
   if(ratio<0)ratio=0;if(ratio>1)ratio=1;
   scaleUpdateTextPercent(ratio);((void(*)(void*,bool))(*(uintptr_t**)slider)[0xa0/8])(slider,false);
  }
  if(!pressed&&kind==1000){scaleSliderDragging=false;scaleCommitTextPercent();}
  return 1;
 }
 return scaleOriginalSliderEvent(slider,kind,event,extra);
}
static unsigned char scalePreferencesEvent(void*self,int id,int kind,void*value){
 if(kind!=0x186a1)return 0;
 if(id==0x5a05&&value){int index=integer((uintptr_t)value+0x10);if(index<0||index>=11)return 0;
  scaleCustomMode=index==10;if(scaleCustomMode){WritePrivateProfileStringA("Interface","Custom","1",scaleSettingsPath);scaleRefreshPreferences();}else PostMessageW(scaleSubclassWindow,SCALE_PROBE_MESSAGE,scaleChoices[index],0);return 1;
 }
 if(id==0x5a07){void*c=scalePreferenceControl(0x5a06);const Str*s=c?((const Str*(*)(void*))(base+0x1deaa10))(c):0;char text[32]={0};
  if(s&&s->len<sizeof(text)){memcpy(text,chars(s),s->len);char*end;long percent=strtol(text,&end,10);while(*end==' ')end++;if(end!=text&&!*end&&percent>=100&&percent<=300){scaleCustomMode=true;PostMessageW(scaleSubclassWindow,SCALE_PROBE_MESSAGE,percent,0);return 1;}}
  scaleRefreshPreferences();return 1;
 }return 0;
}
static bool scaleAppendPreference(void*form,const unsigned char*data,size_t length){
 void*ioVt[16];for(int i=0;i<16;i++)ioVt[i]=formNop;ioVt[2]=formRead;FormInput io={.vt=ioVt,.status=1,.bytes=data,.len=length};struct{void*vt;FormInput*io;int little;}reader={0,&io,1};return ((bool(*)(void*,void*,bool))(base+0x1e172a0))(form,&reader,false);
}
static bool scalePreferencesInit(void*form){
 bool ok=scaleOriginalPreferencesInit(form);if(!ok)return false;scalePreferencesForm=form;
#ifdef UI_SCALE_DIAGNOSTICS
 char path[2048];GetModuleFileNameA(module,path,sizeof(path));char*s=strrchr(path,'\\');strcpy(s+1,"ui-scale-preferences.txt");FILE*f=fopen(path,"w");
 if(f){fprintf(f,"form=%p size=%d,%d\n",form,*(int*)((char*)form+0x30),*(int*)((char*)form+0x34));
 for(int id=1;id<5000;id++){void*c=((void*(*)(void*,int))(base+0x1e0fea0))(form,id);if(c){int*r=(int*)((char*)c+0x48);fprintf(f,"id=%d ptr=%p vt=%llx rect=%d,%d,%d,%d\n",id,c,(unsigned long long)(*(uintptr_t*)c-base),r[0],r[1],r[2],r[3]);}}fclose(f);}
#endif
 if(scalePreferenceControl(0x5a05)){scaleRefreshPreferences();return ok;}
 void*startup=scalePreferenceControl(4);if(!startup)return ok;scalePreferencesY=((int*)((char*)startup+0x48))[3]+5;
 for(int id=1;id<5000;id++){void*c=scalePreferenceControl(id);if(c){int r[4];memcpy(r,(char*)c+0x48,16);if(r[1]>=scalePreferencesY){r[1]+=60;r[3]+=60;controlRect(c,r);}}}
 int height=*(int*)((char*)form+0x34);*(int*)((char*)form+0x34)=height+60;for(int offset=0x3c;offset<=0x44;offset+=8)if(*(int*)((char*)form+offset)==height)*(int*)((char*)form+offset)=height+60;
 if(!scaleAppendPreference(form,scalePreferencesLabelData,sizeof(scalePreferencesLabelData))||!scaleAppendPreference(form,scalePreferencesMenuData,sizeof(scalePreferencesMenuData))||!scaleAppendPreference(form,scalePreferencesCustomData,sizeof(scalePreferencesCustomData))||!scaleAppendPreference(form,scalePreferencesApplyData,sizeof(scalePreferencesApplyData))||!scaleAppendPreference(form,scalePreferencesPercentData,sizeof(scalePreferencesPercentData)))return ok;
 if(!scaleAppendPreference(form,scalePreferencesMenuTextLabelData,sizeof(scalePreferencesMenuTextLabelData))||!scaleAppendPreference(form,scalePreferencesTextSliderData,sizeof(scalePreferencesTextSliderData))||!scaleAppendPreference(form,scalePreferencesTextPercentData,sizeof(scalePreferencesTextPercentData)))return ok;
 int textLabel[4]={0,scalePreferencesY+32,126,scalePreferencesY+48};
 int sliderRect[4]={132,scalePreferencesY+32,351,scalePreferencesY+48};
 int textPercent[4]={353,scalePreferencesY+32,418,scalePreferencesY+48};
 void*slider=scalePreferenceControl(0x5a0a);
 int label[4]={0,scalePreferencesY,126,scalePreferencesY+16};
 void*scaleLabel=scalePreferenceControl(0x5a04),*fontLabel=scalePreferenceControl(0x5a09);
 if(!slider||!scaleLabel||!fontLabel)return ok;
 scaleTextSlider=slider;
 controlRect(scaleLabel,label);controlRect(fontLabel,textLabel);controlRect(slider,sliderRect);controlRect(scalePreferenceControl(0x5a0b),textPercent);
 static void*listenerVt[]={scalePreferencesEvent};static struct{void**vt;}listener={listenerVt};int ids[]={0x5a05,0x5a07};for(int i=0;i<2;i++){void*c=scalePreferenceControl(ids[i]);if(c)((void(*)(void*,void*))(*(uintptr_t**)c)[0xe8/8])(c,&listener);}
 void*c=scalePreferenceControl(0x5a05),*menu=(char*)c+0x1e0;((void(*)(void*,int))(*(uintptr_t**)menu)[5])(menu,0x5a05);
 for(int i=0;i<11;i++){int index=((int(*)(void*))(base+0x1e0d510))(menu);((bool(*)(void*,int,const char*,void*))(base+0x1e19420))(menu,index,scaleChoiceNames[i],0);}*((unsigned char*)c+0x3bc)=1;((void(*)(void*,int))(base+0xb93220))(form,0x5a05);
 scaleRefreshPreferences();return ok;
}
static bool(*scaleOriginalBrowserPreferencesInit)(void*);
static const char*const scaleFavoritesGridNames[]={"6 Ã— 2","5 Ã— 2"};

static void scaleSetFavoritesGridCaption(void*control,int index){
 ((void(*)(void*,int))(base+0x1e02ea0))(control,index);
 Str caption=view(scaleFavoritesGrids[index].name);
 ((void(*)(void*,Str*))(base+0x1e04dc0))(control,&caption);
}

static unsigned char scaleFavoritesGridEvent(void*self,int id,int kind,void*value){
 if(id!=0x5a0c||kind!=0x186a1||!value)return 0;
 unsigned index=(unsigned)integer((uintptr_t)value+0x10);
 if(index>=scaleFavoritesGridCount)return 0;
 if(index!=scaleFavoritesGrid){
  scaleFavoritesGrid=index;
  char columns[]={ '0'+scaleFavoritesGrids[index].columns,0 };
  char rows[]={ '0'+scaleFavoritesGrids[index].rows,0 };
  WritePrivateProfileStringA("Interface","FavoritesColumns",columns,scaleSettingsPath);
  WritePrivateProfileStringA("Interface","FavoritesRows",rows,scaleSettingsPath);
  scaleRefreshQuickPlaylists();
 }
 return 1;
}

static bool scaleBrowserPreferencesInit(void*form){
 if(!scaleOriginalBrowserPreferencesInit(form))return false;
 void*(*get)(void*,int)=(void*)(base+0x1e0fea0);
 if(get(form,0x5a0c)||!get(form,47))return true;
 if(!scaleAppendPreference(form,scalePreferencesFavoritesGridData,sizeof(scalePreferencesFavoritesGridData)))return true;
 void*control=get(form,0x5a0c);
 if(!control)return true;
 static void*listenerVt[]={scaleFavoritesGridEvent};
 static struct{void**vt;}listener={listenerVt};
 ((void(*)(void*,void*))(*(uintptr_t**)control)[0xe8/8])(control,&listener);
 void*menu=(char*)control+0x1e0;
 ((void(*)(void*,int))(*(uintptr_t**)menu)[5])(menu,0x5a0c);
 for(unsigned i=0;i<scaleFavoritesGridCount;i++){
  int index=((int(*)(void*))(base+0x1e0d510))(menu);
  ((bool(*)(void*,int,const char*,void*))(base+0x1e19420))(menu,index,scaleFavoritesGrids[i].name,0);
 }
 *((unsigned char*)control+0x3bc)=1;
 ((void(*)(void*,int))(base+0xb93220))(form,0x5a0c);
 scaleSetFavoritesGridCaption(control,scaleFavoritesGrid);
 return true;
}

static void*scalePreferencesDestroy(void*form,unsigned flags){if(scalePreferencesForm==form){scalePreferencesForm=0;scaleTextSlider=0;scaleSliderDragging=false;}return scaleOriginalPreferencesDestroy(form,flags);}
static bool installScalePreferences(void){scaleOriginalBrowserPreferencesInit=vtableReplace(base+0x32123e8+5*8,scaleBrowserPreferencesInit);scaleOriginalPreferencesInit=vtableReplace(base+0x3213a00+5*8,scalePreferencesInit);scaleOriginalPreferencesDestroy=vtableReplace(base+0x3213a00,scalePreferencesDestroy);scaleOriginalSliderEvent=hook(0xab9460,10,scaleSliderEvent);scaleOriginalSliderPaintA=vtableReplace(base+0x3201db8+26*8,scaleSliderPaintA);scaleOriginalSliderPaintB=vtableReplace(base+0x3201ef8+26*8,scaleSliderPaintB);return scaleOriginalBrowserPreferencesInit&&scaleOriginalPreferencesInit&&scaleOriginalPreferencesDestroy&&scaleOriginalSliderEvent&&scaleOriginalSliderPaintA&&scaleOriginalSliderPaintB;}

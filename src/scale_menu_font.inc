// Use independently owned fonts for the targeted menu and settings surfaces.
static int(*scaleOriginalMenuHeight)(void*);
static int(*scaleOriginalMenuWidth)(void*,const char*,int);
static uintptr_t(*scaleOriginalMenuDraw)(void*,void*,int,int,int,int,const char*);
static uintptr_t(*scaleOriginalMenuHighlight)(void*,void*,int,int,int,int,const char*);
static void(*scaleOriginalControlPaint)(void*,void*,void*);
static unsigned scaleMenuPaintDepth;
static unsigned scaleLabelAlignment;
static void(*scaleOriginalLabelPaint)(void*,void*);
static int scaleTextHeightLimit;
static bool scaleMenuBuilding;
static unsigned scalePreferencesPaintDepth;
static unsigned scalePopupDialogKind;
static void(*scaleOriginalMenuPaint)(void*,void*);
static void*(*scaleOriginalFormFont)(void*);
#define SCALE_FONT_CACHE_SIZE 128
static struct {void*font;void*context;void*resources;int points;int ids[2];}scaleMenuFonts[SCALE_FONT_CACHE_SIZE];
static void*scaleMenuFont(void*source,uintptr_t caller){
 if(GetCurrentThreadId()!=scaleUiThread)return source;
 caller-=base;
 bool menuCaller=(caller>=0x1e0eb80&&caller<0x1e10790)||(caller>=0xaad3e0&&caller<0xaad500);
 bool popup=scaleMenuPaintDepth||menuCaller;
 if(!source||scaleMenuBuilding||(!scaleTextDepth&&!popup))return source;
 for(unsigned i=0;i<SCALE_FONT_CACHE_SIZE;i++)if(scaleMenuFonts[i].font==source)return source;
 int type=*(int*)((char*)source+8);
 int points=*(int*)((char*)source+0x5c);
 int percent=scaleCommittedTextPercent;
 // Menu measurement and pointer hit testing run outside the paint scope.
 // All three paths need the ratio chosen when the popup was opened.
 if(popup&&(scalePopupDialogKind==ScaleSmartList||scalePopupDialogKind==ScaleAdvancedSearch))percent=100;
 else if(percent>100&&(popup?scalePopupDialogKind==ScalePreferences:scalePreferencesPaintDepth!=0))percent=100;
 if(percent==100||type!=2||points<1||points>100)return source;
 int desired=(points*percent+50)/100;
 if(desired<1)desired=1;
 if(desired>96)desired=96;
 if(!popup&&scaleTextHeightLimit>0){
  int height=scaleOriginalMenuHeight(source);
  if(height>0){int fit=points*(scaleTextHeightLimit+3)/height;if(fit<points)fit=points;if(desired>fit)desired=fit;}
 }
 if(desired==points)return source;
 void*context=*(void**)((char*)source+0x10),*resources=*(void**)((char*)source+0x18);
 if(!context||!resources)return source;
 unsigned slot=SCALE_FONT_CACHE_SIZE;
 for(unsigned i=0;i<SCALE_FONT_CACHE_SIZE;i++){
  if(!scaleMenuFonts[i].font){if(slot==SCALE_FONT_CACHE_SIZE)slot=i;continue;}
  if(scaleMenuFonts[i].points==desired&&scaleMenuFonts[i].context==context&&scaleMenuFonts[i].resources==resources&&!memcmp(scaleMenuFonts[i].ids,(char*)source+0x54,8)){slot=i;break;}
 }
 if(slot==SCALE_FONT_CACHE_SIZE)return source;
 void*font=scaleMenuFonts[slot].font;
 if(!font){
  font=((void*(*)(void))(base+0x1e1c620))();if(!font)return source;
  scaleMenuFonts[slot].font=font;
  *(int*)((char*)font+8)=2;memcpy((char*)font+0x54,(char*)source+0x54,0x28);*(int*)((char*)font+0x5c)=desired;
  scaleMenuBuilding=true;((void(*)(void*,void*,void*))(base+0x1e1f3b0))(font,context,resources);scaleMenuBuilding=false;
  scaleMenuFonts[slot].points=desired;scaleMenuFonts[slot].context=context;scaleMenuFonts[slot].resources=resources;memcpy(scaleMenuFonts[slot].ids,(char*)source+0x54,8);
 }
 memcpy((char*)font+0x60,(char*)source+0x60,0x1c);
 return *(void**)((char*)font+0x98)?font:source;
}
static void scalePopupWillShow(void){
 HWND window=GetFocus();
 if(!window)window=GetForegroundWindow();
 scalePopupDialogKind=scalePreferencesPaintDepth?ScalePreferences:scaleDialogKind(window);
}
static int scaleMenuHeight(void*font){return scaleOriginalMenuHeight(scaleMenuFont(font,(uintptr_t)__builtin_return_address(0)));}
static int scaleMenuWidth(void*font,const char*text,int length){return scaleOriginalMenuWidth(scaleMenuFont(font,(uintptr_t)__builtin_return_address(0)),text,length);}
static void scaleMenuPaint(void*menu,void*graphics){
 int previousLimit=scaleTextHeightLimit;scaleTextHeightLimit=0;
 scaleMenuPaintDepth++;scaleOriginalMenuPaint(menu,graphics);scaleMenuPaintDepth--;
 scaleTextHeightLimit=previousLimit;
}
static void(*scaleOriginalFormPaint)(void*,void*,void*,unsigned);
static bool scaleTextForm(void*form){return (uintptr_t)form>0xffff&&*(uintptr_t*)form==base+0x31fd828;}
static const struct { int columns, rows; const char*name; } scaleFavoritesGrids[]={
 {6,2,"6 Ã— 2"}, {5,2,"5 Ã— 2"}, {4,2,"4 Ã— 2"}, {4,3,"4 Ã— 3"}
};
enum { scaleFavoritesGridCount=sizeof(scaleFavoritesGrids)/sizeof(scaleFavoritesGrids[0]) };
static unsigned scaleFavoritesGrid;
static void(*scaleOriginalFavoritesLayout)(void*);
static void(*scaleOriginalBrowserLayout)(void*,int);
static void*scaleFavoritesPanel;
static int scaleFavoritesBaseHeight;
static bool scaleLayingOutBrowser;

static void scaleFavoritesLayout(void*form){
 scaleOriginalFavoritesLayout(form);
 if(!scaleFavoritesGrid)return;

 // Keep the first two rows in their existing column order. In the 4 Ã— 3
 // layout, the two displaced columns move into the third row.
 static const unsigned tables[]={0x31fc330,0x31fc360,0x31fc390};
 void*(*get)(void*,int)=(void*)(base+0x1e0fea0);
 int columns=scaleFavoritesGrids[scaleFavoritesGrid].columns;
 int rows=scaleFavoritesGrids[scaleFavoritesGrid].rows;
 int width=*(int*)((char*)form+0x30);
 int height=*(int*)((char*)form+0x34);
 for(int slot=0;slot<12;slot++){
  int column=slot/2,row=slot%2;
  if(rows==3&&column>=columns){
   column=slot-2*columns;
   row=2;
  }
  int left=width*column/columns,right=width*(column+1)/columns;
  int top=height*row/rows,bottom=height*(row+1)/rows;
  for(int group=0;group<3;group++){
   const int*ids=(const int*)(base+tables[group]);
   void*control=get(form,ids[slot]);
   if(!control)continue;
   int rect[4]={left,top,right,bottom};
   if(group==1){
    const int*nativeRect=(const int*)((char*)control+0x48);
    rect[0]+=4;
    rect[1]+=3;
    rect[2]=rect[0]+nativeRect[2]-nativeRect[0];
    rect[3]+=3;
   }
   controlRect(control,rect);
  }
 }
}

static void scaleBrowserLayout(void*browser,int height){
 if(scaleLayingOutBrowser)return;
 scaleLayingOutBrowser=true;

 // The Favorites panel lives in the track-list column. The navigation
 // column has its own panel with the same resource ID.
 void*panel=*(void**)((char*)browser+0x598);
 if(panel){
  int rect[4];
  memcpy(rect,(char*)panel+0x48,sizeof(rect));
  if(panel!=scaleFavoritesPanel){
   scaleFavoritesPanel=panel;
   scaleFavoritesBaseHeight=rect[3]-rect[1];
  }
  if(scaleFavoritesBaseHeight>0&&height>0){
   int rows=scaleFavoritesGrids[scaleFavoritesGrid].rows;
   int scaled=(scaleFavoritesBaseHeight*scaleCommittedTextPercent+100)/200*rows;
   int available=(height-rect[1]-70)/rows*rows;
   if(scaled>available)scaled=available;
   int minimum=(scaleFavoritesBaseHeight+2)/4*rows;
   if(scaled<minimum)scaled=minimum;
   if(rect[3]!=rect[1]+scaled){
    rect[3]=rect[1]+scaled;
    controlRect(panel,rect);
   }
  }
 }
 scaleOriginalBrowserLayout(browser,height);
 scaleLayingOutBrowser=false;
}
static void scaleRefreshQuickPlaylists(void){
 if(!scaleQuickPlaylistsForm)return;
 void*form=scaleQuickPlaylistsForm;
 void*owner=*(void**)((char*)form+0x80);
 if(owner&&*(uintptr_t*)owner==base+0x3201988){
  void*browser=*(void**)((char*)owner-0xc8+0xa8);
  if(browser&&*(uintptr_t*)browser==base+0x31fce18)scaleBrowserLayout(browser,*(int*)((char*)browser+0x34));
  scaleFavoritesLayout(form);
 }
 // Layout alone leaves cached captions intact when the panel height is capped.
 // Invalidate the native tab controls so they repaint without mouse movement.
 void*head=*(void**)((char*)form+0x88);
 if(head){
  for(void*node=*(void**)head;node&&node!=head;node=*(void**)node){
   void*control=*(void**)((char*)node+0x10);
   if(control)((void(*)(void*,bool))(*(uintptr_t**)control)[0xa0/8])(control,false);
  }
 }
 int rect[4]={0,0,*(int*)((char*)form+0x30),*(int*)((char*)form+0x34)};
 ((void(*)(void*,int*))(*(uintptr_t**)form)[0xa0/8])(form,rect);
}
static void*(*scaleOriginalQuickPlaylistsDestroy)(void*,unsigned);
static void*scaleQuickPlaylistsDestroy(void*form,unsigned flags){
 if(scaleQuickPlaylistsForm==form){scaleQuickPlaylistsForm=0;scaleFavoritesPanel=0;}
 return scaleOriginalQuickPlaylistsDestroy(form,flags);
}
static bool scaleIsPreferencesManager(void*manager){
 unsigned count=*(unsigned*)((char*)manager+0x1010);
 if(count>128)return false;
 for(unsigned i=0;i<count;i++){
  void*form=*(void**)((char*)manager+0x10+i*0x20);
  if(!form||*(int*)((char*)form+0xc)!=5031)continue;
  void*(*get)(void*,int)=(void*)(base+0x1e0fea0);
  void*sidebar=get(form,2),*pages=get(form,8);
  if(sidebar&&pages&&*(uintptr_t*)sidebar==base+0x20f85050&&*(uintptr_t*)pages==base+0x3201af0)return true;
 }
 return false;
}
static void scaleFormPaint(void*manager,void*graphics,void*region,unsigned flags){
 bool preferences=(uintptr_t)__builtin_return_address(0)==base+0xaddde9&&scaleIsPreferencesManager(manager);
 if(preferences&&scaleBatchResize)return;
 if(preferences){scalePreferencesPaintDepth++;scaleTextDepth++;}
 scaleOriginalFormPaint(manager,graphics,region,flags);
 if(preferences){scaleTextDepth--;scalePreferencesPaintDepth--;}
}
static void*scaleFormFont(void*form){
 void*font=scaleOriginalFormFont(form);
 return scaleMenuPaintDepth?scaleMenuFont(font,0):font;
}
static void scaleControlPaint(void*control,void*graphics,void*region){
 void*form=*(void**)((char*)control+0xa8);
 bool favorites=scaleTextForm(form);
 if(favorites)scaleQuickPlaylistsForm=form;
 bool scoped=scalePreferencesPaintDepth||favorites;

 int previousLimit=scaleTextHeightLimit;
 if(scoped){
  scaleTextDepth++;
  int*r=(int*)((char*)control+0x48);
  // The Preferences tree paints every category in one viewport control.
  scaleTextHeightLimit=*(uintptr_t*)control==base+0x20f85050?16:r[3]-r[1]-1;
 }
 unsigned previousAlign=scaleLabelAlignment;
 if(scalePreferencesPaintDepth&&*(uintptr_t*)control==base+0x20f83370){
  int id=*(int*)((char*)control+0x58);
  scaleLabelAlignment=(id==0x5a04||id==0x5a09)?2:(id==0x5a0b?1:0);
 }
 scaleOriginalControlPaint(control,graphics,region);
 scaleLabelAlignment=previousAlign;
 scaleTextHeightLimit=previousLimit;
 if(scoped)scaleTextDepth--;
}
static void scaleLabelPaint(void*label,void*graphics){
 if(*(int*)((char*)label+0x58)==0x5a0b){
  int*r=(int*)((char*)label+0x48);
  ((void(*)(void*,int,int,int,int,unsigned))(base+0x1eda550))(graphics,r[0],r[1],r[2]-r[0],r[3]-r[1],0xff1e1e1e);
 }
 scaleOriginalLabelPaint(label,graphics);
}
static uintptr_t scaleMenuDraw(void*font,void*graphics,int x,int y,int a,int b,const char*text){font=scaleMenuFont(font,(uintptr_t)__builtin_return_address(0));
 if(scaleLabelAlignment&&font&&text){int width=scaleOriginalMenuWidth(font,text,-1);if(width<a){x+=(a-width)/(scaleLabelAlignment==1?2:1);a=width;}}
 return scaleOriginalMenuDraw(font,graphics,x,y,a,b,text);}
static uintptr_t scaleMenuHighlight(void*font,void*graphics,int x,int y,int a,int b,const char*text){return scaleOriginalMenuHighlight(scaleMenuFont(font,(uintptr_t)__builtin_return_address(0)),graphics,x,y,a,b,text);}
static bool installScaleMenuFont(void){int columns=GetPrivateProfileIntA("Interface","FavoritesColumns",6,scaleSettingsPath);int rows=GetPrivateProfileIntA("Interface","FavoritesRows",2,scaleSettingsPath);for(unsigned i=0;i<scaleFavoritesGridCount;i++){if(scaleFavoritesGrids[i].columns==columns&&scaleFavoritesGrids[i].rows==rows)scaleFavoritesGrid=i;}scaleMenuPercent=GetPrivateProfileIntA("Interface","TextScale",100,scaleSettingsPath);if(scaleMenuPercent<50||scaleMenuPercent>300)scaleMenuPercent=100;scaleMenuPercent=((scaleMenuPercent+2)/5)*5;scaleCommittedTextPercent=scaleMenuPercent;scaleOriginalMenuHeight=hook(0x1e1e2d0,10,scaleMenuHeight);scaleOriginalMenuWidth=hook(0x1e1ede0,10,scaleMenuWidth);scaleOriginalMenuDraw=hook(0x1e1d900,11,scaleMenuDraw);scaleOriginalMenuHighlight=hook(0x1e1df40,8,scaleMenuHighlight);scaleOriginalFormFont=hook(0x1e10be0,10,scaleFormFont);scaleOriginalMenuPaint=hook(0x1e12be0,10,scaleMenuPaint);scaleOriginalControlPaint=hook(0x1def710,10,scaleControlPaint);scaleOriginalFormPaint=hook(0x1e127b0,10,scaleFormPaint);scaleOriginalLabelPaint=hook(0x1def910,11,scaleLabelPaint);scaleOriginalQuickPlaylistsDestroy=vtableReplace(base+0x31fd828,scaleQuickPlaylistsDestroy);scaleOriginalBrowserLayout=vtableReplace(base+0x31fce18+65*8,scaleBrowserLayout);scaleOriginalFavoritesLayout=vtableReplace(base+0x31fd828+54*8,scaleFavoritesLayout);if(!installMenuShowHook())return false;menuShowObserver=scalePopupWillShow;return scaleOriginalFavoritesLayout&&scaleOriginalBrowserLayout&&scaleOriginalQuickPlaylistsDestroy&&scaleOriginalLabelPaint&&scaleOriginalFormPaint&&scaleOriginalControlPaint&&scaleOriginalMenuHeight&&scaleOriginalMenuWidth&&scaleOriginalMenuDraw&&scaleOriginalMenuHighlight&&scaleOriginalFormFont&&scaleOriginalMenuPaint;}

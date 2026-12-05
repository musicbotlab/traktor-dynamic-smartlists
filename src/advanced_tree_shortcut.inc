#define ADVANCED_TREE_COMMAND 0x5a1702
#define ADVANCED_SEARCH_FORM_VT 0x31fd288
static void*searchForms[32];
static void*(*originalSearchFormCtor)(void);
static void*(*originalSearchFormDtor)(void*,int);
static bool(*originalContextBuilder)(void*,int,bool,int,void*);
typedef struct {uintptr_t*vt;unsigned char(*original)(void*,int,int,void*);} ContextListener;
static ContextListener contextListeners[8];
static void*pendingTreeOwner;static uintptr_t pendingTreeOwnerVt;static UINT_PTR treeDialogTimer;static int treeDialogAttempts;
static void rememberSearchForm(void*form){if(!form)return;for(int i=0;i<32;i++)if(searchForms[i]==form)return;for(int i=0;i<32;i++)if(!searchForms[i]){searchForms[i]=form;return;}}
static void*searchFormCtor(void){void*form=originalSearchFormCtor();rememberSearchForm(form);return form;}
static void*searchFormDtor(void*form,int flags){for(int i=0;i<32;i++)if(searchForms[i]==form)searchForms[i]=0;if(pendingBrowser==form)pendingBrowser=0;if(menuBrowser==form)menuBrowser=0;return originalSearchFormDtor(form,flags);}
static void*findBeatportSearchForm(void*owner){
 void*found=0,*sameWindow=0;int matches=0,windowMatches=0;uintptr_t window=ptr((uintptr_t)owner+0x48);
 for(int i=0;i<32;i++){void*f=searchForms[i];if(!f||ptr((uintptr_t)f)!=base+ADVANCED_SEARCH_FORM_VT||!streamingFields(f))continue;found=f;matches++;if(window&&ptr((uintptr_t)f+0x48)==window){sameWindow=f;windowMatches++;}}
 return windowMatches==1?sameWindow:matches==1?found:0;
}
// Type 29 is a Beatport category folder, not Search. Search and other
// result lists share type 30, so require the exact native navigation path.
static bool beatportSearchPath(int source,bool tree,const char*path){return tree&&source==30&&path&&!strcmp(path,"$BEATPORT\aSearch");}
static bool beatportSearchContext(void*owner,int source,bool tree){
 if(!owner||!tree||source!=30)return false;
 uintptr_t navigator=ptr((uintptr_t)owner+0x650);Str path;
 if(!navigator||!readmem(navigator+0x698,&path,sizeof(path))||path.len!=16)return false;
 char text[17]={0};if(!readmem(path.cap>15?(uintptr_t)path.ptr:navigator+0x698,text,16))return false;
 return beatportSearchPath(source,tree,text);
}
static void CALLBACK openTreeAdvanced(HWND w,UINT msg,UINT_PTR id,DWORD tick){
 KillTimer(0,id);treeDialogTimer=0;void*owner=pendingTreeOwner;
 if(!owner||ptr((uintptr_t)owner)!=pendingTreeOwnerVt||!beatportSearchContext(owner,integer((uintptr_t)owner+0x3dc),true)){pendingTreeOwner=0;return;}
 void*form=findBeatportSearchForm(owner);if(form){pendingTreeOwner=0;showAdvanced(form);return;}
 if(++treeDialogAttempts<20)treeDialogTimer=SetTimer(0,0,50,openTreeAdvanced);else pendingTreeOwner=0;
}
static unsigned char treeContextEvent(void*self,int id,int kind,void*payload){
 uintptr_t*vt=*(uintptr_t**)self;ContextListener*listener=0;for(int i=0;i<8;i++)if(contextListeners[i].vt==vt){listener=contextListeners+i;break;}
 if(id==1&&kind==0x186a1&&payload){
  void*owner=(char*)self-0x2c8;void*menu=(void*)ptr((uintptr_t)owner+0x3a8);int index=integer((uintptr_t)payload+0x10);uintptr_t begin=ptr((uintptr_t)menu+0x158),end=ptr((uintptr_t)menu+0x160);
  if(beatportSearchContext(owner,integer((uintptr_t)owner+0x3dc),true)&&menu&&end>=begin&&end-begin<=4096&&index>=0&&(uintptr_t)index<(end-begin)/8){uintptr_t row=ptr(begin+index*8);if(integer(row+0x60)==ADVANCED_TREE_COMMAND){if(!treeDialogTimer){pendingTreeOwner=owner;pendingTreeOwnerVt=ptr((uintptr_t)owner);treeDialogAttempts=0;treeDialogTimer=SetTimer(0,0,1,openTreeAdvanced);}return 1;}}
 }
 return listener&&listener->original?listener->original(self,id,kind,payload):0;
}
static bool attachContextListener(void*owner){
 uintptr_t*vt=(void*)ptr((uintptr_t)owner+0x2c8);if(!vt)return false;for(int i=0;i<8;i++)if(contextListeners[i].vt==vt)return true;
 for(int i=0;i<8;i++)if(!contextListeners[i].vt){void*original=vtableReplace((uintptr_t)vt,treeContextEvent);if(!original)return false;contextListeners[i].original=original;contextListeners[i].vt=vt;return true;}return false;
}
static void appendAdvancedTreeCommand(void*menu){((int(*)(void*,const char*,bool,int))(base+0x1e0d480))(menu,"Advanced Search",false,ADVANCED_TREE_COMMAND);}
static bool advancedContextBuilder(void*owner,int source,bool tree,int selection,void*menu){
 bool added=menu&&beatportSearchContext(owner,source,tree)&&attachContextListener(owner);
 if(added){appendAdvancedTreeCommand(menu);((void(*)(void*))(base+0x1e0d990))(menu);}
 // Prepend before Traktor appends Import to Collection / Import to Playlists.
 bool result=originalContextBuilder(owner,source,tree,selection,menu);
 return added||result;
}

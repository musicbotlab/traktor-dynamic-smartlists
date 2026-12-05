static int treeFallbackCalls;
__declspec(dllexport) DWORD WINAPI AdvancedRenderingTests(void*unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"advanced-rendering-tests.txt");FILE*f=fopen(path,"w");if(!f)return 2;setvbuf(f,0,_IONBF,0);
 void*savedForm=nativeFormObject;AdvancedFilters saved=editing;unsigned char*object=calloc(1,0x800);fprintf(f,"Constructing native dialog shell\n");((void*(*)(void*))(base+0xacdcc0))(object);void*form=object+0x380;fprintf(f,"Constructing native form\n");((void*(*)(void*))(base+0x1e0bfc0))(form);*(void**)((char*)form+0x78)=*(void**)(object+0x48);fprintf(f,"Loading native controls\n");
 void*ioVt[16];for(int i=0;i<16;i++)ioVt[i]=formNop;ioVt[2]=formRead;FormInput io={.vt=ioVt,.status=1,.bytes=nativeFormData,.len=sizeof(nativeFormData)};struct{void*vt;FormInput*io;int little;}reader={0,&io,1};
 bool ok=((bool(*)(void*,void*))(base+0x1e16ba0))(form,&reader);fprintf(f,"Native serialized form loading without showing a window: %s\n",ok?"PASS":"FAIL");
 if(!ok){fclose(f);return 3;}nativeFormObject=form;*((unsigned char*)form+0x1e1)=0;memset(&editing,0,sizeof(editing));
 static void*listenerVt[]={nativeControlEvent};static struct{void**vt;}listener={listenerVt};nglInitSource(2,&listener);nglInitSource(3,&listener);
 bool layout=true,selection=true;int payload[6]={0};
 for(int cycle=0;cycle<100;cycle++)for(int i=2;i<=3;i++){
  nativeControlEvent(0,200+i,0x186a1,0);void*entry=nglControl(100+i),*menu=nglControl(500+i);int y=48+i*40,rect[4]={100,y,450,y+32},sourceRect[4]={100,y+8,450,y+24},zero[4]={0};
  layout=layout&&!memcmp((char*)menu+0x48,sourceRect,16)&&!memcmp((char*)entry+0x48,zero,16)&&*((unsigned char*)menu+0x95)&&!*((unsigned char*)entry+0x95);
  for(int choice=0;choice<2;choice++){
   payload[4]=choice;int before[4];memcpy(before,(char*)menu+0x48,16);nativeControlEvent(0,500+i,0x186a1,payload);
   selection=selection&&editing.useCurrent[i]==(choice==1)&&!memcmp(before,(char*)menu+0x48,16);
   *(int*)((char*)menu+0x1e0+0x174)=choice;((void(*)(void*))(base+0xac3b50))(menu);
   const Str*caption=(void*)((char*)menu+0x118);if(cycle==0)fprintf(f,"field=%d choice=%d caption=%s rect=%d,%d,%d,%d before=%d,%d,%d,%d sizing=%d\n",i,choice,chars(caption),integer((uintptr_t)menu+0x48),integer((uintptr_t)menu+0x4c),integer((uintptr_t)menu+0x50),integer((uintptr_t)menu+0x54),before[0],before[1],before[2],before[3],integer((uintptr_t)menu+0xe8));selection=selection&&!strcmp(chars(caption),choice?"Current":"Original")&&!memcmp(before,(char*)menu+0x48,16);
  }
  nativeControlEvent(0,200+i,0x186a1,0);layout=layout&&!memcmp((char*)entry+0x48,rect,16)&&!memcmp((char*)menu+0x48,zero,16)&&*((unsigned char*)entry+0x95)&&!*((unsigned char*)menu+0x95);
  uintptr_t begin=ptr((uintptr_t)menu+0x1e0+0x158),end=ptr((uintptr_t)menu+0x1e0+0x160);layout=layout&&end-begin==16;
 }
 fprintf(f,"200 native Master on/off cycles: fixed row rectangles, one visible value control, two popup items: %s\n",layout?"PASS":"FAIL");
 fprintf(f,"400 selections: state-only listener, native Original/Current caption and unchanged rectangle: %s\n",selection?"PASS":"FAIL");
 nativeFormObject=savedForm;editing=saved;/* Keep the hidden shell for process teardown, matching production reuse. */fclose(f);return layout&&selection?0:4;
}
static unsigned char treeFallbackProbe(void*self,int id,int kind,void*payload){treeFallbackCalls++;return 7;}
static bool treeNativeMenuProbe(void*owner,int source,bool tree,int selection,void*menu){
 ((int(*)(void*,const char*,bool,int))(base+0x1e0d480))(menu,"Import to Collection",false,0x15bd);
 ((int(*)(void*,const char*,bool,int))(base+0x1e0d480))(menu,"Import to Playlists",false,0x15c4);return true;
}
static bool testExactTreeMenu(void){
 static unsigned char owner[0x800],tree[0x720];static uintptr_t vt[1];vt[0]=(uintptr_t)treeFallbackProbe;
 memcpy(owner+0x2c8,&(uintptr_t){(uintptr_t)vt},8);memcpy(owner+0x650,&(uintptr_t){(uintptr_t)tree},8);*(int*)(owner+0x3dc)=30;
 bool(*saved)(void*,int,bool,int,void*)=originalContextBuilder;originalContextBuilder=treeNativeMenuProbe;bool ok=true;
 const char*paths[]={"$BEATPORT\aSearch","$BEATPORT\aOffline Library","$BEATPORT\aCurated Playlists","$BEATPORT\aTop 100","$BEATPORT\aTop 100\aDrum & Bass"};
 for(int i=0;i<5;i++){
  Str path=view(paths[i]);memcpy(tree+0x698,&path,sizeof(path));void*menu=((void*(*)(size_t))(base+0x2a2b9b0))(0x1d8);((void*(*)(void*))(base+0x1e0c470))(menu);
  bool built=advancedContextBuilder(owner,30,true,0,menu);uintptr_t begin=ptr((uintptr_t)menu+0x158),end=ptr((uintptr_t)menu+0x160);int count=(int)((end-begin)/8);ok=ok&&built&&count==(i?2:3);
  if(i==0)ok=ok&&integer(ptr(begin)+0x60)==ADVANCED_TREE_COMMAND&&integer(ptr(begin+8)+0x60)==0x15bd&&integer(ptr(begin+16)+0x60)==0x15c4;
  else ok=ok&&integer(ptr(begin)+0x60)==0x15bd;
  ((void(*)(void*,int))(*(uintptr_t**)menu)[0])(menu,1);
 }
 originalContextBuilder=saved;vtableReplace((uintptr_t)vt,treeFallbackProbe);for(int i=0;i<8;i++)if(contextListeners[i].vt==vt)memset(contextListeners+i,0,sizeof(ContextListener));return ok;
}
__declspec(dllexport) DWORD WINAPI AdvancedMasterTests(void*unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"advanced-master-tests.txt");FILE*f=fopen(path,"w");if(!f)return 2;setvbuf(f,0,_IONBF,0);int failures=0;
 Context c={.valid=true,.bpm=174,.currentBpm=182,.key=21,.currentKey=0};strcpy(c.genre,"Drum & Bass");strcpy(c.text[0],"A long master artist & collaborator");strcpy(c.text[3],"A long master record label");
 AdvancedFilters original={0};for(int i=0;i<7;i++)original.useMaster[i]=advancedMasterField(i);AdvancedFilters current=original;current.useCurrent[2]=current.useCurrent[3]=true;
 bool orig=resolveMasterContext(&original,&c)&&!strcmp(original.value[0],c.text[0])&&!strcmp(original.value[2],"174")&&!strcmp(original.value[3],"A Minor")&&!strcmp(original.value[5],c.genre)&&!strcmp(original.value[6],c.text[3]);
 bool now=resolveMasterContext(&current,&c)&&!strcmp(current.value[2],"182")&&!strcmp(current.value[3],"C Major")&&!strcmp(current.value[0],c.text[0])&&!strcmp(current.value[6],c.text[3]);
 fprintf(f,"Artist/Label/Genre plus original BPM/key: %s\n",orig?"PASS":"FAIL");if(!orig)failures++;fprintf(f,"Current BPM/key select different playing values: %s\n",now?"PASS":"FAIL");if(!now)failures++;
 Context absent=c;absent.text[0][0]=0;AdvancedFilters test=original;bool missing=!resolveMasterContext(&test,&absent);absent=c;absent.text[3][0]=0;test=original;missing=missing&&!resolveMasterContext(&test,&absent);absent=c;memset(absent.text[0],'X',513);absent.text[0][513]=0;test=original;missing=missing&&!resolveMasterContext(&test,&absent);fprintf(f,"Missing or overlong selected Artist/Label fails closed: %s\n",missing?"PASS":"FAIL");if(!missing)failures++;
 AdvancedFilters saved[2],oldEditing=editing;memcpy(saved,advancedStates,sizeof(saved));int oldScope=dialogScope;bool loaded[2];memcpy(loaded,stateLoaded,sizeof(loaded));char ini[MAX_PATH];GetModuleFileNameA(module,ini,MAX_PATH);strcpy(strrchr(ini,'\\')+1,"advanced-state-test.ini");advancedTestStatePath=ini;
 dialogScope=0;saveAdvancedState(&current);dialogScope=1;saveAdvancedState(&original);memset(advancedStates,0,sizeof(advancedStates));memset(stateLoaded,0,sizeof(stateLoaded));dialogScope=0;loadAdvancedState();bool persisted=advancedStates[dialogScope].useMaster[0]&&advancedStates[dialogScope].useMaster[6]&&advancedStates[dialogScope].useCurrent[2]&&advancedStates[dialogScope].useCurrent[3];dialogScope=1;loadAdvancedState();persisted=persisted&&advancedStates[dialogScope].useMaster[0]&&advancedStates[dialogScope].useMaster[6]&&!advancedStates[dialogScope].useCurrent[2]&&!advancedStates[dialogScope].useCurrent[3];
 WritePrivateProfileStringA("Collection Current",0,0,ini);stateLoaded[0]=false;memset(advancedStates,0,sizeof(AdvancedFilters));dialogScope=0;loadAdvancedState();persisted=persisted&&!advancedStates[dialogScope].useCurrent[2]&&!advancedStates[dialogScope].useCurrent[3];fprintf(f,"Source-specific persistence and legacy Original default: %s (isolated INI only)\n",persisted?"PASS":"FAIL");if(!persisted)failures++;
 advancedTestStatePath=0;memcpy(advancedStates,saved,sizeof(saved));memcpy(stateLoaded,loaded,sizeof(loaded));dialogScope=oldScope;
 void*oldForm=nativeFormObject;nativeFormObject=0;memset(&editing,0,sizeof(editing));nativeControlEvent(0,200,0x186a1,0);nativeControlEvent(0,206,0x186a1,0);nativeControlEvent(0,202,0x186a1,0);nativeControlEvent(0,203,0x186a1,0);int payload[6]={0};payload[4]=1;nativeControlEvent(0,502,0x186a1,payload);nativeControlEvent(0,503,0x186a1,payload);bool events=editing.useMaster[0]&&editing.useMaster[6]&&editing.useCurrent[2]&&editing.useCurrent[3];nativeControlEvent(0,12,0x186a1,0);for(int i=0;i<7;i++)events=events&&!editing.useMaster[i]&&!editing.useCurrent[i];editing=oldEditing;nativeFormObject=oldForm;fprintf(f,"Actual checkbox/dropdown event state and Clear: %s (no UI displayed)\n",events?"PASS":"FAIL");if(!events)failures++;
 const char*excluded[]={"$BEATPORT","$BEATPORT\aOffline Library","$BEATPORT\aCurated Playlists","$BEATPORT\aTop 100","$BEATPORT\aGenres","$BEATPORT\aMy Playlists","$BEATPORT\aTop 100\aDrum & Bass","$BEATPORT\aSearch\aNested"};
 bool scope=beatportSearchPath(30,true,"$BEATPORT\aSearch")&&!beatportSearchPath(30,false,"$BEATPORT\aSearch")&&!beatportSearchPath(29,true,"$BEATPORT\aSearch");for(int i=0;i<8;i++)for(int type=28;type<=30;type++)scope=scope&&!beatportSearchPath(type,true,excluded[i]);fprintf(f,"Exact Search path accepted; root, categories, offline, nested playlists and track list excluded: %s\n",scope?"PASS":"FAIL");if(!scope)failures++;
 bool placement=testExactTreeMenu();fprintf(f,"Context builder puts Advanced Search above native import entries only for exact Search: %s\n",placement?"PASS":"FAIL");if(!placement)failures++;
 void*menu=((void*(*)(size_t))(base+0x2a2b9b0))(0x1d8);((void*(*)(void*))(base+0x1e0c470))(menu);appendAdvancedTreeCommand(menu);uintptr_t begin=ptr((uintptr_t)menu+0x158),end=ptr((uintptr_t)menu+0x160);bool item=end-begin==8&&integer(ptr(begin)+0x60)==ADVANCED_TREE_COMMAND;fprintf(f,"Native tree menu contains the Advanced Search command: %s\n",item?"PASS":"FAIL");if(!item)failures++;
 static unsigned char fakeOwner[0x800],fakeTree[0x720];static uintptr_t fakeListenerVt[1];memset(fakeOwner,0,sizeof(fakeOwner));fakeListenerVt[0]=(uintptr_t)treeFallbackProbe;memcpy(fakeOwner+0x2c8,&(uintptr_t){(uintptr_t)fakeListenerVt},8);memcpy(fakeOwner+0x3a8,&menu,8);*(int*)(fakeOwner+0x3dc)=30;memcpy(fakeOwner+0x650,&(uintptr_t){(uintptr_t)fakeTree},8);Str searchPath=view("$BEATPORT\aSearch");memcpy(fakeTree+0x698,&searchPath,sizeof(searchPath));bool dispatched=attachContextListener(fakeOwner);int choice[6]={0};treeFallbackCalls=0;
 if(dispatched){unsigned char accepted=treeContextEvent(fakeOwner+0x2c8,1,0x186a1,choice);dispatched=accepted==1&&pendingTreeOwner==fakeOwner&&treeDialogTimer!=0;if(treeDialogTimer)KillTimer(0,treeDialogTimer);treeDialogTimer=0;pendingTreeOwner=0;unsigned char delegated=treeContextEvent(fakeOwner+0x2c8,2,0x186a1,choice);dispatched=dispatched&&delegated==7&&treeFallbackCalls==1;vtableReplace((uintptr_t)fakeListenerVt,treeFallbackProbe);for(int i=0;i<8;i++)if(contextListeners[i].vt==fakeListenerVt)memset(contextListeners+i,0,sizeof(ContextListener));}
 fprintf(f,"Tree menu selection schedules the dialog; other events retain native handling: %s (timer cancelled before display)\n",dispatched?"PASS":"FAIL");if(!dispatched)failures++;((void(*)(void*,int))(*(uintptr_t**)menu)[0])(menu,1);
 int before=0;for(int i=0;i<32;i++)before+=searchForms[i]!=0;
 void*created=((void*(*)(void))(base+RVA_searchformctor))();bool lifecycle=created&&ptr((uintptr_t)created)==base+ADVANCED_SEARCH_FORM_VT;bool remembered=false;for(int i=0;i<32;i++)remembered|=searchForms[i]==created;lifecycle=lifecycle&&remembered;
 if(created){unsigned char owner[0x800]={0},savedVector[24];int fields[]={2,18,4,20,14,10,13};memcpy(savedVector,(char*)created+0x4c8,24);uintptr_t begin=(uintptr_t)fields,end=begin+sizeof(fields);memcpy((char*)created+0x4c8,&begin,8);memcpy((char*)created+0x4d0,&end,8);lifecycle=lifecycle&&findBeatportSearchForm(owner)==created;memcpy((char*)created+0x4c8,savedVector,24);((void(*)(void*,int))(*(uintptr_t**)created)[0])(created,1);}
 int after=0;for(int i=0;i<32;i++)after+=searchForms[i]!=0;lifecycle=lifecycle&&before==after;fprintf(f,"Native search-form factory registration, lookup and destructor cleanup: %s (no UI displayed)\n",lifecycle?"PASS":"FAIL");if(!lifecycle)failures++;
 fclose(f);return failures?3:0;
}

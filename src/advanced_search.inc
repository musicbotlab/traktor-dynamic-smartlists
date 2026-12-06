#include <stdlib.h>
#include "advanced_search_signatures.h"
#define ADVANCED_COMMAND 0x5a1701
typedef struct {char value[7][513];char summary[1600];unsigned revision;bool useMaster[7],useCurrent[7];
 int offlineLocker;
} AdvancedFilters;
static AdvancedFilters advancedStates[2],editing;
static int dialogScope;
#define filters advancedStates[dialogScope]
static CRITICAL_SECTION filtersLock;
static bool stateLoaded[2];
static void *menuBrowser,*pendingBrowser;
static _Thread_local void *buildingBrowser;
static _Thread_local int searchScope=-1;
static UINT_PTR dialogTimer;
static const char *paramNames[]={"artist_name","name","bpm","key_name","mix_name","genre_name","label_name"};
static const int advancedAttrs[]={2,18,4,20,14,10,13};
static const char *keyNames[]={"C Major","Db Major","D Major","Eb Major","E Major","F Major","Gb Major","G Major","Ab Major","A Major","Bb Major","B Major","C Minor","Db Minor","D Minor","Eb Minor","E Minor","F Minor","Gb Minor","G Minor","Ab Minor","A Minor","Bb Minor","B Minor"};
static const int wheel[]={1,8,3,10,5,12,7,2,9,4,11,6,10,5,12,7,2,9,4,11,6,1,8,3};
static void advancedLog(const char*s){OutputDebugStringA(s);}
static bool sameText(const Str*s,const char*text){size_t n=strlen(text);return s&&s->len==n&&!memcmp(chars(s),text,n);}
static void destroyString(Str*s){Var owned={0};memcpy(owned.data,s,32);owned.tag=3;((void(*)(Var*))(base+0x82e960))(&owned);memcpy(s,owned.data,32);}
static bool advancedMasterField(int i){return i==0||i==2||i==3||i==5||i==6;}
static bool resolveMasterContext(AdvancedFilters*f,const Context*c){
 if(!c->valid)return false;
 for(int i=0;i<7;i++)if(f->useMaster[i]){
  if(!advancedMasterField(i))return false;
  if(i==2){float bpm=f->useCurrent[i]?c->currentBpm:c->bpm;if(!isfinite(bpm)||bpm<=0)return false;snprintf(f->value[i],513,"%.9g",bpm);}
  else if(i==3){int key=f->useCurrent[i]?c->currentKey:c->key;if(key<0||key>=24)return false;strcpy(f->value[i],keyNames[key]);}
  else{const char*text=contextText(c,masterFieldToken(advancedAttrs[i]));if(!*text||strlen(text)>512)return false;strcpy(f->value[i],text);}
 }return true;
}
static bool resolveMaster(AdvancedFilters*f){
 bool needed=false;for(int i=0;i<7;i++)needed|=f->useMaster[i];if(!needed)return true;
 Context c=snapshot();return resolveMasterContext(f,&c);
}
static bool nativeBpmParameter(const char*single,char*out,size_t size){
 char*end;float bpm=strtof(single,&end);if(!*single||*end||!isfinite(bpm)||bpm<=0||bpm>999)return false;
 Var value={0};memcpy(value.data,&bpm,4);value.tag=2;int op=7;Str result={0};result.cap=15;
 ((void(*)(int*,Str*,Var*))(base+0xcc9520))(&op,&result,&value);
 bool ok=result.len<size;if(ok){memcpy(out,chars(&result),result.len);out[result.len]=0;}destroyString(&result);return ok;
}
#ifdef GENRE_OWNERSHIP_TESTS
static const char*advancedTestStatePath;
#endif
static void statePath(char*out){
#ifdef OFFLINE_LOCKER_TEST
 char testPath[2048];
 DWORD testLength=GetModuleFileNameA(module,testPath,sizeof(testPath));
 if(testLength&&testLength<sizeof(testPath)){
  char*separator=strrchr(testPath,'\\');
  if(separator){
   *separator=0;
   snprintf(out,2048,"%s\\AdvancedSearch.ini",testPath);
   return;
  }
 }
 out[0]=0;
 return;
#endif
#ifdef GENRE_OWNERSHIP_TESTS
 if(advancedTestStatePath){snprintf(out,2048,"%s",advancedTestStatePath);return;}
#endif
 char folder[1800];DWORD n=GetEnvironmentVariableA("LOCALAPPDATA",folder,sizeof(folder));
 if(!n||n>=sizeof(folder)){out[0]=0;return;}
 snprintf(out,2048,"%s\\TraktorExtensions",folder);CreateDirectoryA(out,0);strcat(out,"\\AdvancedSearch.ini");
}
static void saveAdvancedState(const AdvancedFilters*f){
 char path[2048],section[40],masters[40],current[40];statePath(path);if(!path[0])return;
 snprintf(section,sizeof(section),"%s Fields",dialogScope?"Beatport":"Collection");snprintf(masters,sizeof(masters),"%s Master",dialogScope?"Beatport":"Collection");snprintf(current,sizeof(current),"%s Current",dialogScope?"Beatport":"Collection");
 for(int i=0;i<7;i++){char key[8],encoded[1025];snprintf(key,sizeof(key),"%d",i);size_t n=strlen(f->value[i]);for(size_t j=0;j<n;j++)sprintf(encoded+j*2,"%02x",(unsigned char)f->value[i][j]);encoded[n*2]=0;WritePrivateProfileStringA(section,key,encoded,path);WritePrivateProfileStringA(masters,key,f->useMaster[i]?"1":"0",path);WritePrivateProfileStringA(current,key,f->useCurrent[i]?"1":"0",path);}
 if(!dialogScope){
  char selected[4];
  snprintf(selected,sizeof(selected),"%d",f->offlineLocker);
  WritePrivateProfileStringA(section,"OfflineLocker",selected,path);
 }
}
static void loadAdvancedState(void){
 if(stateLoaded[dialogScope])return;stateLoaded[dialogScope]=true;char path[2048],section[40],masters[40],current[40];statePath(path);if(!path[0])return;
 snprintf(section,sizeof(section),"%s Fields",dialogScope?"Beatport":"Collection");snprintf(masters,sizeof(masters),"%s Master",dialogScope?"Beatport":"Collection");snprintf(current,sizeof(current),"%s Current",dialogScope?"Beatport":"Collection");
 for(int i=0;i<7;i++){char key[8],encoded[1026];snprintf(key,sizeof(key),"%d",i);DWORD n=GetPrivateProfileStringA(section,key,"",encoded,sizeof(encoded),path);if(n<=1024&&!(n%2)){bool ok=true;for(DWORD j=0;j<n;j+=2){unsigned char a=encoded[j],b=encoded[j+1];int x=a>='0'&&a<='9'?a-'0':a>='a'&&a<='f'?a-'a'+10:-1;int y=b>='0'&&b<='9'?b-'0':b>='a'&&b<='f'?b-'a'+10:-1;if(x<0||y<0||!(x*16+y)){ok=false;break;}filters.value[i][j/2]=(char)(x*16+y);}filters.value[i][ok?n/2:0]=0;}filters.useMaster[i]=advancedMasterField(i)&&GetPrivateProfileIntA(masters,key,0,path)==1;filters.useCurrent[i]=(i==2||i==3)&&GetPrivateProfileIntA(current,key,0,path)==1;}
 if(!dialogScope){
  unsigned mode=GetPrivateProfileIntA(section,"OfflineLocker",0,path);
  filters.offlineLocker=mode<3?mode:0;
 }
}
static bool browserFields(void*b,int*count,bool*streaming){
 uintptr_t begin=ptr((uintptr_t)b+0x4c8),end=ptr((uintptr_t)b+0x4d0);if(end<begin||(end-begin)%4||end-begin>512||end-begin<20)return false;
 bool present[7]={0};for(uintptr_t p=begin;p<end;p+=4){int attr=integer(p);for(int i=0;i<7;i++)if(attr==advancedAttrs[i])present[i]=true;}
 *count=(int)((end-begin)/4);*streaming=*count>=7&&*count<=10&&present[2]&&present[3]&&present[4]&&present[1]&&present[6];
 return present[0]&&present[1]&&present[2]&&present[3]&&present[5];
}
static bool streamingFields(void*b){int n=0;bool streaming=false;browserFields(b,&n,&streaming);return streaming;}
static bool advancedBrowser(void*b){int n=0;bool streaming=false;return browserFields(b,&n,&streaming);}
static void marker(char*out,int scope,unsigned revision){snprintf(out,80,"tdynadvanced%d_%u",scope,revision);}
static bool copyForMarker(const Str*text,int scope,AdvancedFilters*out){
 EnterCriticalSection(&filtersLock);*out=advancedStates[scope];LeaveCriticalSection(&filtersLock);char m[80];marker(m,scope,out->revision);return out->revision&&out->summary[0]&&sameText(text,m);
}
static bool(*originalFormatter)(Str*,int,Str*);
#ifdef GENRE_OWNERSHIP_TESTS
static FILE*advancedTestLog;
#endif
static const char*lockerChoices[]={"Yes","No"};
static bool collectionTree(Expr*out,AdvancedFilters*f){
 if(!resolveMaster(f))return false;Expr combined;initExpr(&combined);Expr*tail=0;bool ok=true;int total=0;
 for(int i=0;i<7&&ok;i++)if(f->value[i][0]){
  Str part={0},error={0};part.cap=error.cap=15;char keyCode[16];const char*input=f->value[i];
  if(i==3)for(int k=0;k<24;k++)if(!_stricmp(input,keyNames[k])){snprintf(keyCode,sizeof(keyCode),"%d%c",wheel[k],k<12?'d':'m');input=keyCode;break;}
  // Discover native operators with a fixed literal; insert text into the AST as
  // owned data so quotes, ampersands and brackets cannot become query syntax.
  if(i!=2&&i!=3)input="tdynliteral";
  ((void(*)(Str*,const char*,size_t))(base+0x519690))(&part,input,strlen(input));
  ok=originalFormatter(&part,advancedAttrs[i],&error);
#ifdef GENRE_OWNERSHIP_TESTS
  if(advancedTestLog)fprintf(advancedTestLog," field=%d input=%s formatter=%d text=%.*s error=%.*s\n",advancedAttrs[i],input,ok,(int)part.len,chars(&part),(int)error.len,chars(&error));
#endif
  Expr clause;bool parsed=false,attempted=false;
  if(ok){attempted=true;parsed=parse(chars(&error),&clause);ok=parsed&&clause.attr==advancedAttrs[i]&&!clause.hasNext;
#ifdef GENRE_OWNERSHIP_TESTS
  if(advancedTestLog)fprintf(advancedTestLog," parsed=%d attr=%d next=%d\n",parsed,clause.attr,clause.hasNext);
#endif
  }
  if(ok){
   if(i!=2&&i!=3)replaceStringCopy(&clause.value,f->value[i]);
   Expr*node=total?((void*(*)(size_t))(base+0x2a2b9b0))(sizeof(Expr)):&combined;
   if(!node)ok=false;else{((void*(*)(Expr*,Expr*))(base+0x827600))(node,&clause);if(tail){tail->next=node;tail->hasNext=true;tail->join=0;}tail=node;total++;}
  }
  if(attempted)destroyExpr(&clause);destroyString(&part);destroyString(&error);
 }
 if(ok&&f->offlineLocker){
  Expr*node=total?((void*(*)(size_t))(base+0x2a2b9b0))(sizeof(Expr)):&combined;
  if(!node)ok=false;
  else{
   initExpr(node);
   node->attr=offlineLockerAttribute;
   node->op=0;
   node->value.tag=0;
   node->value.data[0]=f->offlineLocker==1;
   if(tail){tail->next=node;tail->hasNext=true;tail->join=0;}
   total++;
  }
 }
 if(ok&&total)((void*(*)(Expr*,Expr*))(base+0x827600))(out,&combined);else ok=false;
 destroyExpr(&combined);return ok;
}
static Parse originalAdvancedParser;
static bool advancedParser(Str*text,Expr*out,void*a,void*b,Str*error){
 AdvancedFilters f;if(searchScope==0&&copyForMarker(text,0,&f))return collectionTree(out,&f);
 return originalAdvancedParser(text,out,a,b,error);
}
static bool advancedFormatter(Str*text,int attr,Str*out){
 AdvancedFilters f;if(searchScope==0&&attr==18&&copyForMarker(text,0,&f)){
  ((void(*)(Str*,const char*,size_t))(base+0x519690))(out,chars(text),text->len);return true;
 }return originalFormatter(text,attr,out);
}
static bool(*originalSearch)(void*,Str*,int,bool);
static void(*originalDisplay)(void*,Str*);
static bool searchAdvanced(void*b,Str*text,int attr,bool force){
 int scope=streamingFields(b)?1:0;AdvancedFilters f;EnterCriticalSection(&filtersLock);f=advancedStates[scope];LeaveCriticalSection(&filtersLock);char m[80];marker(m,scope,f.revision);
 bool advanced=advancedBrowser(b)&&f.revision&&f.summary[0]&&(sameText(text,m)||sameText(text,f.summary));Str route=view(m);int previous=searchScope;searchScope=scope;
 bool result=originalSearch(b,advanced?&route:text,advanced?18:attr,force);searchScope=previous;return result;
}
static void displayAdvanced(void*b,Str*text){
 int scope=streamingFields(b)?1:0;AdvancedFilters f;if(copyForMarker(text,scope,&f)){Str summary=view(f.summary);originalDisplay(b,&summary);}else originalDisplay(b,text);
}
#define logline advancedLog
#include "advanced_native_dialog.inc"
#undef logline
static void CALLBACK openDialogLater(HWND w,UINT msg,UINT_PTR id,DWORD tick){KillTimer(0,id);dialogTimer=0;void*b=pendingBrowser;pendingBrowser=0;if(b)showAdvanced(b);}
static unsigned char(*originalEvent)(void*,int,int,void*);
static unsigned char advancedEvent(void*self,int kind,int controlId,void*payload){
 void*b=(char*)self-0x2c0;
 if(kind==0x15bc&&controlId==0x186a1&&b==menuBrowser&&payload){int index=*(int*)((char*)payload+0x10);void**begin=*(void***)((char*)b+0x420);void**end=*(void***)((char*)b+0x428);if(index>=0&&index<end-begin&&*(int*)((char*)begin[index]+0x60)==ADVANCED_COMMAND){if(!dialogTimer){pendingBrowser=b;dialogTimer=SetTimer(0,0,1,openDialogLater);}return 1;}}
 void*previous=buildingBrowser;if(kind==9&&controlId==0x186a1&&advancedBrowser(b))buildingBrowser=b;unsigned char result=originalEvent(self,kind,controlId,payload);buildingBrowser=previous;return result;
}
static void decorateAdvancedSearchMenu(void*menu){
 if(buildingBrowser&&menu==(char*)buildingBrowser+0x2c8){((void(*)(void*,int,const char*,void*))(base+0x1e19420))(menu,0,"Advanced",0);void**rows=*(void***)((char*)menu+0x158);if(rows&&rows[0]){*(int64_t*)((char*)rows[0]+0x60)=ADVANCED_COMMAND;*((unsigned char*)rows[0]+0x6c)=0;}menuBrowser=buildingBrowser;}
}
static void*(*requestCtor)(void*,const char*);
static void*(*addData)(void*,char*,int,char*,int);
static void*(*originalBuilder)(void*,int);
static void*buildAdvanced(void*expr,int count){
 AdvancedFilters f;if(*(int*)expr!=18||*((signed char*)expr+40)!=3||!copyForMarker((Str*)((char*)expr+8),1,&f))return originalBuilder(expr,count);
 if(count<1||count>1000||!resolveMaster(&f))return 0;
 if(f.value[2][0]){char bpm[80];if(!nativeBpmParameter(f.value[2],bpm,sizeof(bpm)))return 0;strcpy(f.value[2],bpm);}
 void*r=((void*(*)(size_t))(base+0x2a2b9b0))(0x38);if(!r)return 0;requestCtor(r,"/catalog/tracks");char limit[20];snprintf(limit,sizeof(limit),"%d",count);addData(r,"per_page",0,limit,3);
 for(int i=0;i<7;i++)if(f.value[i][0])addData(r,(char*)paramNames[i],3,f.value[i],3);return r;
}
#include "advanced_tree_shortcut.inc"
static bool installAdvancedSearch(void){
 InitializeCriticalSection(&filtersLock);HMODULE sdk=GetModuleHandleW(L"libbeatport.dll");if(!sdk)return false;
 requestCtor=(void*)GetProcAddress(sdk,"??0request@beatport@@QEAA@PEBD@Z");addData=(void*)GetProcAddress(sdk,"?addData@request@beatport@@QEAAPEAUhttpData@2@PEADW4dataMode@2@01@Z");if(!requestCtor||!addData)return false;
 struct {uintptr_t rva;const unsigned char*sig;int len;} sites[]={
  {RVA_builder,sig_builder,LEN_builder},{RVA_search,sig_search,LEN_search},{RVA_display,sig_display,LEN_display},{RVA_event,sig_event,LEN_event},{RVA_formatter,sig_formatter,LEN_formatter},{RVA_parser,sig_parser,LEN_parser},{RVA_searchformctor,sig_searchformctor,LEN_searchformctor},{RVA_contextbuilder,sig_contextbuilder,LEN_contextbuilder}};
 for(size_t i=0;i<sizeof(sites)/sizeof(sites[0]);i++)if(memcmp((void*)(base+sites[i].rva),sites[i].sig,sites[i].len))return false;
 if(*(uintptr_t*)(base+ADVANCED_SEARCH_FORM_VT)!=base+0xa4eef0||!installMenuShowHook())return false;
 menuShowDecorator=decorateAdvancedSearchMenu;
 originalSearchFormDtor=vtableReplace(base+ADVANCED_SEARCH_FORM_VT,searchFormDtor);originalSearchFormCtor=hook(RVA_searchformctor,LEN_searchformctor,searchFormCtor);originalContextBuilder=hook(RVA_contextbuilder,LEN_contextbuilder,advancedContextBuilder);
 originalAdvancedParser=hook(RVA_parser,LEN_parser,advancedParser);
 originalBuilder=hook(RVA_builder,LEN_builder,buildAdvanced);originalSearch=hook(RVA_search,LEN_search,searchAdvanced);originalDisplay=hook(RVA_display,LEN_display,displayAdvanced);
 originalEvent=hook(RVA_event,LEN_event,advancedEvent);originalFormatter=hook(RVA_formatter,LEN_formatter,advancedFormatter);
 return originalSearchFormDtor&&originalSearchFormCtor&&originalContextBuilder&&originalAdvancedParser&&originalBuilder&&originalSearch&&originalDisplay&&originalEvent&&originalMenuShow&&originalFormatter;
}
#undef filters

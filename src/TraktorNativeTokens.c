#include "native_runtime.inc"
typedef struct { unsigned char data[32];signed char tag;unsigned char pad[7]; } Var;
typedef struct Expr {int attr,op;Var value;struct Expr *next;int join;unsigned char rest[4];bool hasNext;unsigned char padding[7];} Expr;
typedef bool (*Parse)(Str*,Expr*,void*,void*,Str*);
typedef bool (*ValueParse)(Var*,int,Str*);
typedef void (*Query)(void*,Expr*,void*);
static char logPath[MAX_PATH];
static ValueParse originalValue;
static Query originalQuery,originalKeys;
static int(*originalCount)(void*,Expr*);
static void(*originalRefresh)(void*,Str*);
static int bpmAttr,genreAttr;
static HANDLE logFile;
static int failures;
static void logline(const char *s) {DWORD n;WriteFile(logFile,s,(DWORD)strlen(s),&n,0);WriteFile(logFile,"\r\n",2,&n,0);FlushFileBuffers(logFile);}
static void initExpr(Expr*e) {memset(e,0,sizeof(*e));e->attr=1;e->op=7;((Str*)&e->value)->cap=15;e->value.tag=3;}
static void destroyExpr(Expr*e) {((void(*)(Expr*))(base+0x8299f0))(e);}
static bool parse(const char*s,Expr*e) {Str t=strview(s);initExpr(e);return ((Parse)(base+0xd003a0))(&t,e,0,0,0);}
typedef struct {int attr,token;const char*property,*name;} MasterTextField;
static const MasterTextField extraMasterFields[]={
 {2,6,"content.artist","[ARTIST]"},{18,7,"content.title","[TITLE]"},
 {16,8,"content.album","[ALBUM]"},{13,9,"content.label","[LABEL]"},
 {17,10,"content.remixer","[REMIXER]"}
};
#define EXTRA_MASTER_FIELDS 5
static const char*tokenName(int t){const char*old[]={"","[BPM]","[KEY]","[GENRE]","[CURRENT_BPM]","[CURRENT_KEY]"};if(t>=0&&t<=5)return old[t];for(int i=0;i<EXTRA_MASTER_FIELDS;i++)if(extraMasterFields[i].token==t)return extraMasterFields[i].name;return "";}
static int masterFieldToken(int attr){if(attr==4)return 1;if(attr==20)return 2;if(attr==10)return 3;for(int i=0;i<EXTRA_MASTER_FIELDS;i++)if(extraMasterFields[i].attr==attr)return extraMasterFields[i].token;return 0;}

static int token(const Str *s) {const char *p=chars(s);if(s->len<5||s->len>13)return 0;
 for(int t=1;t<=5+EXTRA_MASTER_FIELDS;t++){const char*name=tokenName(t);if(s->len==strlen(name)&&!_strnicmp(p,name,s->len))return t;}return 0;}
static bool valueHook(Var*out,int attr,Str*s) {int t=token(s);if(!t){if((attr==bpmAttr||attr==20)&&s->len&&chars(s)[0]=='[')return false;return originalValue(out,attr,s);}
 if(!((attr==bpmAttr&&(t==1||t==4))||(attr==20&&(t==2||t==5))||(masterFieldToken(attr)==t&&t!=1&&t!=2)))return false;
 ((void(*)(Var*,Str*))(base+0xca26f0))(out,s);return true;}
static void dump(Expr*e) {char line[300];for(int i=0;e&&i<20;i++,e=e->hasNext?e->next:0){snprintf(line,sizeof(line),"node attr=%d op=%d tag=%d next=%d join=%d",e->attr,e->op,e->value.tag,e->hasNext,e->join);logline(line);if(e->value.tag==3){snprintf(line,sizeof(line),"value=%.*s",(int)((Str*)&e->value)->len,chars((Str*)&e->value));logline(line);}}}
__declspec(dllexport) DWORD WINAPI RunTests(void*unused) {
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char *slash=strrchr(path,'\\');if(slash)slash[1]=0;snprintf(logPath,sizeof(logPath),"%snative-tests.txt",path);
 logFile=CreateFileA(logPath,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 base=(uintptr_t)GetModuleHandleW(0);
 if(memcmp((void*)(base+0x227bf000),"TDYNPROBE1",10)){logline("REFUSED: prototype marker missing");return 1;}
 Expr e;parse("$BPM ~ 123",&e);bpmAttr=e.attr;dump(&e);destroyExpr(&e);
 parse("$GENRE == \"House\"",&e);genreAttr=e.attr;dump(&e);destroyExpr(&e);
 if(bpmAttr==1||genreAttr==1){logline("REFUSED: attribute lookup failed");return 2;}
 originalValue=hook(0xd021b0,8,valueHook);if(!originalValue){logline("REFUSED: hook allocation failed");return 3;}
 const char *cases[]={"$BPM ~ [BPM]","$KEY ~ [KEY]","$GENRE == \"[GENRE]\"","$BPM ~ [CURRENT_BPM] & $KEY ~ [CURRENT_KEY]","$BPM ~ 128.4 & $KEY ~ \"1m\"","$BPM ~ [BPM] | $GENRE == \"House\""};
 for(int i=0;i<6;i++){logline(cases[i]);bool ok=parse(cases[i],&e);if(!ok)failures++;logline(ok?"PARSE PASS":"PARSE FAIL");dump(&e);destroyExpr(&e);}
 logline("Parser token hook active in isolated process. Editor/evaluation hooks NOT active.");CloseHandle(logFile);return 0;
}
typedef struct {bool valid;int track,source,key,currentKey;float bpm,currentBpm;char genre[4097];char text[EXTRA_MASTER_FIELDS][4097];} Context;
static uintptr_t bindings[4][5+EXTRA_MASTER_FIELDS],sourceBinding,clockBinding;
static int bindingCount=-1;
static void findBindings(void){unsigned char *vars=(void*)(base+0x227bf000);int count=*(int*)(vars+32);if(count<0||count>8192||count==bindingCount)return;bindingCount=count;
 const char *fields[]={"track.content.entry_key","content.bpm","content.key_index","track.key.final_id","content.genre"};
 for(int i=0;i<count;i++){unsigned char*row=vars+4096+i*256;if(*(int*)(row+20)!=1)continue;const char*name=(char*)row+24;
  if(!strcmp(name,"app.traktor.masterclock.source_id"))sourceBinding=*(uintptr_t*)(row+8);
  if(!strcmp(name,"app.traktor.masterclock.tempo"))clockBinding=*(uintptr_t*)(row+8);
  for(int d=0;d<4;d++)for(int f=0;f<5+EXTRA_MASTER_FIELDS;f++){char expected[128];snprintf(expected,sizeof(expected),"app.traktor.decks.%d.%s",d+1,f<5?fields[f]:extraMasterFields[f-5].property);if(!strcmp(name,expected))bindings[d][f]=*(uintptr_t*)(row+8);}
 }}
static bool control(uintptr_t binding,void*out){uintptr_t backend=ptr(binding+0x148);int id=integer(binding+0x150);if(!backend||id<0||id>32||ptr(ptr(backend)+0x110)!=base+0xd1ff40)return false;return readmem(ptr(backend+0x180)+id*12+4,out,4);}
static bool readTextBinding(uintptr_t binding,char*out,size_t size){
 if(!binding||ptr(ptr(binding)+14*8)!=base+0x6bc760)return false;
 Str value;if(!readmem(binding+0x1d8,&value,sizeof(value))||value.len>=size||value.cap<value.len)return false;
 if(!readmem(value.cap>15?(uintptr_t)value.ptr:binding+0x1d8,out,value.len))return false;out[value.len]=0;return true;
}
static Context snapshot(void){findBindings();Context c={0};c.source=-1;if(!control(sourceBinding,&c.source)||!control(clockBinding,&c.currentBpm)||c.source<0||c.source>3)return c;
 uintptr_t*b=bindings[c.source];for(int i=0;i<5;i++)if(!b[i])return c;
 c.track=integer(b[0]+0x140);if(c.track<=0)return c;
 if(ptr(ptr(b[1])+14*8)!=base+0x6bc750)return c;
 if(!readmem(b[1]+0x184,&c.bpm,4)||!readmem(b[2]+0x184,&c.key,4)||!readmem(b[3]+0x184,&c.currentKey,4))return c;
 Str genre;if(!readmem(b[4]+0x1d8,&genre,sizeof(genre))||genre.len>4096)return c;
 if(!readmem(genre.cap>15?(uintptr_t)genre.ptr:b[4]+0x1d8,c.genre,genre.len))return c;
 c.genre[genre.len]=0;
 for(int i=0;i<EXTRA_MASTER_FIELDS;i++)readTextBinding(b[5+i],c.text[i],sizeof(c.text[i]));
 int source=-1;if(!control(sourceBinding,&source)||source!=c.source||c.track!=integer(b[0]+0x140))return c;
 c.valid=true;return c;}
static const char*contextText(const Context*c,int t){if(t==3)return c->genre;for(int i=0;i<EXTRA_MASTER_FIELDS;i++)if(extraMasterFields[i].token==t)return c->text[i];return "";}
static void replaceFloat(Var*v,float f){((void(*)(Var*))(base+0x82e960))(v);memcpy(v->data,&f,4);v->tag=2;}
static void replaceKey(Var*v,int k){((void(*)(Var*))(base+0x82e960))(v);memcpy(v->data,&k,4);memcpy(v->data+4,&k,4);v->tag=5;}
static int scan(Expr*e){int count=0;for(int i=0;e&&i<512;i++,e=e->hasNext?e->next:0){if(e->value.tag==3){int t=token((Str*)&e->value);if(t)count++;}}return count;}
// ca26f0 consumes its string argument. Allocate with Traktor's allocator so
// a long genre never transfers a borrowed Context buffer into a native variant.
static void replaceStringCopy(Var*out,const char*text){
 Str owned={0};owned.cap=15;
 ((void(*)(Str*,const char*,size_t))(base+0x519690))(&owned,text,strlen(text));
 ((void(*)(Var*,Str*))(base+0xca26f0))(out,&owned);
}
static bool resolveTree(Expr*e,Context*c){int i=0;for(;e&&i<512;i++,e=e->hasNext?e->next:0){if(e->value.tag!=3)continue;Str*s=(Str*)&e->value;int t=token(s);
  if(t){if(!c->valid)return false;
   if(t==1||t==4){float f=t==1?c->bpm:c->currentBpm;if(e->attr!=bpmAttr||!isfinite(f)||f<=0)return false;replaceFloat(&e->value,f);}
   else if(t==2||t==5){int k=t==2?c->key:c->currentKey;if(e->attr!=20||k<0||k>23)return false;replaceKey(&e->value,k);}
   else {const char*text=contextText(c,t);if(masterFieldToken(e->attr)!=t||!text[0])return false;replaceStringCopy(&e->value,text);}
  }else if(e->attr==bpmAttr){if(s->len==0||s->len>40)return false;char number[41];memcpy(number,chars(s),s->len);number[s->len]=0;char *end;float f=strtof(number,&end);if(end==number||*end||!isfinite(f))return false;replaceFloat(&e->value,f);}
  else if(e->attr==20){Str copy=*s;char val[100];if(copy.len>=sizeof(val)||!copy.len)return false;memcpy(val,chars(s),s->len);val[s->len]=0;Str literal=strview(val);if(!originalValue(&e->value,e->attr,&literal))return false;}
 }return e==0;}
#include "offline_locker.inc"
#include "smartlist_locker.inc"

// Local playlists enter the collection backend through the browser's
// candidate-key filter, rather than the collection-wide query wrappers.
typedef uintptr_t(*PlaylistFilter)(void*,Expr*,void*,void*,void*,void*,void*);
static PlaylistFilter originalPlaylistFilter;
static uintptr_t scopedPlaylistFilter(void*database,Expr*expr,void*order,void*input,
                                      void*matches,void*work,void*options){
 void*previous=offlineLockerDatabase;
 offlineLockerDatabase=database;
 uintptr_t result=originalPlaylistFilter(database,expr,order,input,matches,work,options);
 offlineLockerDatabase=previous;
 return result;
}

static bool usesOfflineLocker(const Expr*expr){
 for(unsigned depth=0;expr&&depth<512;depth++,expr=expr->hasNext?expr->next:0)
  if(offlineClauseKind(expr))return true;
 return false;
}

static void runQuery(Query fn,void*db,Expr*e,void*callback){bool needs=false;for(Expr*p=e;p;p=p->hasNext?p->next:0){if(p->value.tag==3&&(token((Str*)&p->value)||p->attr==bpmAttr||p->attr==20)){needs=true;break;}}
 if(!needs){fn(db,e,callback);return;}Expr copy;((void*(*)(Expr*,Expr*))(base+0x827600))(&copy,e);Context c=snapshot();if(resolveTree(&copy,&c))fn(db,&copy,callback);destroyExpr(&copy);}
static void runCollectionQuery(Query query,void*db,Expr*expr,void*callback){
 void*previous=offlineLockerDatabase;
 offlineLockerDatabase=db;
 runQuery(query,db,expr,callback);
 offlineLockerDatabase=previous;
}
static void queryHook(void*db,Expr*expr,void*callback){runCollectionQuery(originalQuery,db,expr,callback);}
static void keysHook(void*db,Expr*expr,void*callback){runCollectionQuery(originalKeys,db,expr,callback);}
static int countHook(void*db,Expr*e){
 Expr copy;
 ((void*(*)(Expr*,Expr*))(base+0x827600))(&copy,e);
 Context c=snapshot();
 void*previous=offlineLockerDatabase;
 offlineLockerDatabase=db;
 int n=resolveTree(&copy,&c)?originalCount(db,&copy):0;
 offlineLockerDatabase=previous;
 destroyExpr(&copy);
 return n;
}
typedef struct {void*manager;Str path;Context previous;bool used;
 bool locker;
 unsigned lockerVersion;
} Watched;
static Watched watched[32];static bool refreshing;static UINT_PTR timer;
static bool sameContext(Context*a,Context*b){if(!(a->valid==b->valid&&a->track==b->track&&a->source==b->source&&a->key==b->key&&a->currentKey==b->currentKey&&a->bpm==b->bpm&&a->currentBpm==b->currentBpm&&!strcmp(a->genre,b->genre)))return false;for(int i=0;i<EXTRA_MASTER_FIELDS;i++)if(strcmp(a->text[i],b->text[i]))return false;return true;}
static unsigned dynamicPath(void*manager,Str*path){
 void*item=0;
 ((void*(*)(void*,void**,Str*))(base+0x84c6c0))(manager,&item,path);
 void*smart=item?((void*(*)(void*,int,void*,void*,int))(base+0x2a339ee))(item,0,(void*)(base+0x21b72260),(void*)(base+0x21b72290),0):0;
 unsigned result=0;
 if(smart){
  Expr*expr=(Expr*)((char*)smart+0x168);
  if(scan(expr))result|=1;
  if(usesOfflineLocker(expr))result|=2;
 }
 if(item)((void(*)(void*))(base+0xcef510))(item);
 return result;
}
static void CALLBACK refreshTimer(HWND hwnd,UINT msg,UINT_PTR id,DWORD tick){
 if(refreshing)return;
 refreshing=true;
 Context now=snapshot();
 for(int i=0;i<32;i++){
  Watched*w=&watched[i];
  if(!w->used)continue;
  bool changed=!sameContext(&w->previous,&now);
  if(w->locker){
   unsigned version=offlineVersion();
   changed|=w->lockerVersion!=version;
   w->lockerVersion=version;
  }
  if(changed){
   w->previous=now;
   if(dynamicPath(w->manager,&w->path))originalRefresh(w->manager,&w->path);
  }
 }
 refreshing=false;
}
static void refreshHook(void*manager,Str*path){
 unsigned mode=GetCurrentThreadId()==*(DWORD*)((char*)manager+0xa8)?dynamicPath(manager,path):0;
 if(mode){
  int slot=-1;for(int i=0;i<32;i++){if(watched[i].used&&watched[i].manager==manager&&watched[i].path.len==path->len&&!memcmp(chars(&watched[i].path),chars(path),path->len)){slot=i;break;}if(!watched[i].used&&slot<0)slot=i;}
  if(slot>=0&&!watched[slot].used){Watched*w=&watched[slot];w->manager=manager;((void*(*)(Str*,Str*))(base+0x4ed310))(&w->path,path);w->previous=snapshot();w->used=true;}
  if(slot>=0){
   watched[slot].locker=(mode&2)!=0;
   if(watched[slot].locker)watched[slot].lockerVersion=offlineVersion();
  }
  if(!timer)timer=SetTimer(0,0,350,refreshTimer);
 }originalRefresh(manager,path);}
typedef struct {void*model;int attr;} ModelTag;
static ModelTag models[256];
static int modelAttr(void*model){for(int i=0;i<256;i++)if(models[i].model==model)return models[i].attr;return 0;}
static void* makeText(void**out,int attr){void*r=((void*(*)(void*,void**))(base+0xcb3670))(0,out);for(int i=0;i<256;i++)if(!models[i].model){models[i].model=*out;models[i].attr=attr;break;}return r;}
static void* textConstructor(void**out){return makeText(out,4);}
static void* keyConstructor(void**out){return makeText(out,20);}
static void(*stringSetter)(void*,Var*);
static bool(*stringGetter)(void*,Var*);
static void*(*stringDestructor)(void*,int);
static void* stringDestroy(void*obj,int flags){for(int i=0;i<256;i++)if(models[i].model==obj)models[i].model=0;return stringDestructor(obj,flags);}
static bool stringGet(void*obj,Var*out){bool ok=stringGetter(obj,out);int attr=modelAttr(obj);if(!ok||!attr)return ok;if(out->tag!=3)return false;Str*s=(Str*)out;int t=token(s);if(t)return attr==4?(t==1||t==4):(t==2||t==5);
 if(!s->len||s->len>80)return false;char text[81];memcpy(text,chars(s),s->len);text[s->len]=0;
 if(attr==4){char*end;float f=strtof(text,&end);return end!=text&&!*end&&isfinite(f);}
 Str literal=strview(text);Var key={0};key.tag=-1;ok=originalValue(&key,20,&literal);((void(*)(Var*))(base+0x82e960))(&key);return ok;}
static bool stringAccept(void*obj,Var*v){return v->tag==2||v->tag==3||v->tag==5;}
static void stringSet(void*obj,Var*v){if(v->tag==3){stringSetter(obj,v);return;}char value[80];
 if(v->tag==2){float f;memcpy(&f,v->data,4);snprintf(value,sizeof(value),"%.9g",f);}
 else if(v->tag==5){int key;memcpy(&key,v->data,4);int wheel[]={0,7,2,9,4,11,6,1,8,3,10,5,9,4,11,6,1,8,3,10,5,0,7,2};if(key<0||key>23)value[0]=0;else snprintf(value,sizeof(value),"%d%c",wheel[key]+1,key<12?'d':'m');}
 else return;Var text={0};Str s=strview(value);memcpy(&text,&s,32);text.tag=3;stringSetter(obj,&text);}
#include "smartlist_master_models.inc"
#include "smartlist_master_ui.inc"
#include "native_menu_show.inc"
#include "advanced_search.inc"
__declspec(dllexport) DWORD WINAPI EnableStage2(void*unused){
 logFile=CreateFileA(logPath,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 if(failures||!originalValue){logline("REFUSED: parser tests incomplete");CloseHandle(logFile);return 1;}
 findBindings();Context c=snapshot();char line[180];snprintf(line,sizeof(line),"Context valid=%d source=%d originalBPM=%.9g currentBPM=%.9g",c.valid,c.source,c.bpm,c.currentBpm);logline(line);
 originalQuery=hook(0xcf6330,8,queryHook);originalKeys=hook(0xcf6590,10,keysHook);originalCount=hook(0xcf51b0,10,countHook);
 if(!originalQuery||!originalKeys){logline("FAILED: query hooks");CloseHandle(logFile);return 2;}
 // Prove clone/resolve leaves the persistent token tree unchanged.
 Expr e,copy;parse("$BPM ~ [BPM] & $KEY ~ [KEY] & $GENRE == \"[GENRE]\"",&e);
 ((void*(*)(Expr*,Expr*))(base+0x827600))(&copy,&e);Context test={.valid=true,.bpm=128.4f,.key=21};strcpy(test.genre,"House");bool ok=resolveTree(&copy,&test)&&scan(&e)==3&&scan(&copy)==0;
 logline(ok?"CLONE/RESOLVE PASS: saved tokens retained; execution values typed":"CLONE/RESOLVE FAIL");dump(&copy);destroyExpr(&copy);destroyExpr(&e);
 if(!ok){CloseHandle(logFile);return 3;}
 stringSetter=vtableReplace(base+0x3242f60+7*8,stringSet);vtableReplace(base+0x3242f60+6*8,stringAccept);
 void*floatCtor=hook(0xca7a20,10,textConstructor);void*keyCtor=hook(0xca7b10,10,keyConstructor);
 logline(floatCtor&&keyCtor?"STAGE2 ACTIVE: native text editor + token AST + typed execution. Automatic refresh pending.":"FAILED: editor hooks");CloseHandle(logFile);return floatCtor&&keyCtor?0:4;
}
__declspec(dllexport) DWORD WINAPI BackendTests(void*unused){
 base=(uintptr_t)GetModuleHandleW(0);bpmAttr=4;genreAttr=10;originalValue=(ValueParse)(base+0xd021b0);findBindings();
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char *slash=strrchr(path,'\\');if(slash)slash[1]=0;snprintf(logPath,sizeof(logPath),"%sbackend-tests.txt",path);
 logFile=CreateFileA(logPath,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 originalCount=hook(0xcf51b0,10,countHook);
 const char *cases[]={"$BPM ~ [BPM]","$KEY ~ [KEY]","$GENRE == \"[GENRE]\"","$BPM ~ [CURRENT_BPM] & $KEY ~ [CURRENT_KEY]","$BPM ~ 128.4 & $KEY ~ \"1m\"","$BPM ~ [BPM] | $GENRE == \"House\""};
 for(int i=0;i<6;i++){Expr e,reload;Var saved={0};((Str*)&saved)->cap=15;saved.tag=3;
  bool ok=parse(cases[i],&e);int before=scan(&e);bool serialized=((bool(*)(Expr*,Str*))(base+0xd02560))(&e,(Str*)&saved);
  logline(cases[i]);logline(serialized?"SERIALIZE PASS":"SERIALIZE FAIL");if(serialized){logline(chars((Str*)&saved));ok=ok&&parse(chars((Str*)&saved),&reload);if(ok){ok=scan(&reload)==before;destroyExpr(&reload);}}
  logline(ok&&serialized?"ROUNDTRIP PASS":"ROUNDTRIP FAIL");if(!ok||!serialized)failures++;
  ((void(*)(Var*))(base+0x82e960))(&saved);destroyExpr(&e);
 }
 // The same getter used by the native Smart List preview obtains a retained collection reference.
 void*collection=0;((void*(*)(void*,void**))(base+0x84c7f0))((void*)(base+0x21d1da08),&collection);
 if(collection){void*db=*(void**)((char*)collection+0x178);Context actual=snapshot();char line[220];snprintf(line,sizeof(line),"Live context valid=%d master=%d bpm=%.9g genre=%s",actual.valid,actual.source,actual.bpm,actual.genre);logline(line);
  Expr e;parse("$BPM ~ [BPM] | $GENRE == \"House\"",&e);int matches=countHook(db,&e);snprintf(line,sizeof(line),"Live native count=%d (missing master must produce zero even with OR)",matches);logline(line);if(!actual.valid&&matches!=0)failures++;destroyExpr(&e);
  Context test={.valid=true,.bpm=128.4f,.key=21};strcpy(test.genre,"House");parse("$BPM ~ [BPM]",&e);resolveTree(&e,&test);int dynamic=originalCount(db,&e);destroyExpr(&e);parse("$BPM ~ 128.4",&e);int fixed=originalCount(db,&e);destroyExpr(&e);snprintf(line,sizeof(line),"Native BPM result comparison: dynamic=%d fixed=%d %s",dynamic,fixed,dynamic==fixed?"PASS":"FAIL");logline(line);if(dynamic!=fixed)failures++;
  parse("$KEY ~ [KEY]",&e);resolveTree(&e,&test);dynamic=originalCount(db,&e);destroyExpr(&e);parse("$KEY ~ \"1m\"",&e);fixed=originalCount(db,&e);destroyExpr(&e);snprintf(line,sizeof(line),"Native harmonic key result comparison: dynamic=%d fixed=%d %s",dynamic,fixed,dynamic==fixed?"PASS":"FAIL");logline(line);if(dynamic!=fixed)failures++;
  ((void(*)(void*))(base+0xcef510))(collection);
 }else {logline("Collection unavailable");failures++;}
 CloseHandle(logFile);return failures?1:0;
}
__declspec(dllexport) DWORD WINAPI ModelTests(void*unused){base=(uintptr_t)GetModuleHandleW(0);char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char *slash=strrchr(path,'\\');if(slash)slash[1]=0;snprintf(logPath,sizeof(logPath),"%smodel-tests.txt",path);logFile=CreateFileA(logPath,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 uintptr_t ctors[]={0xca7a20,0xca7b10};const char*tokens[]={"[BPM]","[KEY]"};int failed=0;
 for(int i=0;i<2;i++){void*model=0;((void*(*)(void**))(base+ctors[i]))(&model);if(!model){failed++;continue;}void**vt=*(void***)model;Var value={0};Str text=strview(tokens[i]);memcpy(&value,&text,32);value.tag=3;
  bool accepted=((bool(*)(void*,Var*))vt[6])(model,&value);if(accepted)((void(*)(void*,Var*))vt[7])(model,&value);
  Var readback={0};readback.tag=-1;bool read=((bool(*)(void*,Var*))vt[8])(model,&readback);bool ok=accepted&&read&&readback.tag==3&&((Str*)&readback)->len==text.len&&!memcmp(chars((Str*)&readback),chars(&text),text.len);
  logline(i==0?"Native BPM editor model":"Native key editor model");logline(ok?"SET/GET TOKEN PASS":"SET/GET TOKEN FAIL");if(!ok)failed++;
  ((void(*)(Var*))(base+0x82e960))(&readback);((void(*)(void*,int))vt[0])(model,1);
 }CloseHandle(logFile);return failed?1:0;}
__declspec(dllexport) DWORD WINAPI EnableRefresh(void*unused){base=(uintptr_t)GetModuleHandleW(0);bpmAttr=4;genreAttr=10;findBindings();originalRefresh=hook(0x8558f0,8,refreshHook);return originalRefresh?0:1;}
#include "ui_scaling.inc"
static int extensionFeatures(void){char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"TraktorExtensions.ini");int mask=GetPrivateProfileIntA("Features","SmartLists",1,path)?1:0;mask|=GetPrivateProfileIntA("Features","AdvancedSearch",0,path)?2:0;mask|=GetPrivateProfileIntA("Features","UiScaling",0,path)?4:0;return mask;}
__declspec(dllexport) DWORD WINAPI Install(void*unused){
 base=(uintptr_t)GetModuleHandleW(0);if(memcmp((void*)(base+0x227bf000),"TDYNPROBE1",10))return 1;bpmAttr=4;genreAttr=10;
 int features=extensionFeatures();originalValue=(ValueParse)(base+0xd021b0);
 if(features&1){
  uintptr_t addresses[]={0xd021b0,0xca7a20,0xca7b10,0x8558f0};
  for(unsigned i=0;i<sizeof(addresses)/sizeof(*addresses);i++)if(*(unsigned char*)(base+addresses[i])!=0x48)return 2;
  originalValue=hook(0xd021b0,8,valueHook);
  if(!originalValue)return 3;
  if(!installMasterModels()||!installMasterRows())return 4;
  originalRefresh=hook(0x8558f0,8,refreshHook);if(!originalRefresh)return 5;
 }
 if(features&3){
  if(!installOfflineLocker()||((features&1)&&!installSmartLocker()))return 9;
  static const unsigned char filterSignature[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
  if(memcmp((const void*)(base+0xcf4580),filterSignature,sizeof(filterSignature)))return 9;
  originalPlaylistFilter=hook(0xcf4580,sizeof(filterSignature),scopedPlaylistFilter);
  if(!originalPlaylistFilter)return 9;

  uintptr_t addresses[]={0xcf6330,0xcf6590,0xcf51b0};
  for(unsigned i=0;i<sizeof(addresses)/sizeof(*addresses);i++)if(*(unsigned char*)(base+addresses[i])!=0x48)return 2;
  originalQuery=hook(0xcf6330,8,queryHook);
  originalKeys=hook(0xcf6590,10,keysHook);
  originalCount=hook(0xcf51b0,10,countHook);
  if(!originalQuery||!originalKeys||!originalCount)return 3;
 }
 if((features&2)&&!installAdvancedSearch())return 6;if((features&4)&&!installScaleProbe())return 8;return 0;
}
#ifdef GENRE_OWNERSHIP_TESTS
#include "../tools/native_genre_ownership.inc"
#include "../tools/native_master_text_tests.inc"
#include "../tools/native_advanced_tests.inc"
#include "../tools/native_advanced_master_tests.inc"
#endif
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,void*reserved) {if(reason==DLL_PROCESS_ATTACH){module=h;DisableThreadLibraryCalls(h);}return TRUE;}

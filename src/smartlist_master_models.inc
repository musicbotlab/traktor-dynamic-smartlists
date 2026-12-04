// Keep the native value-model classes and their control bindings. Only saved
// dynamic values live outside the typed model until query evaluation.
typedef struct {void *obj; int mode;} MasterModel;
static MasterModel masterModels[1024];
static uintptr_t modelTables[]={0x3242f60,0x3243020,0x3243340};
static void *modelOriginals[3][11];
static int nativeModelKind(void *obj){uintptr_t v=*(uintptr_t*)obj;for(int i=0;i<3;i++)if(v==base+modelTables[i])return i;return -1;}
static MasterModel *masterModel(void *obj,bool create){MasterModel *freeSlot=0;for(int i=0;i<1024;i++){if(masterModels[i].obj==obj)return masterModels+i;if(!masterModels[i].obj&&!freeSlot)freeSlot=masterModels+i;}if(create&&freeSlot){freeSlot->obj=obj;return freeSlot;}return 0;}
static bool modelTokenAllowed(int kind,int t){return kind==0?t==3:kind==1?(t==1||t==4):(t==2||t==5);}
static bool legacyModelValue(int kind,Var *v,Var *typed){if(kind<=0||v->tag!=3)return false;typed->tag=-1;return originalValue(typed,kind==1?4:20,(Str*)v);}
static void *masterModelDestroy(void *obj,int flags){int k=nativeModelKind(obj);MasterModel *m=masterModel(obj,false);if(m)memset(m,0,sizeof(*m));return ((void*(*)(void*,int))modelOriginals[k][0])(obj,flags);}
static bool masterModelAccept(void *obj,Var *v){int k=nativeModelKind(obj);int t=v->tag==3?token((Str*)v):0;if(t&&modelTokenAllowed(k,t))return true;Var typed={0};bool legacy=legacyModelValue(k,v,&typed);if(k>0&&v->tag==3)((void(*)(Var*))(base+0x82e960))(&typed);return legacy||((bool(*)(void*,Var*))modelOriginals[k][6])(obj,v);}
static void masterModelSet(void *obj,Var *v){
 int k=nativeModelKind(obj);int t=v->tag==3?token((Str*)v):0;
 MasterModel *m=masterModel(obj,t&&modelTokenAllowed(k,t));
 if(t&&modelTokenAllowed(k,t)&&m){m->mode=t;if(k==0)((void(*)(void*,Var*))modelOriginals[k][7])(obj,v);else ((void(*)(void*))modelOriginals[k][4])(obj);return;}
 if(m)m->mode=0;
 if(k>0&&v->tag==3){Var typed={0};if(legacyModelValue(k,v,&typed))((void(*)(void*,Var*))modelOriginals[k][7])(obj,&typed);else ((void(*)(void*))modelOriginals[k][4])(obj);((void(*)(Var*))(base+0x82e960))(&typed);return;}
 ((void(*)(void*,Var*))modelOriginals[k][7])(obj,v);
}
static bool masterModelGet(void *obj,Var *out){
 int k=nativeModelKind(obj);MasterModel *m=masterModel(obj,false);
 if(m&&m->mode){const char *names[]={"","[BPM]","[KEY]","[GENRE]","[CURRENT_BPM]","[CURRENT_KEY]"};Str s=strview(names[m->mode]);((void(*)(Var*,Str*))(base+0xca26f0))(out,&s);return true;}
 return ((bool(*)(void*,Var*))modelOriginals[k][8])(obj,out);
}
static void masterModelTransfer(void *obj,void *old){
 int k=nativeModelKind(obj);MasterModel *m=masterModel(old,false);
 if(m&&m->mode&&modelTokenAllowed(k,m->mode)){Var v={0};v.tag=-1;masterModelGet(old,&v);masterModelSet(obj,&v);((void(*)(Var*))(base+0x82e960))(&v);return;}
 ((void(*)(void*,void*))modelOriginals[k][10])(obj,old);
}
static bool installMasterModels(void){
 for(int k=0;k<3;k++)for(int i=0;i<11;i++)modelOriginals[k][i]=*(void**)(base+modelTables[k]+i*8);
 for(int k=0;k<3;k++){
  if(!vtableReplace(base+modelTables[k],masterModelDestroy))return false;
  vtableReplace(base+modelTables[k]+6*8,masterModelAccept);
  vtableReplace(base+modelTables[k]+7*8,masterModelSet);
  vtableReplace(base+modelTables[k]+8*8,masterModelGet);
  vtableReplace(base+modelTables[k]+10*8,masterModelTransfer);
 }
 return true;
}
// Explicitly invoked after startup in the isolated process. Constructors and
// variants are native; no collection, profile or UI object is edited.
__declspec(dllexport) DWORD WINAPI MasterRegressionTests(void *unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"master-model-tests.txt");
 HANDLE report=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(report==INVALID_HANDLE_VALUE)return 2;
 int failed=0;uintptr_t ctors[]={0xca7a20,0xca7b10};const char*names[]={"[BPM]","[KEY]","[CURRENT_BPM]","[CURRENT_KEY]"};
 for(int k=0;k<2;k++){
  void*obj=0;((void*(*)(void**))(base+ctors[k]))(&obj);bool ok=obj&&nativeModelKind(obj)==k+1;
  if(obj){
   Var fixed={0};fixed.tag=-1;if(!k)replaceFloat(&fixed,128.4f);else{((void*(*)(void*,int,int))(base+0x5dd9d0))(fixed.data,21,2);fixed.tag=5;}
   masterModelSet(obj,&fixed);Var out={0};out.tag=-1;ok=ok&&masterModelGet(obj,&out)&&out.tag==fixed.tag&&!memcmp(out.data,fixed.data,k?8:4);((void(*)(Var*))(base+0x82e960))(&out);
   for(int j=k;j<4;j+=2){Str text=strview(names[j]);Var dynamic={0};memcpy(&dynamic,&text,32);dynamic.tag=3;ok=ok&&masterModelAccept(obj,&dynamic);masterModelSet(obj,&dynamic);out.tag=-1;ok=ok&&masterModelGet(obj,&out)&&out.tag==3&&token((Str*)&out)==j+1+(j>=2?1:0);((void(*)(Var*))(base+0x82e960))(&out);}
   masterModelSet(obj,&fixed);out.tag=-1;ok=ok&&masterModelGet(obj,&out)&&out.tag==fixed.tag;((void(*)(Var*))(base+0x82e960))(&out);
   Str legacy=strview(k?"1m":"128.4");Var old={0};memcpy(&old,&legacy,32);old.tag=3;ok=ok&&masterModelAccept(obj,&old);masterModelSet(obj,&old);out.tag=-1;ok=ok&&masterModelGet(obj,&out)&&out.tag==fixed.tag;((void(*)(Var*))(base+0x82e960))(&out);
   ((void(*)(Var*))(base+0x82e960))(&fixed);masterModelDestroy(obj,1);
  }
  char line[180];snprintf(line,sizeof(line),"%s: native class, fixed value, original/current tokens, fixed reset, legacy value: %s\r\n",k?"Key":"BPM",ok?"PASS":"FAIL");DWORD written;WriteFile(report,line,(DWORD)strlen(line),&written,0);if(!ok)failed++;
 }
 CloseHandle(report);return failed?3:0;
}

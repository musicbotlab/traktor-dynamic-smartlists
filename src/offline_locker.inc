#include <stddef.h>
#include <limits.h>
enum { offlineLockerAttribute=0x4c };
typedef struct LockerNode LockerNode;
struct LockerNode {
 LockerNode *left,*parent,*right;
 unsigned char color,nil,pad[2];
 unsigned key;
};
typedef struct { LockerNode*head; size_t count; } LockerKeys;
_Static_assert(sizeof(LockerNode)==0x20 && offsetof(LockerNode,key)==0x1c,"native entry-key tree");
static void(*originalLockerLeaf)(void*,Expr*,LockerKeys*,LockerKeys*);
static _Thread_local void*offlineLockerDatabase;
typedef struct {
 long long ids[8192];
 size_t count;
 bool ready;
} LockerSnapshot;
static SRWLOCK offlineSnapshotLock=SRWLOCK_INIT;
static LockerSnapshot offlineSnapshot;
static ULONGLONG offlineSnapshotTime;
static unsigned offlineSnapshotVersion;

static int offlineClauseKind(const Expr*clause){
 if(clause->attr==offlineLockerAttribute){
  if(clause->value.tag!=0||clause->op!=0)return 0;
  return clause->value.data[0]?1:2;
 }
 if(clause->value.tag!=3)return 0;
 const Str*value=(const Str*)&clause->value;
 const char*text=chars(value);
 if(value->len==sizeof("[OFFLINE_LOCKER_IN]")-1&&!memcmp(text,"[OFFLINE_LOCKER_IN]",value->len))return 1;
 if(value->len==sizeof("[OFFLINE_LOCKER_OUT]")-1&&!memcmp(text,"[OFFLINE_LOCKER_OUT]",value->len))return 2;
 return 0;
}

static bool decimalFolder(const wchar_t*name){
 if(!*name)return false;
 for(;*name;name++)if(*name<L'0'||*name>L'9')return false;
 return true;
}

// The SDK stores one locker database per Beatport account. Never guess at
// membership when two signed-in account caches could supply different answers.
static bool offlineDatabasePath(wchar_t*out,size_t capacity){
 wchar_t root[1800],glob[2048],candidate[2048];
 DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",root,1800);
 if(!n||n>=1800)return false;
 _snwprintf(glob,2048,L"%ls\\Native Instruments\\Traktor\\Streaming\\Beatport\\*",root);
 WIN32_FIND_DATAW data;
 HANDLE find=FindFirstFileW(glob,&data);
 if(find==INVALID_HANDLE_VALUE)return false;
 unsigned count=0;
 do{
  if(!(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||!decimalFolder(data.cFileName))continue;
  int size=_snwprintf(candidate,2048,L"%ls\\Native Instruments\\Traktor\\Streaming\\Beatport\\%ls\\sqlite3.db",root,data.cFileName);
  if(size<0||size>=2048)continue;
  DWORD attrs=GetFileAttributesW(candidate);
  if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_DIRECTORY))continue;
  if(++count>1)break;
  if((size_t)size>=capacity){count=0;break;}
  memcpy(out,candidate,(size+1)*sizeof(*out));
 }while(FindNextFileW(find,&data));
 FindClose(find);
 return count==1;
}

static bool readOfflineSnapshot(LockerSnapshot*s){
 wchar_t path[2048];char utf8[8192];
 if(!offlineDatabasePath(path,2048)||!WideCharToMultiByte(CP_UTF8,0,path,-1,utf8,sizeof(utf8),0,0))return false;
 HMODULE sqlite=GetModuleHandleW(L"winsqlite3.dll");
 if(!sqlite)sqlite=LoadLibraryExW(L"winsqlite3.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!sqlite)return false;
 int(*openDb)(const char*,void**,int,const char*)=(void*)GetProcAddress(sqlite,"sqlite3_open_v2");
 int(*closeDb)(void*)=(void*)GetProcAddress(sqlite,"sqlite3_close");
 int(*prepare)(void*,const char*,int,void**,const char**)=(void*)GetProcAddress(sqlite,"sqlite3_prepare_v2");
 int(*step)(void*)=(void*)GetProcAddress(sqlite,"sqlite3_step");
 long long(*integerColumn)(void*,int)=(void*)GetProcAddress(sqlite,"sqlite3_column_int64");
 int(*finalize)(void*)=(void*)GetProcAddress(sqlite,"sqlite3_finalize");
 if(!openDb||!closeDb||!prepare||!step||!integerColumn||!finalize)return false;
 void*database=0,*stmt=0;
 bool ok=false;
 if(openDb(utf8,&database,1,0)==0&&
    prepare(database,"SELECT CAST(id AS INTEGER) FROM track_locker ORDER BY 1",-1,&stmt,0)==0){
  int status;
  while((status=step(stmt))==100&&s->count<sizeof(s->ids)/sizeof(s->ids[0])){
   long long id=integerColumn(stmt,0);
   if(id<=0)break;
   s->ids[s->count++]=id;
  }
  ok=status==101;
 }
 if(stmt)finalize(stmt);
 if(database)closeDb(database);
 return ok;
}

static void updateOfflineSnapshot(void){
 ULONGLONG now=GetTickCount64();
 AcquireSRWLockExclusive(&offlineSnapshotLock);
 if(!offlineSnapshotTime||now-offlineSnapshotTime>=1000){
  offlineSnapshotTime=now;
  LockerSnapshot fresh;
  fresh.count=0;
  fresh.ready=readOfflineSnapshot(&fresh);
  if(fresh.ready!=offlineSnapshot.ready||
     (fresh.ready&&(fresh.count!=offlineSnapshot.count||
      memcmp(fresh.ids,offlineSnapshot.ids,fresh.count*sizeof(fresh.ids[0]))))){
   offlineSnapshot.ready=fresh.ready;
   offlineSnapshot.count=fresh.count;
   memcpy(offlineSnapshot.ids,fresh.ids,fresh.count*sizeof(fresh.ids[0]));
   offlineSnapshotVersion++;
  }
 }
 ReleaseSRWLockExclusive(&offlineSnapshotLock);
}

static unsigned offlineVersion(void){
 updateOfflineSnapshot();
 AcquireSRWLockShared(&offlineSnapshotLock);
 unsigned version=offlineSnapshotVersion;
 ReleaseSRWLockShared(&offlineSnapshotLock);
 return version;
}

static void visitKeys(LockerNode*node,LockerNode*head,unsigned*keys,size_t*length){
 if(node==head)return;
 visitKeys(node->left,head,keys,length);
 keys[(*length)++]=node->key;
 visitKeys(node->right,head,keys,length);
}

static LockerNode* newLockerNode(LockerNode*head,LockerNode*parent,
                                const unsigned*keys,size_t count,unsigned depth,unsigned redDepth){
 if(!count)return head;
 size_t middle=count/2;
 LockerNode* node=((void*(*)(size_t))(base+0x2a2b9b0))(sizeof(*node));
 *node=(LockerNode){.parent=parent,.color=depth==redDepth?0:1,.key=keys[middle]};
 node->left=newLockerNode(head,node,keys,middle,depth+1,redDepth);
 node->right=newLockerNode(head,node,keys+middle+1,count-middle-1,depth+1,redDepth);
 return node;
}

static void freeLockerNodes(LockerNode*node,LockerNode*head){
 if(node==head)return;
 freeLockerNodes(node->left,head);
 freeLockerNodes(node->right,head);
 ((void(*)(void*,size_t))(base+0x2a2b9f4))(node,sizeof(*node));
}

static void mergeLockerKeys(LockerKeys*result,const unsigned*keys,size_t count){
 if(!count)return;
 unsigned*old=malloc(result->count*sizeof(*old));
 unsigned*merged=malloc((result->count+count)*sizeof(*merged));
 if((!old&&result->count)||!merged){free(old);free(merged);return;}
 size_t oldCount=0;
 visitKeys(result->head->parent,result->head,old,&oldCount);
 size_t a=0,b=0,length=0;
 while(a<oldCount||b<count){
  unsigned key;
  if(b==count||(a<oldCount&&old[a]<keys[b]))key=old[a++];
  else key=keys[b++];
  if(!length||merged[length-1]!=key)merged[length++]=key;
 }
 unsigned redDepth=0;
 for(size_t level=length+1;level>1;level/=2)redDepth++;
 LockerNode*head=result->head;
 LockerNode*root=newLockerNode(head,head,merged,length,0,redDepth);
 freeLockerNodes(head->parent,head);
 head->parent=root;
 head->left=root;
 while(head->left->left!=head)head->left=head->left->left;
 head->right=root;
 while(head->right->right!=head)head->right=head->right->right;
 result->count=length;
 free(merged);
 free(old);
}

static bool entryInSnapshot(const LockerSnapshot*s,long long id){
 size_t left=0,right=s->count;
 while(left<right){
  size_t middle=left+(right-left)/2;
  if(s->ids[middle]<id)left=middle+1;else right=middle;
 }
 return left<s->count&&s->ids[left]==id;
}

static long long beatportLocationId(void*item){
 if(!item)return 0;
 uintptr_t registry=*(uintptr_t*)(base+0x21d1da08+0x10);
 if(!registry)return 0;
 uintptr_t begin=*(uintptr_t*)(registry+8),end=*(uintptr_t*)(registry+0x10);
 unsigned index=*(unsigned*)((char*)item+0x10);
 if(!index||!begin||end<begin||index>=(end-begin)/0x30)return 0;
 const char*record=(const char*)(begin+(size_t)index*0x30);
 if(record[0x20]!=2)return 0;
 const Str*uri=(const Str*)record;
 static const char scheme[]="beatport://tracks/";
 if(uri->len<=sizeof(scheme)-1||uri->len>48||uri->cap<uri->len)return 0;
 const char*address=chars(uri);
 if(memcmp(address,scheme,sizeof(scheme)-1))return 0;
 long long id=0;
 for(size_t i=sizeof(scheme)-1;i<uri->len;i++){
  if(address[i]<'0'||address[i]>'9'||id>(LLONG_MAX-9)/10)return 0;
  id=id*10+(address[i]-'0');
 }
 return id;
}

static void collectLockerKeys(LockerNode*node,LockerNode*head,bool inLocker,const LockerSnapshot*s,unsigned*keys,size_t*count){
 if(node==head)return;
 collectLockerKeys(node->left,head,inLocker,s,keys,count);
 void*item=*(void**)((char*)node+0x28);
 long long id=beatportLocationId(item);
 if(id>0&&entryInSnapshot(s,id)==inLocker)
  keys[(*count)++]=*(unsigned*)((char*)node+0x20);
 collectLockerKeys(node->right,head,inLocker,s,keys,count);
}

static void offlineLockerLeaf(void*backend,Expr*clause,LockerKeys*matched,LockerKeys*rejected){
 int selected=offlineClauseKind(clause);
 if(!selected){originalLockerLeaf(backend,clause,matched,rejected);return;}
 void*db=offlineLockerDatabase;
 if(!db||backend!=*(void**)((char*)db+0x48)||!matched)return;
 LockerKeys entries=*(LockerKeys*)((char*)db+0x50);
 if(!entries.head||!entries.count||entries.count>1000000)return;
 unsigned*keys=malloc(entries.count*sizeof(*keys));
 if(!keys)return;
 size_t length=0;
 updateOfflineSnapshot();
 AcquireSRWLockShared(&offlineSnapshotLock);
 if(offlineSnapshot.ready)collectLockerKeys(entries.head->parent,entries.head,selected==1,&offlineSnapshot,keys,&length);
 ReleaseSRWLockShared(&offlineSnapshotLock);
 mergeLockerKeys(matched,keys,length);
 free(keys);
}

static bool installOfflineLocker(void){
 if(*(uintptr_t*)(base+0x31d7ed0+5*8)!=base+0x883f00)return false;
 originalLockerLeaf=vtableReplace(base+0x31d7ed0+5*8,offlineLockerLeaf);
 return originalLockerLeaf!=0;
}

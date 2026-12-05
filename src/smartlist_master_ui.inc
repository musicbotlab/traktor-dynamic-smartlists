#include "smartlist_master_controls.h"
typedef struct {void **vt;int unused,status;const unsigned char *bytes;size_t len,pos;} MasterInput;
static intptr_t masterRead(MasterInput*i,void*out,size_t n){size_t left=i->len-i->pos;if(n>left){n=left;i->status=3;}memcpy(out,i->bytes+i->pos,n);i->pos+=n;return n;}
static intptr_t masterNop(void *a,...){return 0;}
typedef struct {void **vt;void *row;int rect[4][4];bool haveRects,attached,wasMaster,visible[4];void *valueModel;int attribute;bool fieldPending;} MasterRow;
static MasterRow masterRows[128];
static UINT_PTR masterFieldTimer;
static void (*originalFieldChanged)(void*);
static void *(*originalRowCtor)(void*,void*,void*);
static void *(*originalRowDestroy)(void*,int);
static void (*originalRowLayout)(void*);
static bool (*originalRowLoad)(void*,void*);
static MasterRow *masterRow(void *row,bool create){MasterRow*freeSlot=0;for(int i=0;i<128;i++){if(masterRows[i].row==row)return masterRows+i;if(!masterRows[i].row&&!freeSlot)freeSlot=masterRows+i;}if(create&&freeSlot){freeSlot->row=row;return freeSlot;}return 0;}
static void *rowControl(void *row,int id){return ((void*(*)(void*,int))(base+0x1e0fea0))(row,id);}
static void controlBool(void*c,int slot,bool b){if(c)((void(*)(void*,bool))(*(uintptr_t**)c)[slot])(c,b);}
static void controlRect(void*c,int *r){if(c)((void(*)(void*,int*))(*(uintptr_t**)c)[8])(c,r);}
static int rowAttribute(void *row){
 uintptr_t vm=ptr((uintptr_t)row+0x298);if(!vm)return 0;
 void *property=(void*)(vm+0x10);void*selected=((void*(*)(void*))(*(uintptr_t**)property)[3])(property);
 struct{int index;bool valid;unsigned char pad[3];} choice={0};
 ((void*(*)(void*,void*))(*(uintptr_t**)selected)[2])(selected,&choice);
 uintptr_t begin=ptr(vm+0x20),end=ptr(vm+0x28);
 if(!choice.valid||choice.index<0||choice.index>100||begin+(choice.index+1)*0x68>end)return 0;
 return integer(ptr(begin+choice.index*0x68+0x48)+8);
}
static void *rowValue(void *row){uintptr_t vm=ptr((uintptr_t)row+0x298);return vm?((void*(*)(void*))(base+0xcc13e0))((void*)vm):0;}
static bool textMaster(void *model,int attr){Var v={0};v.tag=-1;bool ok=((bool(*)(void*,Var*))(*(uintptr_t**)model)[8])(model,&v);bool dynamic=ok&&v.tag==3&&token((Str*)&v)==masterFieldToken(attr);((void(*)(Var*))(base+0x82e960))(&v);return dynamic;}
static bool rowSupportsMaster(int attr,void*model){
 if(!model)return false;
 if(attr==4)return nativeModelKind(model)==1;
 if(attr==20)return nativeModelKind(model)==2;
 // Text rows use native autocomplete models as well as plain string models.
 return masterFieldToken(attr)>=3;
}
static void retargetTextMaster(void*model,int attr){
 Var v={0};v.tag=-1;bool ok=((bool(*)(void*,Var*))(*(uintptr_t**)model)[8])(model,&v);
 int t=ok&&v.tag==3?token((Str*)&v):0;
 if((t==3||t>=6)&&t!=masterFieldToken(attr)){
  Var target={0};target.tag=-1;replaceStringCopy(&target,tokenName(masterFieldToken(attr)));
  ((void(*)(void*,Var*))(*(uintptr_t**)model)[7])(model,&target);
  ((void(*)(Var*))(base+0x82e960))(&target);
 }
 ((void(*)(Var*))(base+0x82e960))(&v);
}
static void clearTextMaster(void*model){
 Var old={0};old.tag=-1;bool read=((bool(*)(void*,Var*))(*(uintptr_t**)model)[8])(model,&old);
 if(read&&old.tag==3&&token((Str*)&old)){Var empty={0};empty.tag=-1;replaceStringCopy(&empty,"");((void(*)(void*,Var*))(*(uintptr_t**)model)[7])(model,&empty);((void(*)(Var*))(base+0x82e960))(&empty);}
 ((void(*)(Var*))(base+0x82e960))(&old);
}
static void masterRowLayout(void *row){
 MasterRow*r=masterRow(row,false);int ids[]={3,4,6,5};
 if(r&&r->haveRects)for(int i=0;i<4;i++)controlRect(rowControl(row,ids[i]),r->rect[i]);
 originalRowLayout(row);
 if(!r)return;
 for(int i=0;i<4;i++){void*c=rowControl(row,ids[i]);if(c)memcpy(r->rect[i],(char*)c+0x48,16);}r->haveRects=true;
 int attr=rowAttribute(row);void *model=rowValue(row);int kind=model?nativeModelKind(model):-1;
 if(model!=r->valueModel){r->valueModel=model;r->wasMaster=false;}
 bool supported=rowSupportsMaster(attr,model);
 void *check=rowControl(row,9001),*blank=rowControl(row,9002),*source=rowControl(row,9003);controlBool(check,12,supported);
 MasterModel*m=model?masterModel(model,false):0;
 // A checked text rule follows a change to another supported text field.
 int previousAttribute=r->attribute;r->attribute=attr;
 if(previousAttribute&&previousAttribute!=attr&&supported&&masterFieldToken(attr)>=3)retargetTextMaster(model,attr);
 if(previousAttribute&&previousAttribute!=attr&&!supported&&model)clearTextMaster(model);
 bool checked=supported&&(masterFieldToken(attr)>=3?textMaster(model,attr):(m&&m->mode));
 if(check)((void(*)(void*,int))(base+0x1e02ea0))(check,checked?1:0);
 if(!supported){int empty[4]={0};controlBool(source,12,false);controlRect(source,empty);controlBool(blank,12,false);if(r->wasMaster){for(int i=0;i<4;i++)controlBool(rowControl(row,ids[i]),12,r->visible[i]);r->wasMaster=false;}if(m&&m->mode){m->mode=0;((void(*)(void*))modelOriginals[kind][4])(model);}return;}
 int left=r->rect[0][0],right=r->rect[0][2]>r->rect[1][2]?r->rect[0][2]:r->rect[1][2];
 const int masterWidth=80;
 int edge=right-masterWidth;if(edge<left+50)edge=left+50;
 for(int i=0;i<2;i++){int rect[4];memcpy(rect,r->rect[i],16);if(rect[0]>edge)rect[0]-=masterWidth;rect[2]-=masterWidth;if(rect[2]<rect[0]+10)rect[2]=rect[0]+10;controlRect(rowControl(row,ids[i]),rect);}
 int checkbox[4]={edge+8,r->rect[0][1],right,r->rect[0][3]};controlRect(check,checkbox);
 bool chooseSource=checked&&(attr==4||attr==20);
 int overlay[4]={left,r->rect[0][1],edge,r->rect[0][3]},empty[4]={0};
 controlRect(blank,checked&&!chooseSource?overlay:empty);controlRect(source,chooseSource?overlay:empty);
 controlBool(source,12,chooseSource);
 // Use the same popup styling routine as the native operator dropdown.
 // It derives the popup width from this control's current width (minus native padding).
 if(chooseSource&&source){((void(*)(void*,int))(base+0xb93220))(row,9003);((void(*)(void*,int))(base+0x1e02ea0))(source,m->mode==4||m->mode==5?1:0);Str caption=strview(m->mode==4||m->mode==5?"Current":"Original");((void(*)(void*,Str*))(base+0x1e04dc0))(source,&caption);}
 if(blank){*((unsigned char*)blank+0x55e)=1;*((unsigned char*)blank+0x55f)=1;controlBool(blank,11,false);controlBool(blank,12,checked&&!chooseSource);}
 // Disabling ButtonMenu changes its selected-item state. Preserve the native
 // control untouched and hide it beneath our separate overlay instead.
 if(checked&&!r->wasMaster)for(int i=0;i<4;i++){void*c=rowControl(row,ids[i]);r->visible[i]=c&&*((unsigned char*)c+0x95);}
 if(checked)for(int i=0;i<4;i++){void*c=rowControl(row,ids[i]);int empty[4]={0};controlBool(c,12,false);controlRect(c,empty);}
 else if(r->wasMaster)for(int i=0;i<4;i++)controlBool(rowControl(row,ids[i]),12,r->visible[i]);
 r->wasMaster=checked;
}
static unsigned char masterRowEvent(void *listener,int id,int kind,void *value){
 MasterRow*r=listener;if((id!=9001&&id!=9003)||kind!=0x186a1||!r->row)return 0;
 void *model=rowValue(r->row);int attr=rowAttribute(r->row);if(!model)return 0;
 int mk=nativeModelKind(model);if(!rowSupportsMaster(attr,model))return 0;
 if(id==9003){
  if((attr!=4&&attr!=20)||!value)return 0;MasterModel*m=masterModel(model,false);if(!m||!m->mode)return 0;
  int selection=integer((uintptr_t)value+0x10);if(selection<0||selection>1)return 0;
  m->mode=selection?(attr==4?4:5):(attr==4?1:2);
  ((void(*)(void*))(base+0x594d00))((char*)model+0x518);masterRowLayout(r->row);return 1;
 }
 if(masterFieldToken(attr)>=3){Str s=strview(textMaster(model,attr)?"":tokenName(masterFieldToken(attr)));Var v={0};memcpy(&v,&s,32);v.tag=3;((void(*)(void*,Var*))(*(uintptr_t**)model)[7])(model,&v);masterRowLayout(r->row);return 1;}
 MasterModel*m=masterModel(model,true);if(!m)return 0;
 if(m->mode){m->mode=0;if(mk==0){Str empty=strview("");Var v={0};memcpy(&v,&empty,32);v.tag=3;((void(*)(void*,Var*))modelOriginals[mk][7])(model,&v);}}
 else m->mode=attr==4?1:2;
 ((void(*)(void*))(base+0x594d00))((char*)model+0x518);
 masterRowLayout(r->row);return 1;
}
static bool appendMasterControl(void *row,const unsigned char *bytes,size_t len){
 void *ioVt[16];for(int i=0;i<16;i++)ioVt[i]=masterNop;ioVt[2]=masterRead;
 MasterInput input={.vt=ioVt,.status=1,.bytes=bytes,.len=len};struct{void*vt;MasterInput*io;int little;}reader={0,&input,1};
 ((void(*)(void*,void*,bool))(base+0x1e172a0))(row,&reader,false);
 return input.pos==len&&input.status==1;
}
static bool masterRowLoad(void *row,void *reader){
 bool loaded=originalRowLoad(row,reader);if(!loaded)return false;
 if(!masterRow(row,true))return true;
 appendMasterControl(row,masterControl0,sizeof(masterControl0));appendMasterControl(row,masterControl1,sizeof(masterControl1));appendMasterControl(row,masterControl2,sizeof(masterControl2));return true;
}
static void *masterRowCtor(void *row,void *vm,void *provider){
 void*result=originalRowCtor(row,vm,provider);MasterRow*r=masterRow(row,false);
 if(r){static void*events[]={masterRowEvent};r->vt=events;void*c=rowControl(row,9001);if(c){((void(*)(void*,void*))(*(uintptr_t**)c)[0xe8/8])(c,r);r->attached=true;}
  c=rowControl(row,9003);if(c){
   void*menu=(char*)c+0x1e0;((void(*)(void*,int))(*(uintptr_t**)menu)[5])(menu,9003);
   const char*labels[]={"Original","Current"};for(int i=0;i<2;i++){int index=((int(*)(void*))(base+0x1e0d510))(menu);((bool(*)(void*,int,const char*,void*))(base+0x1e19420))(menu,index,labels[i],0);}
   ((void(*)(void*,void*))(*(uintptr_t**)c)[0xe8/8])(c,r);
  }masterRowLayout(row);}return result;
}
static void *masterRowDestroy(void *row,int flags){MasterRow*r=masterRow(row,false);void*result=originalRowDestroy(row,flags);if(r)memset(r,0,sizeof(*r));return result;}
static void CALLBACK masterFieldRefresh(HWND hwnd,UINT message,UINT_PTR id,DWORD tick){
 KillTimer(0,id);masterFieldTimer=0;
 for(int i=0;i<128;i++){MasterRow*r=masterRows+i;if(r->row&&r->fieldPending){r->fieldPending=false;masterRowLayout(r->row);}}
}
static void masterFieldChanged(void*listener){
 // The native selected-field subscription only restores focus. Its separate
 // value-model-change subscription performs layout, and does not fire when
 // two fields reuse the same editor model. Wait until both notifications have
 // settled before resolving the selected attribute and current value model.
 originalFieldChanged(listener);
 MasterRow*r=masterRow(*(void**)((char*)listener+8),false);if(!r)return;
 r->fieldPending=true;if(!masterFieldTimer)masterFieldTimer=SetTimer(0,0,10,masterFieldRefresh);
}
static bool installMasterRows(void){
 if(*(uintptr_t*)(base+0x32079c0+0x10)!=base+0xad2150)return false;
 if(*(uintptr_t*)(base+0x3205df0+0x130)!=base+0x1e16ba0)return false;
 originalRowLoad=vtableReplace(base+0x3205df0+0x130,masterRowLoad);
 originalRowLayout=hook(0xae4190,10,masterRowLayout);
 originalRowCtor=hook(0xacd900,8,masterRowCtor);
 originalRowDestroy=hook(0xad19c0,10,masterRowDestroy);
 originalFieldChanged=vtableReplace(base+0x32079c0+0x10,masterFieldChanged);
 return originalRowLoad&&originalRowLayout&&originalRowCtor&&originalRowDestroy&&originalFieldChanged;
}
__declspec(dllexport) DWORD WINAPI MasterDiagnostics(void *unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"master-ui-diagnostics.txt");FILE*f=fopen(path,"w");if(!f)return 2;
 for(int i=0;i<128;i++){MasterRow*r=masterRows+i;if(!r->row)continue;void*model=rowValue(r->row);fprintf(f,"row=%p attr=%d modelVT=%llx kind=%d\n",r->row,rowAttribute(r->row),(unsigned long long)(*(uintptr_t*)model-base),nativeModelKind(model));int ids[]={3,4,5,6,9001,9002};for(int j=0;j<6;j++){void*c=rowControl(r->row,ids[j]);if(!c)continue;uintptr_t*vt=*(uintptr_t**)c;fprintf(f," control=%d vt=%llx bool11=%llx bool12=%llx rect=%d,%d,%d,%d flags=",ids[j],(unsigned long long)((uintptr_t)vt-base),(unsigned long long)(vt[11]-base),(unsigned long long)(vt[12]-base),integer((uintptr_t)c+0x48),integer((uintptr_t)c+0x4c),integer((uintptr_t)c+0x50),integer((uintptr_t)c+0x54));for(int b=8;b<24;b++)fprintf(f,"%02x",((unsigned char*)c)[b]);fprintf(f,"\n");}}
 fclose(f);return 0;
}

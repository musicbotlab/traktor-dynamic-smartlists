
#include <stddef.h>

enum { smartListAnalyzedField=0x1a };

typedef struct {
 Str token, label;
 int attribute, valueType;
 const int *operators, *operatorEnd, *operatorCapacity;
} LockerFieldDefinition;
_Static_assert(sizeof(LockerFieldDefinition)==0x60,"query field definition");

typedef struct {void *begin, *end, *capacity;} LockerFieldVector;
typedef struct {Str label;void *factory,*owner;} LockerFieldChoice;
_Static_assert(sizeof(LockerFieldChoice)==0x30,"Smart List field choice");

static LockerFieldDefinition lockerDefinitions[64];
static LockerFieldVector lockerQueryFields;
static LockerFieldDefinition *lockerDefinition;
static const LockerFieldDefinition *(*originalLockerFieldDefinition)(int);
static LockerFieldVector *(*originalSmartFieldChoices)(LockerFieldVector*);

static INIT_ONCE lockerFieldsOnce=INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK initSmartLockerFields(PINIT_ONCE once,void *parameter,void **context);

static LockerFieldVector *lockerQueryFieldList(void){
 // Traktor initializes its field tables after the extension loads.
 LockerFieldVector*fields=(void*)(base+0x21d42900);
 return InitOnceExecuteOnce(&lockerFieldsOnce,initSmartLockerFields,0,0)?&lockerQueryFields:fields;
}

static const LockerFieldDefinition *smartLockerDefinition(int attribute){
 if(attribute==offlineLockerAttribute&&InitOnceExecuteOnce(&lockerFieldsOnce,initSmartLockerFields,0,0))return lockerDefinition;
 return originalLockerFieldDefinition(attribute);
}

static LockerFieldVector *smartLockerChoices(LockerFieldVector*fields){
 originalSmartFieldChoices(fields);
 if(!InitOnceExecuteOnce(&lockerFieldsOnce,initSmartLockerFields,0,0))return fields;
 LockerFieldChoice locker={.label=strview("Locker")};
 void *factory[2]={0};
 ((void*(*)(void**,int))(base+0xcb4c50))(factory,smartListAnalyzedField);
 if(!factory[0]||!factory[1])return fields;

 // Reuse the native boolean field factory, with its own attribute and caption.
 *(int*)((char*)factory[0]+8)=offlineLockerAttribute;
 *(Str*)((char*)factory[0]+0x10)=locker.label;
 locker.factory=factory[0];
 locker.owner=factory[1];

 LockerFieldChoice*position=fields->end;
 while(position>(LockerFieldChoice*)fields->begin&&
       _stricmp(chars(&position[-1].label),chars(&locker.label))>0)position--;
 if(fields->end==fields->capacity){
  ((void*(*)(LockerFieldVector*,LockerFieldChoice*,LockerFieldChoice*))(base+0xca2ba0))(fields,position,&locker);
 }else{
  LockerFieldChoice*end=fields->end;
  memmove(position+1,position,(size_t)(end-position)*sizeof(*position));
  *position=locker;
  fields->end=end+1;
 }
 return fields;
}

static BOOL CALLBACK initSmartLockerFields(PINIT_ONCE once,void *parameter,void **context){
 const LockerFieldVector*fields=(const void*)(base+0x21d42900);
 LockerFieldVector*allowed=(void*)(base+0x21d42a58);
 const LockerFieldDefinition*begin=fields->begin,*end=fields->end;
 const int*ids=allowed->begin,*idsEnd=allowed->end,*idsCapacity=allowed->capacity;
 if(!begin||end<=begin||end-begin>=sizeof(lockerDefinitions)/sizeof(*lockerDefinitions)||
    !ids||idsEnd<=ids||idsCapacity<idsEnd||idsEnd-ids>100)return FALSE;

 const LockerFieldDefinition*boolean=begin;
 while(boolean<end&&boolean->attribute!=smartListAnalyzedField)boolean++;
 if(boolean==end||boolean->valueType!=1)return false;
 size_t n=(size_t)(end-begin);
 memcpy(lockerDefinitions,begin,n*sizeof(*begin));
 lockerDefinition=lockerDefinitions+n;
 *lockerDefinition=*boolean;
 lockerDefinition->token=strview("$LOCKER");
 lockerDefinition->label=strview("Locker");
 lockerDefinition->attribute=offlineLockerAttribute;
 lockerQueryFields=(LockerFieldVector){lockerDefinitions,lockerDefinition+1,lockerDefinition+1};

 // The serializer checks a separate vector of attributes eligible for saving.
 size_t oldBytes=(size_t)(idsCapacity-ids)*sizeof(*ids);
 size_t count=(size_t)(idsEnd-ids);
 if(oldBytes>=4096)return false;
 int*extended=((void*(*)(size_t))(base+0x2a2b9b0))((count+1)*sizeof(*extended));
 if(!extended)return false;
 memcpy(extended,ids,count*sizeof(*extended));
 extended[count]=offlineLockerAttribute;

 *allowed=(LockerFieldVector){extended,extended+count+1,extended+count+1};
 ((void(*)(const void*,size_t))(base+0x2a2b9f4))(ids,oldBytes);
 return TRUE;
}

static bool installSmartLocker(void){
 if(memcmp((void*)(base+0xcf9510),"\x48\x8d\x05\xe9\x93\x04\x21\xc3",8)||
    memcmp((void*)(base+0xcf6190),"\x40\x53\x48\x83\xec\x20\x8b\xd9",8)||
    memcmp((void*)(base+0xcb5580),"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18",10))return false;
 originalLockerFieldDefinition=hook(0xcf6190,8,smartLockerDefinition);
 originalSmartFieldChoices=hook(0xcb5580,10,smartLockerChoices);
 return originalLockerFieldDefinition&&originalSmartFieldChoices&&hook(0xcf9510,8,lockerQueryFieldList);
}

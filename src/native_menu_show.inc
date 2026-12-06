// The popup entry point is hooked once even when two extensions use it.
static const unsigned char sig_menushow[]={72,137,84,36,16,85,83,86};
#define RVA_menushow 0x1e16550
#define LEN_menushow 8
static uintptr_t(*originalMenuShow)(void*,uintptr_t,void*,unsigned char,unsigned char);
static void(*menuShowObserver)(void);
#ifndef SCALING_RELEASE
static void(*menuShowDecorator)(void*);
#endif
static uintptr_t sharedMenuShow(void*menu,uintptr_t position,void*owner,unsigned char first,unsigned char last){
 if(menuShowObserver)menuShowObserver();
#ifndef SCALING_RELEASE
 if(menuShowDecorator)menuShowDecorator(menu);
#endif
 return originalMenuShow(menu,position,owner,first,last);
}
static bool installMenuShowHook(void){
 if(originalMenuShow)return true;
 if(memcmp((void*)(base+RVA_menushow),sig_menushow,LEN_menushow))return false;
 originalMenuShow=hook(RVA_menushow,LEN_menushow,sharedMenuShow);
 return originalMenuShow!=0;
}

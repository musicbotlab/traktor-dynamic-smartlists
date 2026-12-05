static char recordedNames[10][64],recordedValues[10][600];static int recordedCount;
static void*recordAdvancedData(void*r,char*name,int mode,char*value,int type){int i=recordedCount++;if(i<10){snprintf(recordedNames[i],64,"%s",name);snprintf(recordedValues[i],600,"%s",value);}return 0;}
static const char*recorded(const char*name){for(int i=0;i<recordedCount&&i<10;i++)if(!strcmp(recordedNames[i],name))return recordedValues[i];return "";}
__declspec(dllexport) DWORD WINAPI AdvancedSourceTests(void*unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"advanced-source-tests.txt");FILE*f=fopen(path,"w");if(!f)return 2;
 unsigned char browser[0x5d0]={0};uintptr_t begin=ptr(base+0x21d32a80),end=ptr(base+0x21d32a88);memcpy(browser+0x4c8,&begin,8);memcpy(browser+0x4d0,&end,8);int count=0;bool streaming=false;
 bool collection=browserFields(browser,&count,&streaming)&&!streaming;fprintf(f,"Native default collection field registry: %d fields, Advanced supported, collection route: %s\n",count,collection?"PASS":"FAIL");
 int bp[]={2,18,4,20,14,10,13};begin=(uintptr_t)bp;end=begin+sizeof(bp);memcpy(browser+0x4c8,&begin,8);memcpy(browser+0x4d0,&end,8);bool beatport=browserFields(browser,&count,&streaming)&&streaming;fprintf(f,"Verified Beatport field set: Advanced supported, Beatport route: %s\n",beatport?"PASS":"FAIL");fclose(f);return collection&&beatport?0:3;
}
__declspec(dllexport) DWORD WINAPI AdvancedRegressionTests(void*unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"advanced-tests.txt");FILE*f=fopen(path,"w");if(!f)return 2;
 setvbuf(f,0,_IONBF,0);if(!originalFormatter){fprintf(f,"Advanced Search was not enabled at startup\n");fclose(f);return 3;}int failures=0;
 advancedTestLog=f;AdvancedFilters tests[3]={0};strcpy(tests[0].value[2],"174");strcpy(tests[0].value[3],"A Minor");
 tests[1]=tests[0];strcpy(tests[1].value[0],"Artist & collaborator");strcpy(tests[1].value[1],"A \"quoted\" title & [KEY]");strcpy(tests[1].value[4],"A long special mix name");strcpy(tests[1].value[5],"Drum & Bass");strcpy(tests[1].value[6],"A long record label");
 for(int n=0;n<3;n++){
  fprintf(f,"Starting collection case %d\n",n);Expr e;bool built=collectionTree(&e,tests+n);bool ok=n==2?!built:built;
  if(built){int count=0;for(Expr*p=&e;p;p=p->hasNext?p->next:0){count++;if(p->hasNext&&p->join!=0)ok=false;if(n==1&&p->attr==18)ok=ok&&p->value.tag==3&&!strcmp(chars((Str*)&p->value),tests[1].value[1]);}ok=ok&&count==(n?7:2);destroyExpr(&e);}
  fprintf(f,"Collection case %d, native operators / AND / literal text / empty handling: %s\n",n,ok?"PASS":"FAIL");if(!ok)failures++;
 }
 advancedTestLog=0;AdvancedFilters repeat=tests[1];bool repeated=true;
 for(int i=0;i<200;i++){Expr q;if(!collectionTree(&q,&repeat))repeated=false;else destroyExpr(&q);}fprintf(f,"200 repeated seven-field native query builds and cleanup: %s\n",repeated?"PASS":"FAIL");if(!repeated)failures++;
 EnterCriticalSection(&filtersLock);AdvancedFilters old[2];memcpy(old,advancedStates,sizeof(old));advancedStates[0]=tests[1];advancedStates[1]=tests[1];for(int i=0;i<2;i++){advancedStates[i].revision=19;strcpy(advancedStates[i].summary,"Advanced: test");}LeaveCriticalSection(&filtersLock);
 char m0[80],m1[80];marker(m0,0,19);marker(m1,1,19);Str text0=view(m0),text1=view(m1);AdvancedFilters copy;
 bool isolated=copyForMarker(&text0,0,&copy)&&!copyForMarker(&text0,1,&copy)&&copyForMarker(&text1,1,&copy)&&!copyForMarker(&text1,0,&copy);fprintf(f,"Independent collection / Beatport markers: %s\n",isolated?"PASS":"FAIL");if(!isolated)failures++;
 int priorScope=searchScope;searchScope=0;Expr parsedTree;bool routed=parse(m0,&parsedTree);searchScope=priorScope;
 bool routeOk=routed;if(routed){int count=0;for(Expr*p=&parsedTree;p;p=p->hasNext?p->next:0){count++;if(p->attr==18)routeOk=routeOk&&p->value.tag==3&&!strcmp(chars((Str*)&p->value),tests[1].value[1]);}routeOk=routeOk&&count==7;destroyExpr(&parsedTree);}fprintf(f,"Native browser parser route receives all seven typed clauses with literal quotes: %s\n",routeOk?"PASS":"FAIL");if(!routeOk)failures++;
 Expr markerExpr;initExpr(&markerExpr);markerExpr.attr=18;replaceStringCopy(&markerExpr.value,m1);
 void*(*savedAdd)(void*,char*,int,char*,int)=addData;addData=recordAdvancedData;recordedCount=0;void*r=buildAdvanced(&markerExpr,100);addData=savedAdd;
 bool params=r&&recordedCount==8&&!strcmp(recorded("bpm"),"170:178")&&!strcmp(recorded("key_name"),"A Minor")&&!strcmp(recorded("genre_name"),"Drum & Bass")&&!strcmp(recorded("per_page"),"100");
 fprintf(f,"Beatport SDK request construction: AND parameters, native BPM range, selected fields: %s (no network call)\n",params?"PASS":"FAIL");if(!params)failures++;
 if(r){void(*destroy)(void*)=(void*)GetProcAddress(GetModuleHandleW(L"libbeatport.dll"),"??1request@beatport@@QEAA@XZ");if(destroy){destroy(r);((void(*)(void*))(base+0x2a2b9f4))(r);}}
 destroyExpr(&markerExpr);EnterCriticalSection(&filtersLock);memcpy(advancedStates,old,sizeof(old));LeaveCriticalSection(&filtersLock);
 void*collection=0;if(!unused)((void*(*)(void*,void**))(base+0x84c7f0))((void*)(base+0x21d1da08),&collection);
 if(collection){void*db=*(void**)((char*)collection+0x178);int(*countNative)(void*,Expr*)=originalCount?originalCount:(int(*)(void*,Expr*))(base+0xcf51b0);
  const char*manual[]={"$BPM ~ 174","$KEY ~ 1m","$GENRE % \"Drum & Bass\"","$BPM ~ 174 & $KEY ~ 1m & $GENRE % \"Drum & Bass\""};
  for(int c=0;c<4;c++){AdvancedFilters fcase={0};if(c==0||c==3)strcpy(fcase.value[2],"174");if(c==1||c==3)strcpy(fcase.value[3],"A Minor");if(c==2||c==3)strcpy(fcase.value[5],"Drum & Bass");Expr tree;bool built=collectionTree(&tree,&fcase);int result=built?countNative(db,&tree):-1;if(built)destroyExpr(&tree);Expr reference;bool referenceOk=parse(manual[c],&reference);int expected=referenceOk?countNative(db,&reference):-2;destroyExpr(&reference);bool equal=result==expected&&(c!=3||result>0);fprintf(f,"Isolated collection count case %d: Advanced=%d manual native query=%d: %s\n",c,result,expected,equal?"PASS":"FAIL");if(!equal)failures++;}
  ((void(*)(void*))(base+0xcef510))(collection);
 }else fprintf(f,"Isolated collection counts skipped in query-only mode or unavailable before initialization\n");
 fprintf(f,"Install feature mask: %d\n",extensionFeatures());fclose(f);return failures?4:0;
}

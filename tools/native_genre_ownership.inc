// Test-only diagnostic: invoke only in the isolated app, never production.
__declspec(dllexport) DWORD WINAPI GenreOwnershipTests(void*unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"genre-ownership-tests.txt");FILE*f=fopen(path,"w");if(!f)return 2;
 int failed=0;Context c={.valid=true};strcpy(c.genre,"Drum & Bass / Jungle");
 // Reproduce the old ownership transfer without performing its invalid free.
 Var borrowed={0};borrowed.tag=-1;Str view=strview(c.genre);((void(*)(Var*,Str*))(base+0xca26f0))(&borrowed,&view);
 bool reproduced=borrowed.tag==3&&chars((Str*)&borrowed)==c.genre;
 fprintf(f,"Old path transfers borrowed Context pointer: %s (invalid destruction deliberately skipped)\n",reproduced?"CONFIRMED":"NOT REPRODUCED");if(!reproduced)failed++;borrowed.tag=-1;
 int lengths[]={1,5,15,16,19,31,255,4096};
 for(int n=0;n<8;n++){bool ok=true;int len=lengths[n];memset(c.genre,'G',len);c.genre[len]=0;
  for(int repeat=0;repeat<200;repeat++){Expr e;initExpr(&e);e.attr=genreAttr;Str t=strview("[GENRE]");((void(*)(Var*,Str*))(base+0xca26f0))(&e.value,&t);
   bool resolved=resolveTree(&e,&c);Str*s=(Str*)&e.value;bool owned=resolved&&e.value.tag==3&&s->len==len&&!memcmp(chars(s),c.genre,len)&&(len<=15||chars(s)!=c.genre);
   if(!owned){ok=false;if(e.value.tag==3&&s->cap>15&&chars(s)==c.genre)e.value.tag=-1;}
   ((void(*)(Var*))(base+0x82e960))(&e.value);if(c.genre[0]!='G'||c.genre[len])ok=false;
  }fprintf(f,"Genre length %d: 200 resolve/read/destroy cycles, owned copy, source preserved: %s\n",len,ok?"PASS":"FAIL");if(!ok)failed++;
 }
 Expr e;initExpr(&e);e.attr=genreAttr;Str t=strview("[GENRE]");((void(*)(Var*,Str*))(base+0xca26f0))(&e.value,&t);c.genre[0]=0;bool missing=!resolveTree(&e,&c);((void(*)(Var*))(base+0x82e960))(&e.value);fprintf(f,"Missing genre fails closed: %s\n",missing?"PASS":"FAIL");if(!missing)failed++;
 fclose(f);return failed?3:0;
}

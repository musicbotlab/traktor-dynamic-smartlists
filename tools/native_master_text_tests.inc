// Test-only native text ownership and model checks; isolated process only.
__declspec(dllexport) DWORD WINAPI MasterTextTests(void*unused){
 char path[MAX_PATH];GetModuleFileNameA(module,path,MAX_PATH);char*slash=strrchr(path,'\\');if(!slash)return 1;strcpy(slash+1,"master-text-tests.txt");FILE*f=fopen(path,"w");if(!f)return 2;int failed=0;
 for(int field=0;field<EXTRA_MASTER_FIELDS;field++){const MasterTextField*d=extraMasterFields+field;bool ok=true;Context c={.valid=true};int lengths[]={1,15,16,31,255,4096};
  for(int n=0;n<6;n++){int len=lengths[n];memset(c.text[field],'T',len);c.text[field][len]=0;
   for(int repeat=0;repeat<100;repeat++){Expr e;initExpr(&e);e.attr=d->attr;Str t=strview(d->name);((void(*)(Var*,Str*))(base+0xca26f0))(&e.value,&t);
    bool resolved=resolveTree(&e,&c);Str*s=(Str*)&e.value;bool owned=resolved&&e.value.tag==3&&s->len==len&&!memcmp(chars(s),c.text[field],len)&&(len<=15||chars(s)!=c.text[field]);
    if(!owned){ok=false;if(e.value.tag==3&&s->cap>15&&chars(s)==c.text[field])e.value.tag=-1;}
    ((void(*)(Var*))(base+0x82e960))(&e.value);
   }
  }
  Str*attribute=((Str*(*)(int))(base+0xcf6190))(d->attr);char query[200];snprintf(query,sizeof(query),"%s == \"%s\"",attribute?chars(attribute):"INVALID",d->name);
  Expr e,reload;bool parsed=parse(query,&e);ok=ok&&parsed&&e.attr==d->attr&&scan(&e)==1;
  Var saved={0};saved.tag=3;((Str*)&saved)->cap=15;bool serial=parsed&&((bool(*)(Expr*,Str*))(base+0xd02560))(&e,(Str*)&saved);bool reparse=serial&&parse(chars((Str*)&saved),&reload);ok=ok&&reparse;if(reparse){ok=ok&&reload.attr==d->attr&&scan(&reload)==1;destroyExpr(&reload);}((void(*)(Var*))(base+0x82e960))(&saved);
  c.text[field][0]=0;ok=ok&&!resolveTree(&e,&c);destroyExpr(&e);
  // Exercise the real autocomplete model used by the editor, not a plain string substitute.
  void*obj=0;((void*(*)(void*,void**))(base+0xcb3940))(0,&obj);ok=ok&&obj&&*(uintptr_t*)obj==base+0x3242fc0;
  if(obj){uintptr_t*vt=*(uintptr_t**)obj;ok=ok&&rowSupportsMaster(d->attr,obj);
   Var dynamic={0};dynamic.tag=-1;replaceStringCopy(&dynamic,d->name);((void(*)(void*,Var*))vt[7])(obj,&dynamic);((void(*)(Var*))(base+0x82e960))(&dynamic);Var out={0};out.tag=-1;ok=ok&&((bool(*)(void*,Var*))vt[8])(obj,&out)&&out.tag==3&&token((Str*)&out)==d->token&&textMaster(obj,d->attr);((void(*)(Var*))(base+0x82e960))(&out);
   int other=extraMasterFields[(field+1)%EXTRA_MASTER_FIELDS].attr;retargetTextMaster(obj,other);ok=ok&&textMaster(obj,other);
   Var fixed={0};fixed.tag=-1;replaceStringCopy(&fixed,"A long fixed text value after disabling Master");((void(*)(void*,Var*))vt[7])(obj,&fixed);((void(*)(Var*))(base+0x82e960))(&fixed);out.tag=-1;ok=ok&&((bool(*)(void*,Var*))vt[8])(obj,&out)&&out.tag==3&&!strcmp(chars((Str*)&out),"A long fixed text value after disabling Master")&&!textMaster(obj,d->attr);((void(*)(Var*))(base+0x82e960))(&out);((void(*)(void*,int))vt[0])(obj,1);
  }
  fprintf(f,"%s (%s, attr %d): 600 owned resolve/destroy cycles; parser/save/reload; missing value; actual autocomplete checkbox support, dynamic/fixed reset, field retarget: %s\n",d->name,attribute?chars(attribute):"INVALID",d->attr,ok?"PASS":"FAIL");if(!ok)failed++;
 }
 void*genre=0;((void*(*)(void*,void**))(base+0xcb3940))(0,&genre);bool genreOk=genre&&rowSupportsMaster(10,genre);if(genre){uintptr_t*vt=*(uintptr_t**)genre;Var v={0};v.tag=-1;replaceStringCopy(&v,"[GENRE]");((void(*)(void*,Var*))vt[7])(genre,&v);((void(*)(Var*))(base+0x82e960))(&v);genreOk=genreOk&&textMaster(genre,10);((void(*)(void*,int))vt[0])(genre,1);}fprintf(f,"Genre actual autocomplete model: checkbox support and Master toggle: %s\n",genreOk?"PASS":"FAIL");if(!genreOk)failed++;
 void*transition=0;((void*(*)(void*,void**))(base+0xcb3940))(0,&transition);bool transitions=transition!=0;
 if(transition){uintptr_t*vt=*(uintptr_t**)transition;
  for(int cycle=0;cycle<100;cycle++){
   Var value={0};value.tag=-1;replaceStringCopy(&value,"[ARTIST]");((void(*)(void*,Var*))vt[7])(transition,&value);((void(*)(Var*))(base+0x82e960))(&value);
   retargetTextMaster(transition,13);transitions=transitions&&textMaster(transition,13);
   retargetTextMaster(transition,2);transitions=transitions&&textMaster(transition,2);
   clearTextMaster(transition);Var out={0};out.tag=-1;bool read=((bool(*)(void*,Var*))vt[8])(transition,&out);if(cycle==0)fprintf(f,"cleared read=%d tag=%d len=%zu\n",read,out.tag,out.tag==3?((Str*)&out)->len:0);transitions=transitions&&(!read||out.tag==-1||(out.tag==3&&((Str*)&out)->len==0));((void(*)(Var*))(base+0x82e960))(&out);
   value.tag=-1;replaceStringCopy(&value,"Fixed text must survive field switches");((void(*)(void*,Var*))vt[7])(transition,&value);((void(*)(Var*))(base+0x82e960))(&value);
   clearTextMaster(transition);retargetTextMaster(transition,13);out.tag=-1;read=((bool(*)(void*,Var*))vt[8])(transition,&out);transitions=transitions&&read&&out.tag==3&&!strcmp(chars((Str*)&out),"Fixed text must survive field switches");((void(*)(Var*))(base+0x82e960))(&out);
  }((void(*)(void*,int))vt[0])(transition,1);
 }fprintf(f,"100 autocomplete transition cycles: Artist/Label token retarget, unsupported-field token reset, fixed text preserved: %s\n",transitions?"PASS":"FAIL");if(!transitions)failed++;
 Context before={.valid=true},after=before;strcpy(after.text[0],"Changed artist metadata");bool changed=!sameContext(&before,&after);fprintf(f,"Additional text metadata change detection: %s\n",changed?"PASS":"FAIL");if(!changed)failed++;fclose(f);return failed?3:0;
}

// ---- Archipelago mode (included by bridge.cpp). The client sends the full state every time, so nothing can get lost:
//   ap start <seed/slot key>          a new key starts with empty level results, the old save is kept as a copy
//   ap state <dims,|-> <locked categories,|-> <maps,|-> [<maps with checks left,|-> <of those, maps you can finish with what you have,|->]   everything you have; the rest is locked
//   ap goal <map> <have> <need> <all> the final level, and the Science Juice you have, need, and can find
//   ap say "<text>"                   message on screen
//   ap poll                           results of all levels and collectibles, for the client to turn into checks
//   ap kill "<text>"                  DeathLink: someone else died, so the player dies too as soon as that is possible
//   ap players "<name>" ...          the other players in the multiworld, all of them every time
//   ap stop                           back to normal play
extern const wchar_t* UserDir();
static const bool practice=getenv("QCAP_PRACTICE")!=0;
static std::set<std::string> openMaps,todoMaps,readyMaps; static std::map<std::string,std::string> mapChecks; /* per level the checks it has: f, c, t, s for finish, collectible, time, shifts; a capital is done */ static std::string apKey; static std::string lastItem; static DWORD itemAt;
static std::vector<std::string> players; // names of the others
static std::string goalMap; static int juice,juiceNeed,juiceAll; // the final level, and the Science Juice that opens it
static std::set<std::string> Split(const std::string& s){ std::set<std::string> r; std::stringstream ss(s); std::string x; while(std::getline(ss,x,','))if(!x.empty()&&x!="-")r.insert(x); return r; }
static std::string MapOf(u32 c,int id){ static std::map<int,std::string> known; auto i=known.find(id); if(i!=known.end())return i->second; std::string n=Unquote(CallText(c,"GetLevelNameByID",{std::to_string(id)})); if(!n.empty())known[id]=n; return n; }
static bool Randomized(const std::string& map){ for(auto& t:TITLES)if(map==t[0])return true; return false; }
static int Ui(u32 c){ return atoi(Unquote(CallText(c,"GetCurrUIState",{})).c_str()); }
static std::string Start(u32 c,const std::string& key){ std::wstring f=std::wstring(UserDir())+L"\\ap_session.txt",p=std::wstring(UserDir())+L"\\cloud_profile.bin"; char old[300]=""; if(FILE* h=_wfopen(f.c_str(),L"rb")){ fread(old,1,299,h); fclose(h); }
  bool fresh=key!=old; if(fresh){ wchar_t to[MAX_PATH+40]; swprintf(to,MAX_PATH+40,L"%s.%u.bak",p.c_str(),(unsigned)time(0)); CopyFileW(p.c_str(),to,TRUE); CallText(c,"ResetAllPlayerStats",{}); CallText(c,"SavePlayerSettings",{"true"}); if(FILE* h=_wfopen(f.c_str(),L"wb")){ fwrite(key.data(),1,key.size(),h); fclose(h); } }
  ap=true; apKey=key; goalMap.clear(); Log("AP start %s, new %d",key.c_str(),fresh); return fresh?"new":"same"; }
static int deaths; static std::string killText; // DeathLink: own deaths since the game started, and a death that still has to happen
static std::string Poll(u32 c){ Prop p; u32 a; std::string r="ui "+std::to_string(Ui(c))+"\ndeaths "+std::to_string(deaths); if(Resolve(c,"LevelEnum",p,a))r+="\nlevel "+MapOf(c,Rd<u8>(a));
  if(Resolve(c,"MasterLevelList",p,a)){ TArr l=Rd<TArr>(a); Prop in=InnerOf(p); auto ps=Props(StructOf(in)); for(int i=0;i<l.num&&i<200;i++){ std::map<std::string,std::string> v; for(auto& q:ps)v[PName(q)]=Show(q,l.data+i*in.elem+q.offset,1); if(atof(v["BestTime"].c_str())>0)r+="\ndone "+Unquote(v["LevelName"])+" "+v["BestTime"]+" "+v["LeastShiftsUsed"]; } }
  if(Resolve(c,"MasterCollectibleList",p,a)){ TArr l=Rd<TArr>(a); Prop in=InnerOf(p); auto ps=Props(StructOf(in)); for(int i=0;i<l.num&&i<200;i++){ std::map<std::string,std::string> v; for(auto& q:ps)v[PName(q)]=Show(q,l.data+i*in.elem+q.offset,1); if(v["bIsCollected"]=="true"){ int id=atoi(v["CollectibleId"].c_str()); std::string n; for(auto& q:ps)if(PName(q)=="CollectibleId")n=EnumName(q,id); r+="\nfound "+(n.empty()?v["CollectibleId"]:n); } } }
  return r; }
static std::string Practice(u32 c,const std::vector<std::string>& w);
static std::string Ap(const std::vector<std::string>& w){ u32 c=PC(); if(!c)return "no player"; std::string k=w.size()>1?w[1]:"";
  if(k=="start"&&w.size()>2)return Start(c,w[2]);
  if(k=="say"&&w.size()>2){ Note(w[2]); if(w[2].find("Got ")==0){ lastItem=w[2]; itemAt=GetTickCount(); } return "ok"; }
  if(!ap)return "not started";
  if(k=="state"&&w.size()>4){ auto have=Split(w[2]); for(const char* d:{"Heavy","Fluffy","SlowMo","ReverseGrav"}){ if(have.count(d))lockedDims.erase(d); else lockedDims.insert(d); } { auto l=Split(w[3]); locks.clear(); if(w[3]=="0")locks.insert("safes"); for(auto& x:l)if(IsCat(x))locks.insert(x); } openMaps=Split(w[4]); todoMaps=w.size()>5?Split(w[5]):openMaps; readyMaps=w.size()>6?Split(w[6]):todoMaps; mapChecks.clear(); if(w.size()>7)for(auto& s:Split(w[7])){ size_t i=s.find(':'); if(i!=std::string::npos)mapChecks[s.substr(0,i)]=s.substr(i+1); } return "ok"; }
  if(k=="goal"&&w.size()>5){ goalMap=w[2]; juice=atoi(w[3].c_str()); juiceNeed=atoi(w[4].c_str()); juiceAll=atoi(w[5].c_str()); return "ok"; }
  if(practice&&k!="poll"&&k!="state"&&k!="stop")return Practice(c,w);
  if(k=="poll")return Poll(c);
  if(k=="players"){ players.assign(w.begin()+2,w.end()); return "ok"; } // the other players, for the lines on the death screen
  if(k=="kill"&&w.size()>2){ killText=w[2]; return "ok"; }
  if(k=="stop"){ ap=false; lockedDims.clear(); locks.clear(); return "ok"; }
  return "?"; }
// Leaves a level that is still locked, for example when you walk on to the next one after finishing a level.
// The level after this one in the game's order that is unlocked and has checks left, first those you can finish with what you have; starts again at the beginning when needed.
static std::string forceNext; // practice mode: chosen in the panel
static std::string Lower(std::string s){ for(auto& c:s)c=(char)tolower(c); return s; }
static std::string NextLevel(const std::string& from,const std::map<std::string,u64>* reach=0){ auto can=[&](const std::string& m){ return !reach||reach->count(Lower(m)); }; if(!forceNext.empty()&&forceNext!=from&&can(forceNext))return forceNext; const int n=sizeof(TITLES)/sizeof(TITLES[0]); int at=0; for(int i=0;i<n;i++)if(from==TITLES[i][0])at=i; for(auto* set:{&readyMaps,&todoMaps})for(int k=1;k<=n;k++){ std::string m=TITLES[(at+k)%n][0]; if(m!=from&&openMaps.count(m)&&set->count(m)&&can(m))return m; } return ""; }
static int IdOf(u32 c,const std::string& map){ for(int i=0;i<96;i++)if(MapOf(c,i)==map)return i; return -1; }
static bool Alive(u32 o){ int i=o?Rd<int>(o+0x20,-1):-1; return i>=0&&i<Count()&&Obj(i)==o; }
#include "route.h"
static void Gate(u32 c){ static DWORD last,since; static bool sent; static int player=-1; static std::string before; DWORD t=GetTickCount(); if(t-last<500)return; last=t; int ui=Ui(c); Prop p; u32 a,h=0;
  int w=WorldNo(c); if(w!=player){ player=w; before.clear(); since=0; sent=false; }
  bool menu=Resolve(c,"myHUD",p,a)&&(h=Rd<u32>(a))&&Resolve(h,"MainMenuMovie",p,a)&&Rd<u32>(a); // GetCurrUIState keeps old values after a map change, so don't trust it for this
  if(menu){ if((ui==1||ui==2)&&Unquote(CallText(c,"GetSettingOptionInt",{"38"}))!="56")CallText(c,"SetSettingOptionInt",{"38","56"}); return; } // let every level be picked, MenuBlocked decides
  std::string m; if(Path(c).find("try_hub")==0&&Resolve(c,"Pawn",p,a)&&Rd<u32>(a)&&Resolve(c,"LevelEnum",p,a))m=MapOf(c,Rd<u8>(a)); if(m.empty()||!Randomized(m)){ since=0; return; }
  if(since&&m!=before)since=0; bool locked=!openMaps.count(m),done=!locked&&!before.empty()&&m!=before&&!todoMaps.count(m); // done: walked on into a level that has nothing left
  static bool go; static std::string target; if(!since){ if(!locked&&!done){ before=m; return; } since=t; go=done; before=m; target=NextLevel(m);
    if(!locked&&target.empty()){ go=false; since=0; return; } // nothing better to offer, just play
    Note(Title(m)+(locked?" is still locked. ":" has no checks left. ")+(target.empty()?"Back to the menu!":"Going on to "+Title(target)+"!")); return; }
  if(!locked&&!go){ since=0; return; } // unlocked in the meantime
  if(sent||t-since<5000||!h)return; sent=true; int id=target.empty()?-1:IdOf(c,target); Log("AP: %s, on to %s (%d)",m.c_str(),target.c_str(),id); if(id>=0)CallText(c,"SetPlayerCurrentLevelID",{std::to_string(id)});
  ResetSubtitles(c,"leaving the level"); if(Resolve(h,"OpenMenuLevelDestination",p,a))*(u8*)a=id>=0?1:0; CallText(h,"OpenLevelFromMenu",{}); }
// ---- menus: mark locked levels in the level select, and show new items in the title while no level is on screen ----
static u32 titleOf,levelMenu; static bool overview; static bool OverviewKeys(); // overview: the list of all levels is on screen
static void LeaveLevel(u32 c);
static void MenuHook(u32 obj,u32 fn,u32 parms){ if(!ap)return; static std::map<u32,int> kind; auto i=kind.find(fn); if(i==kind.end()){ std::string n=Name(fn); i=kind.emplace(fn,n=="SetLevelListPropertiesAndObjects"?1:n=="WidgetInitialized"?2:0).first; } if(!i->second)return;
  Prop q; std::map<std::string,u32> v; std::map<std::string,std::string> nm; for(auto& x:Props(fn)){ if(x.type=="ObjectProperty")v[PName(x)]=Rd<u32>(parms+x.offset); else if(x.type=="NameProperty")nm[PName(x)]=NameAt(parms+x.offset); }
  if(i->second==2){ std::string k=ClassName(obj); if(k=="TryGFxUI_LevelSelectAndStatsMenu")levelMenu=obj; if(nm["WidgetName"]=="lblTitle"&&(k=="TryGFxUI_LevelSelectAndStatsMenu"||k=="TryGFxUI_LevelChallengeMenu"))titleOf=v["Widget"]; return; }
  u32 list=v["DataProvider"]; if(!list)return; for(int n=0;n<40;n++){ std::string e=CallText(list,"GetElementObject",{std::to_string(n),"None"}); size_t at=e.find('@'); u32 o=at==std::string::npos?0:strtoul(e.c_str()+at+1,0,16); if(!o)break;
    std::string map=Unquote(CallText(o,"GetString",{"name"})); if(!Randomized(map))continue; std::string mark=map==goalMap?(openMaps.count(map)?"[FINAL] ":"[FINAL "+std::to_string(juice)+"/"+std::to_string(juiceNeed)+"] "):!openMaps.count(map)?"[LOCKED] ":!todoMaps.count(map)?"[DONE] ":""; if(!mark.empty())CallText(o,"SetString",{"label",mark+Title(map)}); } }
static void MenuTitle(){ if(lastItem.empty()||!Alive(titleOf)||GetTickCount()-itemAt>60000)return; static u32 on; static std::string shown; if(on==titleOf&&shown==lastItem)return; on=titleOf; shown=lastItem; CallText(titleOf,"SetString",{"text",lastItem}); Log("menu title: %s",lastItem.c_str()); }
static bool MenuBlocked(u32 obj,u32 fn){ if(!ap)return false; static std::map<u32,int> kind; auto i=kind.find(fn); if(i==kind.end()){ std::string n=Name(fn); int k=(n=="OnPlaySelectedLevel"||n=="OnPlaySelectedLevelAsChallenge")?1:n=="OnShowLeaderboardsForLevel"?3:n=="OnBackToPreviousScreen"?4:(n=="OnContinueGame"||n=="OnNewGame")?2:0; i=kind.emplace(fn,k).first; }
  if(!i->second)return false; if(i->second==2){ CallText(obj,"OnLevelSelectAndStats",{}); return true; } // these would ignore which levels you have
  if(overview&&obj==levelMenu)return i->second!=4||OverviewKeys(); if(i->second>2)return false; // the hidden list of the game must not start anything; Enter picks a level, also when the game thinks Back is selected
  u32 c=PC(); std::string m=c?MapOf(c,atoi(Unquote(CallText(obj,"GetSelectedLevelId",{})).c_str())):""; bool no=!openMaps.count(m); Log("AP: picked %s, %s",m.c_str(),no?"locked":"open"); if(!no&&c)LeaveLevel(c); return no; }

// ---- practice mode: every level open, no server; the panel (practice-panel.ps1) and two keys switch the locks ----
static const bool glitchTest=getenv("QCAP_GLITCH")!=0; static std::string testKeys; // the glitched test: glitched-panel.ps1 decides what is locked, F3 starts the test again and F4 skips it
static std::string LevelNow(u32 c){ Prop p; u32 a; return Path(c).find("try_hub")==0&&Resolve(c,"LevelEnum",p,a)?MapOf(c,Rd<u8>(a)):""; }
// DeathLink. TryPawnPlayer.Died sets bWaitingForDeathInput and the respawn clears it, so every death shows up there. Waits while loading, paused, in a scene or already dying.
static bool Is(u32 o,const char* n){ Prop p; u32 a; return Resolve(o,n,p,a)&&(p.type=="BoolProperty"?Rd<u32>(a)&p.mask:Rd<u8>(a)); }
static void DeathTick(u32 c){ static bool dead; static DWORD seen,since; Prop p; u32 a; DWORD t=GetTickCount(); u32 pw=Resolve(c,"Pawn",p,a)?Rd<u32>(a):0; bool now=pw&&Is(pw,"bWaitingForDeathInput");
  if(now&&!dead){ deaths++; Log("death %d in %s",deaths,LevelNow(c).c_str()); } dead=now; if(killText.empty()){ seen=t; return; }
  if(now){ killText.clear(); return; } // already dying
  u32 h=Resolve(c,"myHUD",p,a)?Rd<u32>(a):0; bool menu=h&&Resolve(h,"MainMenuMovie",p,a)&&Rd<u32>(a); // LevelEnum still has the last level in the menu
  if(menu||!pw||LevelNow(c).empty()){ since=t; if(menu||t-seen>20000){ Log("DeathLink: not in a level, dropped"); killText.clear(); } return; } seen=t;
  static int lvl=-1; if(lvl!=LevelNo(c)){ lvl=LevelNo(c); since=t; } if(Unquote(CallText(c,"IsLoading",{}))!="false")since=t; if(t-since<3000)return; // let the level start first
  if(Is(pw,"bInvulnerable")||Is(c,"bIgnoreMoveInput"))return;
  Log("DeathLink: %s",killText.c_str()); Note(killText); killText.clear(); std::string r=CallText(pw,"TakeDamage",{"100000","None","0,0,0","0,0,0","None"}); dead=Is(pw,"bWaitingForDeathInput"); Log("DeathLink: %s, dead %d",r.c_str(),dead); }
static void Toggle(const std::string& cat){ if(!locks.erase(cat))locks.insert(cat); Note(CatName(cat)+(locks.count(cat)?": LOCKED":": unlocked")); }
static void PracticeKey(u32 c,int i);
static std::string Practice(u32 c,const std::vector<std::string>& w){ std::string k=w[1],x=w.size()>2?w[2]:""; Prop p; u32 a;
  if(k=="info"){ std::string r="level "+LevelNow(c)+"\nnext "+forceNext+"\nlocked"; for(auto& s:locks)r+=" "+s; for(auto& s:lockedDims)r+=" "+s; return r; }
  if(k=="go"){ int id=IdOf(c,x); u32 h; if(id<0||!Resolve(c,"myHUD",p,a)||!(h=Rd<u32>(a)))return "can't now"; Log("practice: go to %s",x.c_str()); ResetSubtitles(c,"leaving the level"); CallText(c,"SetPlayerCurrentLevelID",{std::to_string(id)}); if(Resolve(h,"OpenMenuLevelDestination",p,a))*(u8*)a=1; CallText(h,"OpenLevelFromMenu",{}); return "ok"; }
  // Glitched test: forgets earlier results, locks everything except what the way needs, and starts the level.
  if(k=="test"&&w.size()>3){ if(!glitchTest)return "only in the glitched test"; if(IdOf(c,x)<0||!Resolve(c,"myHUD",p,a)||!Rd<u32>(a))return "can't now"; auto have=Split(w[3]); CallText(c,"ResetAllPlayerStats",{});
    lockedDims.clear(); locks.clear(); for(const char* d:{"Heavy","Fluffy","SlowMo","ReverseGrav"})if(!have.count(d))lockedDims.insert(d); for(auto q:CATS)if(!have.count(q))locks.insert(q); testKeys.clear(); return Practice(c,{"ap","go",x}); }
  if(k=="keys"){ std::string r=testKeys.empty()?"-":testKeys; testKeys.clear(); return r; }
  if(k=="key"){ PracticeKey(c,atoi(x.c_str())); return "ok"; } // for tests
  if(k=="next"){ forceNext=x=="-"?"":x; return "ok"; }
  if(k=="door"){ std::string m=LevelNow(c); int n=0; if(m.empty())return "not in a level"; for(u32 o:Instances("SeqAct_ActivateRemoteEvent")){ std::string q=Path(o); if(q.compare(0,m.size()+5,m+"_geo.")||!Resolve(o,"EventName",p,a)||NameAt(a)!="stream_exit_door_open_lg")continue; CallText(o,"ForceActivateInput",{"0"}); n++; } if(n)Note("Exit door opened"); return n?"ok":"this level has no such door"; }
  return "?"; }
static void PracticeKey(u32 c,int i){ notes.clear(); std::set<std::string> here; std::string s=Probe(c,here);
  if(!i){ if(s.empty())Note("Look at something that can be locked, from close by"); else Toggle(s); return; }
  bool any=false; for(auto& h:here)if(locks.count(h))any=true; for(auto& h:here)if(any)locks.erase(h); else locks.insert(h);
  std::string t; for(auto q:CATS)if(here.count(q))t+=(t.empty()?"":", ")+CatName(q); Note(here.empty()?"Nothing to lock here":(any?"Unlocked: ":"LOCKED: ")+t); }
static void PracticeKeys(u32 c){ static bool was[2]; const int vk[2]={glitchTest?VK_F3:VK_F2,glitchTest?VK_F4:VK_INSERT}; DWORD pid=0; GetWindowThreadProcessId(GetForegroundWindow(),&pid); for(int i=0;i<2;i++){ bool d=pid==GetCurrentProcessId()&&(GetAsyncKeyState(vk[i])&0x8000); if(d&&!was[i]){ if(glitchTest)testKeys+=i?"4":"3"; else PracticeKey(c,i); } was[i]=d; } }
static void PracticeTick(u32 c){ if(!ap){ if(Path(c).find("Default__")!=std::string::npos)return; Start(c,"practice"); for(auto& t:TITLES)openMaps.insert(t[0]); todoMaps=readyMaps=openMaps; Note(glitchTest?"Glitched test: pick a route in the panel. F3 starts it again, F4 skips it":"Practice mode: F2 locks or unlocks what you look at, Insert everything in this level"); }
  if(!forceNext.empty()&&LevelNow(c)==forceNext)forceNext.clear(); PracticeKeys(c); }

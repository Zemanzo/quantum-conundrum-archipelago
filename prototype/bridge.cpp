// Runs on the game's own thread through a ProcessEvent hook. Applies locks, watches for checks,
// and answers text commands on 127.0.0.1:38200 (one command per line).
#include "qcap.h"
#include <deque>
#include <sstream>
#include <functional>
#include <unordered_map>
#include <ctime>
#include <algorithm>
using namespace ue;
typedef void(__fastcall* Fn3)(u32 self,u32 edx,u32 a,u32 b,u32 c);
// Stopwatch: how long the mod keeps the game waiting, per part ("perf" shows and clears it).
struct Lap{ double sum=0,worst=0; int n=0,slow=0; }; static std::map<std::string,Lap> laps;
struct Watch_{ const char* k; LARGE_INTEGER t; Watch_(const char* n):k(n){ QueryPerformanceCounter(&t); } ~Watch_(){ LARGE_INTEGER e,f; QueryPerformanceCounter(&e); QueryPerformanceFrequency(&f); double ms=1000.0*(e.QuadPart-t.QuadPart)/f.QuadPart; Lap& l=laps[k]; l.sum+=ms; l.n++; if(ms>l.worst)l.worst=ms; if(ms>2)l.slow++; } };
static Fn3 orig[4]; static int peSlot=-1; static DWORD gameThread; static CRITICAL_SECTION cs;
struct Cmd{ std::string in,out; HANDLE done; }; static std::deque<Cmd*> q; static std::deque<std::string> events;
static void Event(const std::string& s){ Log("EVENT %s",s.c_str()); EnterCriticalSection(&cs); events.push_back(s); LeaveCriticalSection(&cs); }
static void Call(u32 obj,u32 fn,void* parms){ orig[peSlot](obj,0,fn,(u32)parms,0); }
static std::vector<std::string> drawn; static int fakeKey; static float fakeX=-1,fakeY=-1; static void Tick(bool paused=false); static u32 PC(); static void Ending(u32 c); static void DeathScreen(u32 obj,u32 fn,u32 parms); static bool MenuBlocked(u32 obj,u32 fn); static void MenuHook(u32 obj,u32 fn,u32 parms); static void SkipIntro(u32 obj,u32 fn); static bool LockBefore(u32 o,u32 fn); static bool DimBlocked(u32 fn,u32 parms); static bool FanBlocked(u32 fn,u32 parms); static void Born(u32 o,u32 fn); static void Subtitle(u32 fn,u32 parms); static void LockAfter(u32 o);
volatile u32 lastObj,lastFn; static u32 livePc;
static const bool diag=getenv("QCAP_DIAG")!=0;
template<int I> static void __fastcall Hook(u32 s,u32 e,u32 a,u32 b,u32 c){ lastObj=s; lastFn=a;
  if(peSlot<0){ if(ClassName(a)=="Function"){ peSlot=I; gameThread=GetCurrentThreadId(); Log("ProcessEvent is candidate %d (%08x), first call %s",I,cands[I],Path(a).c_str()); } }
  if(I==peSlot&&GetCurrentThreadId()==gameThread){ static DWORD last; static bool busy; DWORD t=GetTickCount(); static u32 tickFn; if(!busy&&(a==tickFn||(!tickFn&&t-last>=30&&Name(a)=="PlayerTick"))){ tickFn=a; livePc=s; /* only during a normal player update, never halfway through a map change */ busy=true; last=t; Tick(); busy=false; } }
  if(I==peSlot&&GetCurrentThreadId()==gameThread)SkipIntro(s,a);
  if(I==peSlot&&GetCurrentThreadId()==gameThread)Born(s,a);
  if(I==peSlot&&GetCurrentThreadId()==gameThread)Subtitle(a,b);
  if(I==peSlot&&GetCurrentThreadId()==gameThread&&diag){ static std::map<u32,int> n; static DWORD at; n[a]++; DWORD t=GetTickCount(); if(t-at>5000){ at=t; std::string o; for(auto&k:n)if(k.second>20)o+=Name(k.first)+"="+std::to_string(k.second)+" "; Log("DIAG %s",o.c_str()); n.clear(); } }
  if(I==peSlot&&GetCurrentThreadId()==gameThread&&(MenuBlocked(s,a)||DimBlocked(a,b)||FanBlocked(a,b)))return;
  if(I==peSlot&&GetCurrentThreadId()==gameThread)MenuHook(s,a,b);
  /* paused (menu open): PlayerTick stops, but the game still calls PlayerInput on the player's input object */
  if(I==peSlot&&GetCurrentThreadId()==gameThread){ static u32 inFn; static DWORD at; static bool in; DWORD t=GetTickCount(); if(!in&&t-at>=30&&livePc&&Rd<u32>(s+offOuter)==livePc&&(a==inFn||(!inFn&&Name(a)=="PlayerInput"))){ inFn=a; { static DWORD lastP; if(t-lastP>5000)Log("working while paused"); lastP=t; } at=t; in=true; if(PC())Tick(true); in=false; } }
  bool wrap=I==peSlot&&GetCurrentThreadId()==gameThread&&LockBefore(s,a); orig[I](s,e,a,b,c); if(wrap)LockAfter(s); if(I==peSlot&&GetCurrentThreadId()==gameThread)DeathScreen(s,a,b); }
static Fn3 hooks[4]={Hook<0>,Hook<1>,Hook<2>,Hook<3>};
static void Install(int i){ u32 f=cands[i]; u8 want[5]={0x55,0x8b,0xec,0x6a,0xff}; if(memcmp((void*)f,want,5)){Log("candidate %d has another prologue",i);return;} u8* t=(u8*)VirtualAlloc(0,32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); memcpy(t,(void*)f,5); t[5]=0xE9; *(u32*)(t+6)=f+5-(u32)(t+10); orig[i]=(Fn3)t; DWORD p; VirtualProtect((void*)f,8,PAGE_EXECUTE_READWRITE,&p); LONG64 o=*(LONG64*)f,n=o; ((u8*)&n)[0]=0xE9; *(u32*)((u8*)&n+1)=(u32)hooks[i]-(f+5); InterlockedCompareExchange64((LONG64*)f,n,o); VirtualProtect((void*)f,8,p,&p); FlushInstructionCache(GetCurrentProcess(),(void*)f,8); }

// ---- values ----
static std::string FStr(u32 a){ TArr t=Rd<TArr>(a); std::string s; for(int i=0;i<t.num-1&&i<400;i++) s+=(char)Rd<wchar_t>(t.data+2*i); return s; }
static std::string Show(const Prop& p,u32 a,int depth=0){ char b[64]; const std::string& t=p.type;
  if(t=="IntProperty"){sprintf(b,"%d",Rd<int>(a));return b;} if(t=="FloatProperty"){sprintf(b,"%g",Rd<float>(a));return b;} if(t=="ByteProperty"){sprintf(b,"%d",Rd<u8>(a));return b;}
  if(t=="BoolProperty")return Rd<u32>(a)&p.mask?"true":"false"; if(t=="NameProperty")return NameAt(a); if(t=="StrProperty")return "\""+FStr(a)+"\"";
  if(t=="ObjectProperty"||t=="ComponentProperty"||t=="ClassProperty"){ u32 o=Rd<u32>(a); if(!o)return "None"; sprintf(b,"@%x:",o); return b+Path(o); }
  if(t=="StructProperty"){ if(depth>3)return "{..}"; std::string s="{"; for(auto& q:Props(StructOf(p))) s+=PName(q)+"="+Show(q,a+q.offset,depth+1)+" "; return s+"}"; }
  if(t=="ArrayProperty"){ TArr r=Rd<TArr>(a); Prop in=InnerOf(p); int es=in.elem; std::string s="["+std::to_string(r.num)+"]"; for(int i=0;i<r.num&&i<(depth?8:100);i++) s+="\n  "+std::to_string(i)+": "+Show(in,r.data+i*es,depth+1); return s; }
  return "<"+t+">"; }
static u32 Target(const std::string& s){ if(s[0]=='@')return strtoul(s.c_str()+1,0,16); auto v=Instances(s.c_str()); return v.empty()?0:v.back(); }
static bool Resolve(u32 o,const std::string& path,Prop& p,u32& a){ u32 k=Rd<u32>(o+offClass); a=o; std::stringstream ss(path); std::string part; bool first=true;
  while(std::getline(ss,part,'.')){ int idx=-1; size_t br=part.find('['); if(br!=std::string::npos){idx=atoi(part.c_str()+br+1);part=part.substr(0,br);}
    if(!first){ if(p.type=="StructProperty")k=StructOf(p); else { a=Rd<u32>(a); if(!a)return false; k=Rd<u32>(a+offClass);} } first=false;
    if(!FindProp(k,part.c_str(),p))return false; a+=p.offset; if(idx>=0&&p.type=="ArrayProperty"){ TArr r=Rd<TArr>(a); if(idx>=r.num)return false; p=InnerOf(p); a=r.data+idx*p.elem; } } return true; }
static bool NameId(const std::string& s,int out[2]){ TArr t=*(TArr*)gNames; for(int i=0;i<t.num;i++){ int f[2]={i,0}; if(NameAt((u32)f)==s){out[0]=i;out[1]=0;return true;} } return false; }
static std::deque<std::wstring> keep;
// UTF-8, or one byte per letter if it isn't
static std::wstring Wide(const std::string& v){ int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),(int)v.size(),0,0); std::wstring w; if(n>0){ w.resize(n); MultiByteToWideChar(CP_UTF8,0,v.data(),(int)v.size(),&w[0],n); } else for(char c:v)w+=(wchar_t)(unsigned char)c; return w; }
static bool Put(const Prop& p,u32 a,const std::string& v){ const std::string& t=p.type;
  if(t=="IntProperty")*(int*)a=atoi(v.c_str()); else if(t=="FloatProperty")*(float*)a=(float)atof(v.c_str()); else if(t=="ByteProperty")*(u8*)a=(u8)atoi(v.c_str());
  else if(t=="BoolProperty"){ if(v=="true"||v=="1")*(u32*)a|=p.mask; else *(u32*)a&=~p.mask; } else if(t=="NameProperty"){ return NameId(v,(int*)a); }
  else if(t=="StrProperty"){ keep.push_back(Wide(v)); if(keep.size()>50)keep.pop_front(); TArr r={(u32)keep.back().c_str(),(int)keep.back().size()+1,(int)keep.back().size()+1}; *(TArr*)a=r; }
  else if(t=="ObjectProperty"||t=="ClassProperty"||t=="ComponentProperty")*(u32*)a=v=="None"?0:Target(v);
  else if(t=="StructProperty"){ float f[4]={0}; int n=sscanf(v.c_str(),"%f,%f,%f,%f",f,f+1,f+2,f+3); auto ps=Props(StructOf(p)); for(int i=0;i<n&&i<(int)ps.size();i++){ if(ps[i].type=="IntProperty")*(int*)(a+ps[i].offset)=(int)f[i]; else *(float*)(a+ps[i].offset)=f[i]; } }
  else return false; return true; }
static std::string CallText(u32 o,const std::string& fn,const std::vector<std::string>& args,bool hooked=false){ u32 f=FindFunc(Rd<u32>(o+offClass),fn.c_str()); if(!f)return "no function"; static u8 buf[4096]; memset(buf,0,sizeof buf); auto ps=Props(f); size_t i=0; for(auto& p:ps){ if(i<args.size()&&PName(p)!="ReturnValue"){ if(args[i]!="_"&&!Put(p,(u32)buf+p.offset,args[i]))return "bad argument "+PName(p); i++; } } WORD num=Rd<WORD>(FuncNumAddr(f)); if(num)*(WORD*)FuncNumAddr(f)=0; /* numbered natives are skipped by ProcessEvent */ if(hooked)((Fn3)cands[peSlot])(o,0,f,(u32)buf,0); else Call(o,f,buf); if(num)*(WORD*)FuncNumAddr(f)=num; std::string r="ok"; for(auto& p:ps) if(PName(p)=="ReturnValue") r="ReturnValue="+Show(p,(u32)buf+p.offset); return r; }

// ---- locks ----
static std::set<std::string> lockedDims; static std::set<std::string> locks; // categories that are locked now, see CATS in locks.h
static int blockedGrabs;
static std::string MeshOf(u32 actor){ Prop p; u32 a; if(Resolve(actor,"StaticMeshComponent.StaticMesh",p,a)) return Name(Rd<u32>(a)); return ""; }
static bool IsSafe(u32 actor){ return actor&&IsA(actor,"TryKActor")&&MeshOf(actor).find("safe")!=std::string::npos; }
// The player the game is updating right now (set by the hook). Never remember it across a map change: the old one is deleted.
static u32 PC(){ int i=livePc?Rd<int>(livePc+0x20,-1):-1; return i>=0&&i<Count()&&Obj(i)==livePc?livePc:0; }
#include "locks.h"
static void ApplyLocks(u32 c){ Prop p; u32 a;
  // remember what we took away in this level, so an unlock gives back only what the level itself allows
  static std::set<std::string> taken; static int lvl=-1; if(Resolve(c,"LevelEnum",p,a)){ int l=Rd<u8>(a); if(l!=lvl){ lvl=l; taken.clear(); } }
  for(auto& d:lockedDims) if(Resolve(c,"CurrentAllowedDimensions.bAllow"+d,p,a)&&(Rd<u32>(a)&p.mask)){ *(u32*)a&=~p.mask; taken.insert(d); }
  for(auto i=taken.begin();i!=taken.end();) if(!lockedDims.count(*i)){ if(Resolve(c,"CurrentAllowedDimensions.bAllow"+*i,p,a))*(u32*)a|=p.mask; i=taken.erase(i); } else ++i;
  ObjectLocks(c); }
// ---- checks ----
#include "levels.h"
static bool ap; // true once the Archipelago client has taken over
static std::string Unquote(std::string s){ if(s.find("ReturnValue=")==0)s=s.substr(12); if(s.size()>1&&s[0]=='"')s=s.substr(1,s.size()-2); return s; }
static std::string Title(const std::string& map){ std::string m=Unquote(map); for(auto& t:TITLES)if(m==t[0])return t[1]; return m; }
static void Note(const std::string& s);
static std::map<std::string,std::string> seen; static bool primed;
// The results of all levels and collectibles, as raw bytes: only when these change is there anything to work out.
static bool Changed(u32 c){ static std::string was; std::string now; Prop p; u32 a; for(auto n:{"MasterLevelList","MasterCollectibleList"})if(Resolve(c,n,p,a)){ TArr l=Rd<TArr>(a); int e=InnerOf(p).elem; if(l.num>0&&l.num<=200&&e>0&&e<4096){ size_t at=now.size(); now.resize(at+l.num*e); if(!SafeRead((void*)l.data,&now[at],l.num*e))return true; } } if(now==was)return false; was=now; return true; }
static void Watch(u32 c){ static DWORD last; DWORD t=GetTickCount(); if(t-last<250)return; last=t; Prop p; u32 a; if(!Changed(c))return; std::map<std::string,std::string> now;
  if(Resolve(c,"MasterLevelList",p,a)){ TArr r=Rd<TArr>(a); Prop in=InnerOf(p); auto ps=Props(StructOf(in)); for(int i=0;i<r.num&&i<200;i++){ std::string nm; std::map<std::string,std::string> v; for(auto& q:ps)v[PName(q)]=Show(q,r.data+i*in.elem+q.offset,1); nm=v["LevelName"]; for(auto k:{"BestTime","LeastShiftsUsed","FinishedWithoutDying"})now["level "+nm+" "+k]=v[k]; } }
  if(Resolve(c,"MasterCollectibleList",p,a)){ TArr r=Rd<TArr>(a); Prop in=InnerOf(p); auto ps=Props(StructOf(in)); for(int i=0;i<r.num&&i<200;i++){ std::string id,f; for(auto& q:ps){ if(PName(q)=="CollectibleId")id=Show(q,r.data+i*in.elem+q.offset); if(PName(q)=="bIsCollected")f=Show(q,r.data+i*in.elem+q.offset); } now["collectible "+id]=f; } }
  if(now.empty())return; if(primed) for(auto& k:now) if(seen.count(k.first)&&seen[k.first]!=k.second) { Event(k.first+": "+seen[k.first]+" -> "+k.second); std::string f=k.first; size_t e=f.rfind(" BestTime");
    if(ap)continue; if(f.find("collectible ")==0&&k.second=="true") Note("Collectible found!"); else if(e!=std::string::npos&&k.second!="0"){ std::string l=f.substr(0,e); char t[160]; sprintf(t,"Finished %s in %.1f seconds, best shifts %s",Title(l.substr(6)).c_str(),atof(k.second.c_str()),now[l+" LeastShiftsUsed"].c_str()); Note(t); } } seen=now; primed=true; }

static std::string LogoTest(const std::vector<std::string>& w); static std::string FlashTest(const std::vector<std::string>& w); static std::string Press(char k); static void Note(const std::string& s); static std::string Ap(const std::vector<std::string>& w);
static std::string Run(const std::string& line){ std::vector<std::string> w; { std::string cur; bool qt=false,any=false; for(char ch:line){ if(ch=='"'){qt=!qt;any=true;} else if(ch==' '&&!qt){ if(any||!cur.empty())w.push_back(cur); cur.clear(); any=false; } else cur+=ch; } if(any||!cur.empty())w.push_back(cur); }
  if(w.empty())return ""; char b[64]; std::string r;
  if(w[0]=="inst"&&w.size()>1){ auto v=Instances(w[1].c_str()); r=std::to_string(v.size()); for(size_t i=0;i<v.size()&&i<300;i++){ sprintf(b,"\n@%x ",v[i]); r+=b+ClassName(v[i])+" "+Path(v[i])+(w.size()>2?" mesh="+MeshOf(v[i]):""); } return r; }
  if(w[0]=="props"&&w.size()>1){ u32 o=Target(w[1]); if(!o)return "no object"; for(u32 k=Rd<u32>(o+offClass);k;k=0) for(auto& p:Props(k)) r+=PName(p)+" = "+Show(p,o+p.offset,2)+"\n"; return r; }
  if(w[0]=="get"&&w.size()>2){ u32 o=Target(w[1]),a; Prop p; if(!o)return "no object"; for(size_t i=2;i<w.size();i++) r+=(i>2?"\n":"")+w[i]+" = "+(Resolve(o,w[i],p,a)?Show(p,a):"?"); return r; }
  if(w[0]=="set"&&w.size()>3){ u32 o=Target(w[1]),a; Prop p; if(!o||!Resolve(o,w[2],p,a))return "not found"; return Put(p,a,w[3])?"ok "+Show(p,a):"bad type"; }
  if(w[0]=="fake"&&w.size()>3){ fakeX=(float)atof(w[1].c_str()); fakeY=(float)atof(w[2].c_str()); fakeKey=atoi(w[3].c_str()); return "ok"; }
  if(w[0]=="freed")return std::to_string(freed)+" fields in freed lists, "+std::to_string(saved)+" already used for something else";
  if(w[0]=="drawn"){ std::string s; for(auto& l:drawn)s+=l+"\n"; return s; }
  if(w[0]=="flash"&&w.size()>2)return FlashTest(w);
  if(w[0]=="logo"&&w.size()>4)return LogoTest(w);
  if(w[0]=="call"&&w.size()>2){ u32 o=Target(w[1]); if(!o)return "no object"; return CallText(o,w[2],std::vector<std::string>(w.begin()+3,w.end())); }
  if(w[0]=="fire"&&w.size()>2){ u32 o=Target(w[1]); if(!o)return "no object"; return CallText(o,w[2],std::vector<std::string>(w.begin()+3,w.end()),true); } // like call, but through the hook, as the game does it
  if(w[0]=="lock"&&w.size()>1){ if(IsCat(w[1]))locks.insert(w[1]); else lockedDims.insert(w[1]); return "locked "+w[1]; }
  if(w[0]=="unlock"&&w.size()>1){ if(IsCat(w[1]))locks.erase(w[1]); else lockedDims.erase(w[1]); return "unlocked "+w[1]; }
  if(w[0]=="func"&&w.size()>2){ for(int i=0;i<Count();i++){ u32 o=Obj(i); if(o&&ClassName(o)=="Function"&&Name(o)==w[2]&&Path(o).find(w[1])!=std::string::npos){ char t[200]; sprintf(t,"%s @%x flags %x ext %x native %x repoff %x\n",Path(o).c_str(),o,FuncFlags(o),Rd<u32>(o+0xa4),Rd<u32>(o+0xa8),Rd<u32>(o+0xac)); r+=t; } } return r; }
  if(w[0]=="mem"&&w.size()>2){ u32 o=Target(w[1]); if(!o)return "no object"; for(int i=0;i<atoi(w[2].c_str());i+=4){ sprintf(b,"%x:%x ",i,Rd<u32>(o+i)); r+=b; } return r; } // for looking at fields the game keeps to itself
  if(w[0]=="perf"){ char t[160]; for(auto& l:laps){ sprintf(t,"%s: %d times, average %.3f ms, worst %.2f ms, over 2 ms %d times\n",l.first.c_str(),l.second.n,l.second.sum/l.second.n,l.second.worst,l.second.slow); r+=t; } laps.clear(); return r+"objects "+std::to_string(Count()); }
  if(w[0]=="ap"){ Watch_ t("client"); return Ap(w); }
  if(w[0]=="press"&&w.size()>1)return Press(w[1][0]);
  if(w[0]=="events"){ EnterCriticalSection(&cs); for(auto& e:events)r+=e+"\n"; events.clear(); LeaveCriticalSection(&cs); return r.empty()?"none":r; }
  return "?"; }
// ---- play test: on-screen messages and hotkeys, only while the game window is active: Insert Heavy, Home Fluffy, PageUp SlowMo, Delete ReverseGrav, End safes, PageDown opens A08 ----
static std::deque<std::string> notes; static DWORD noteAt;
static void Note(const std::string& s){ Log("NOTE %s",s.c_str()); notes.push_back(s); }
static DWORD noteGap=4500;
static void Notes(u32 c){ while(notes.size()>8)notes.pop_front(); if(notes.empty()||GetTickCount()-noteAt<noteGap)return; Prop p; u32 a,h; if(!Resolve(c,"myHUD",p,a)||!(h=Rd<u32>(a)))return;
  if(!Resolve(h,"HudMovie",p,a)||!Rd<u32>(a))return; u32 m=Rd<u32>(a); if(!Resolve(m,"bMovieIsOpen",p,a)||!(Rd<u32>(a)&p.mask))return;
  std::string t; for(char ch:notes.front()) t+=ch=='<'?"&lt;":ch=='>'?"&gt;":ch=='&'?"&amp;":std::string(1,ch); CallText(m,"DisplayHandledMessageboxMessage",{t}); if(Resolve(h,"TimeLeftForHUDMessage",p,a)){ float sec=4+(t.size()>40?(t.size()-40)/14.f:0); *(float*)a=sec; noteGap=(DWORD)(sec*1000)+500; } notes.pop_front(); noteAt=GetTickCount(); }
static std::string Press(char k){ static const char* d[]={"Heavy","Fluffy","SlowMo","ReverseGrav"}; std::string n;
  if(k>='1'&&k<='4'){ n=d[k-'1']; bool on=!lockedDims.count(n); Run((on?"lock ":"unlock ")+n); n+=on?" is now LOCKED":" is unlocked"; }
  else if(k=='5'){ if(!locks.erase("safes"))locks.insert("safes"); n=locks.count("safes")?"Safes are now LOCKED":"Safes are unlocked"; }
  else if(k=='0'){ Run("call TryPlayerController SetPlayerCurrentLevelID 13"); Run("set TryGFxBase OpenMenuLevelDestination 1"); Run("call TryGFxBase OpenLevelFromMenu"); return "opening A08"; }
  else return "?"; Note(n); return n; }
static void Keys(){ static const int vk[6]={VK_NEXT,VK_INSERT,VK_HOME,VK_PRIOR,VK_DELETE,VK_END}; static bool was[6]; DWORD pid=0; GetWindowThreadProcessId(GetForegroundWindow(),&pid); bool ok=pid==GetCurrentProcessId(); for(int i=0;i<6;i++){ bool d=ok&&(GetAsyncKeyState(vk[i])&0x8000); if(d&&!was[i])Press('0'+i); was[i]=d; } }
#include "ap.h"
#include "menu.h"
#include "ending.h"
#include "deaths.h"
// Logos, seizure and autosave screens: tell the game its menu was shown before, right before the first of these screens starts.
// The game then skips them itself, as it does when you come back to the menu later on.
static void SkipIntro(u32 obj,u32 fn){ static int seen; if(seen>=8)return; static std::map<u32,bool> isStart; auto i=isStart.find(fn); if(i==isStart.end())i=isStart.emplace(fn,Name(fn)=="Start").first; if(!i->second)return;
  std::string k=ClassName(obj); if(k!="TryGFxUI_StartupMovie"&&k!="TryGFxUI_MainMenu")return; seen++;
  for(u32 c:Instances("TryPlayerController")){ Prop p; u32 a; if(Resolve(c,"Player",p,a)&&Rd<u32>(a)) { std::string was=CallText(c,"HasPlayedMainMenuOnce",{}),now=(CallText(c,"SetHasPlayedMainMenuOnce",{"true"}),CallText(c,"HasPlayedMainMenuOnce",{})); Log("intro: %s starts, flag %s, now %s",k.c_str(),was.c_str(),now.c_str()); } } }
static void Tick(bool paused){ Watch_ all("all"); u32 c=PC(); if(c){ { Watch_ w("locks"); ApplyLocks(c); } { Watch_ w("results"); Watch(c); } if(ap)MenuTitle(); MenuDraw(c); { Watch_ w("overview"); Overview(c); } if(!paused){ { Watch_ w("notes"); Notes(c); OldLines(c); } if(practice){ Watch_ w("practice"); PracticeTick(c); } if(ap){ DeathTick(c); { Watch_ w("route"); Route(c); } { Watch_ w("gate"); Gate(c); } Ending(c); } else Keys(); } } for(;;){ Cmd* k=0; EnterCriticalSection(&cs); if(!q.empty()){k=q.front();q.pop_front();} LeaveCriticalSection(&cs); if(!k)break; k->out=Run(k->in); SetEvent(k->done); } }
static DWORD WINAPI Client(void* v){ SOCKET s=(SOCKET)v; std::string buf; char b[2048]; int n; while((n=recv(s,b,sizeof b,0))>0){ buf.append(b,n); size_t e; while((e=buf.find('\n'))!=std::string::npos){ Cmd* c=new Cmd; c->in=buf.substr(0,e); buf.erase(0,e+1); while(!c->in.empty()&&c->in.back()=='\r')c->in.pop_back(); c->done=CreateEventA(0,1,0,0); EnterCriticalSection(&cs); q.push_back(c); LeaveCriticalSection(&cs); std::string out="timeout"; if(WaitForSingleObject(c->done,20000)==0){ out=c->out; CloseHandle(c->done); delete c; } out+="\n.\n"; send(s,out.c_str(),(int)out.size(),0); } } closesocket(s); return 0; }
void StartBridge(){ InitializeCriticalSection(&cs); for(size_t i=0;i<cands.size()&&i<4;i++)Install((int)i); WSADATA w; WSAStartup(0x202,&w); SOCKET l=socket(AF_INET,SOCK_STREAM,0); sockaddr_in a={0}; a.sin_family=AF_INET; a.sin_port=htons((u_short)(getenv("QCAP_PORT")?atoi(getenv("QCAP_PORT")):38200)); a.sin_addr.s_addr=htonl(INADDR_LOOPBACK); if(bind(l,(sockaddr*)&a,sizeof a)){Log("bind failed");return;} listen(l,2); Log("listening on 127.0.0.1:%d",ntohs(a.sin_port)); for(;;){ SOCKET s=accept(l,0,0); if(s==INVALID_SOCKET)break; CreateThread(0,0,Client,(void*)s,0,0); } }

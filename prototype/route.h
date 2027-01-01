// ---- hallways (included by ap.h) ----
// Each wing has a list: level, hallway, level, hallway... The game looks up what comes after the current one when the hallway's door closes behind you.
// So keep the place after the next hallway filled with the level the player should go to. A new map starts with the game's own list again.
static bool IsHall(const std::string& m){ size_t h=m.find("_h"); return m.compare(0,8,"try_wing")==0&&h!=std::string::npos&&h+2<m.size()&&isdigit((u8)m[h+2]); }
static std::string PackageOf(u32 stream){ Prop p; u32 a; return stream&&Resolve(stream,"PackageName",p,a)?NameAt(a):""; }
// Memory that belongs to the game, so the game can free it later: let it make a text of the right length and keep that.
static u32 GameMemory(u32 c,int bytes){ u32 f=FindFunc(Rd<u32>(c+offClass),"Caps"); if(!f)return 0; std::wstring s(bytes/2+8,L'x'); static u8 buf[256]; memset(buf,0,sizeof buf); int out=-1; for(auto& p:Props(f)){ if(PName(p)=="ReturnValue")out=p.offset; else if(p.type=="StrProperty"){ TArr t={(u32)s.c_str(),(int)s.size()+1,(int)s.size()+1}; *(TArr*)(buf+p.offset)=t; } } if(out<0)return 0;
  WORD num=Rd<WORD>(FuncNumAddr(f)); if(num)*(WORD*)FuncNumAddr(f)=0; Call(c,f,buf); if(num)*(WORD*)FuncNumAddr(f)=num; TArr t=*(TArr*)(buf+out); return t.data&&t.max*2>=bytes&&t.data!=(u32)s.c_str()?t.data:0; }
// Makes the lists of this map long, by repeating hallways and levels, so that every level has a hallway behind it. Which level really follows is chosen below.
static void Extend(u32 c,const std::vector<u32>& lists){ const int N=240; Prop p; u32 a; std::vector<u64> best; std::map<u32,std::vector<u64>> own;
  for(u32 o:lists){ if(!Resolve(o,"LevelList",p,a))return; TArr l=Rd<TArr>(a); std::vector<u64> v; for(int i=0;i<l.num&&i<400;i++)v.push_back(Rd<u64>(l.data+8*i)); if(v.size()<4||v.size()>=N||v.size()%2)continue; own[o]=v; if(v.size()>best.size())best=v; }
  for(auto& k:own){ std::vector<u64> v=k.second; u64 end=v.back(); v.pop_back(); const auto& src=k.second.size()>=10?k.second:best; if(src.size()<10)continue; size_t was=v.size(); // level, hallway, level ... level
    for(size_t i=1;v.size()+3<(size_t)N;i=i+2<src.size()-1?i+2:1){ if(!IsHall(Lower(NameAt((u32)&src[i])))||v[v.size()-2]==src[i])continue; v.push_back(src[i]); v.push_back(src[i+1]); } v.push_back(end);
    u32 m=GameMemory(c,(int)v.size()*8); if(!m||!Resolve(k.first,"LevelList",p,a)){ Log("route: no memory for a longer list"); continue; } memcpy((void*)m,v.data(),v.size()*8); TArr n={m,(int)v.size(),(int)v.size()}; *(TArr*)a=n; Log("route: list of %d made %d long",(int)was+1,(int)v.size()); } }
static std::string walkedOut; // the level whose exit has just closed behind the player
static void Route(u32 c){ static DWORD last; DWORD t=GetTickCount(); if(t-last<100)return; last=t; Prop p; u32 a;
  static int world=-1; static std::map<std::string,u64> known; static std::vector<u32> lists; static std::string told;
  if(world!=WorldNo(c)){ world=WorldNo(c); known.clear(); lists.clear(); told.clear(); inHall=false; }
  if(Path(c).find("try_hub")!=0)return;
  if(lists.empty()){ for(u32 o:Instances("TrySeqAct_LevelLoadingList"))if(Path(o).find("try_hub")==0)lists.push_back(o); if(lists.empty())return; Extend(c,lists); }
  if(known.empty())for(u32 s:Instances("LevelStreamingKismet"))if(Resolve(s,"PackageName",p,a))known[Lower(NameAt(a))]=Rd<u64>(a);
  for(u32 o:lists){ if(!Alive(o)){ lists.clear(); return; } u32 cur,next=0,prev=0; if(!Resolve(o,"CurrentLevelStreaming",p,a)||!(cur=Rd<u32>(a)))continue; if(Resolve(o,"NextLevelStreaming",p,a))next=Rd<u32>(a); if(Resolve(o,"PreviousLevelStreaming",p,a))prev=Rd<u32>(a);
    if(!Resolve(o,"LevelList",p,a))return; TArr l=Rd<TArr>(a); if(l.num<4||l.num>400)return; auto at=[&](int i){ return Lower(NameAt(l.data+8*i)); };
    bool was=inHall; inHall=IsHall(Lower(PackageOf(cur))); if(inHall&&!was)for(auto& x:TITLES)if(Lower(x[0])==Lower(PackageOf(prev)))walkedOut=x[0]; std::string now=Lower(PackageOf(cur)),after=Lower(PackageOf(next)),from,hall;
    if(IsHall(now)){ from=Lower(PackageOf(prev)); hall=now; if(!after.empty()){ std::string m; for(auto& x:TITLES)if(Lower(x[0])==after)m=x[0]; if(!m.empty()&&told!=m&&openMaps.count(m)){ told=m; Log("route: hallway %s leads to %s",hall.c_str(),m.c_str()); Note("Next up: "+Title(m)); } return; } } // already chosen
    else { from=now; hall=after; told.clear(); if(!IsHall(hall))return; }
    std::string id; for(auto& x:TITLES)if(Lower(x[0])==from)id=x[0]; if(id.empty())return;
    std::string to=NextLevel(id,&known); // each DLC is a map of its own: only levels in this map can follow a hallway
    if(to.empty()||!known.count(Lower(to))||!known.count(from))return; u64 want=known[Lower(to)];
    // The game counts its place in the list itself, so only the entry after the next hallway may change. A level with this hallway behind it can be in the list more than once.
    int n=0; for(int i=0;i+3<l.num;i++)if(at(i)==from&&at(i+1)==hall&&IsHall(at(i+3))&&Rd<u64>(l.data+8*(i+2))!=want){ *(u64*)(l.data+8*(i+2))=want; n++; }
    if(n)Log("route: after %s (%s) comes %s",from.c_str(),hall.c_str(),to.c_str()); return; } }

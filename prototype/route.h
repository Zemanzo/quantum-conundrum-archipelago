// ---- hallways (included by ap.h) ----
// Each wing has a list: level, hallway, level, hallway... The game looks up what comes after the current one when the hallway's door closes behind you.
// So keep the place after the next hallway filled with the level the player should go to. A new map starts with the game's own list again.
static bool IsHall(const std::string& m){ size_t h=m.find("_h"); return m.compare(0,8,"try_wing")==0&&h!=std::string::npos&&h+2<m.size()&&isdigit((u8)m[h+2]); }
static std::string PackageOf(u32 stream){ Prop p; u32 a; return stream&&Resolve(stream,"PackageName",p,a)?NameAt(a):""; }
static void Route(u32 c){ static DWORD last; DWORD t=GetTickCount(); if(t-last<100)return; last=t; Prop p; u32 a;
  static int world=-1; static std::map<std::string,u64> known; static std::vector<u32> lists; static std::string told;
  if(world!=WorldNo(c)){ world=WorldNo(c); known.clear(); lists.clear(); told.clear(); inHall=false; }
  if(Path(c).find("try_hub")!=0)return;
  if(lists.empty()){ for(u32 o:Instances("TrySeqAct_LevelLoadingList"))if(Path(o).find("try_hub")==0)lists.push_back(o); if(lists.empty())return; }
  if(known.empty())for(u32 s:Instances("LevelStreamingKismet"))if(Resolve(s,"PackageName",p,a))known[Lower(NameAt(a))]=Rd<u64>(a);
  for(u32 o:lists){ if(!Alive(o)){ lists.clear(); return; } u32 cur,next=0,prev=0; if(!Resolve(o,"CurrentLevelStreaming",p,a)||!(cur=Rd<u32>(a)))continue; if(Resolve(o,"NextLevelStreaming",p,a))next=Rd<u32>(a); if(Resolve(o,"PreviousLevelStreaming",p,a))prev=Rd<u32>(a);
    if(!Resolve(o,"LevelList",p,a))return; TArr l=Rd<TArr>(a); if(l.num<6||l.num>100)return; auto at=[&](int i){ return Lower(NameAt(l.data+8*i)); };
    inHall=IsHall(Lower(PackageOf(cur))); std::string now=Lower(PackageOf(cur)),after=Lower(PackageOf(next)),from,hall;
    if(IsHall(now)){ from=Lower(PackageOf(prev)); hall=now; if(!after.empty()){ std::string m; for(auto& x:TITLES)if(Lower(x[0])==after)m=x[0]; if(!m.empty()&&told!=m&&openMaps.count(m)){ told=m; Log("route: hallway %s leads to %s",hall.c_str(),m.c_str()); Note("Next up: "+Title(m)); } return; } } // already chosen
    else { from=now; hall=after; told.clear(); if(!IsHall(hall))return; }
    std::string id; for(auto& x:TITLES)if(Lower(x[0])==from)id=x[0]; if(id.empty())return;
    std::string to=NextLevel(id,&known); // each DLC is a map of its own: only levels in this map can follow a hallway
    if(to.empty()||!known.count(Lower(to))||!known.count(from))return; u64 want=known[Lower(to)];
    // The game counts its place in the list itself, so only the entry after the next hallway may change. The last level of a wing has no hallway behind it:
    // keep the game's own level there, Gate then moves you on if that one is locked.
    int k=-1; for(int i=0;i+3<l.num;i++)if(at(i)==from&&at(i+1)==hall){ if(IsHall(at(i+3)))k=i; break; } if(k<0)return;
    if(Rd<u64>(l.data+8*(k+2))==want)return;
    u64 old=Rd<u64>(l.data+8*(k+2)); for(int i=0;i<l.num;i++)if(i!=k+2&&i!=k&&Rd<u64>(l.data+8*i)==want)*(u64*)(l.data+8*i)=old; // every level only once
    *(u64*)(l.data+8*(k+2))=want; Log("route: after %s (%s) comes %s, place %d",from.c_str(),hall.c_str(),to.c_str(),k+2); return; } }

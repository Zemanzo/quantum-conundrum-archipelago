// ---- what happens after a level is finished for real (included by bridge.cpp) ----
// The seed's final level is followed by the credits, whichever level it is, and then the main menu. It's Only A Minor Setback Pt.II has them already, after its film.
// Other levels never show them: after the three that do (see ENDINGS in locks.h) the next level starts, or the level select if there is none.
static const char* EndingOf(const std::string& map){ for(auto& e:ENDINGS)if(map==e[0])return e[0]; return 0; }
// The film levels have a step right before the film that saves the result. In any other level you walk out into a hallway.
static bool JustFinished(const std::string& map){ if(!EndingOf(map)){ bool hit=walkedOut==map; walkedOut.clear(); return hit; }
  static std::map<u32,int> count; static int world=-1; if(world!=WorldNo(PC())){ world=WorldNo(PC()); count.clear(); } bool hit=false; std::map<u32,int> now; Prop p; u32 a;
  for(u32 o:Live("TrySeqAct_LevelSelectCallback")){ std::string n=Path(o); for(auto& e:ENDINGS)if(map==e[0]&&StepOf(n,e[1],e[3])&&Resolve(o,"ActivateCount",p,a)){ now[o]=Rd<int>(a); auto i=count.find(o); if(i!=count.end()&&now[o]>i->second)hit=true; } } count=now; return hit; }
static void Ending(u32 c){ static DWORD last,at,menuAt; static std::string done; static bool credits,list; DWORD t=GetTickCount(); cutEndings=ap&&!goalMap.empty(); keepEnding=goalMap; if(t-last<200)return; last=t; if(goalMap.empty()){ done.clear(); credits=list=false; return; }
  Prop p; u32 a,h=Resolve(c,"myHUD",p,a)?Rd<u32>(a):0,m; if(!Alive(h))return;
  if(Open(h,"MainMenuMovie",m)){ done.clear(); canvas=m; if((!credits&&!list)||FlashNumber("_root.btn_PressStart._x")<=0){ menuAt=t; return; } if(t-menuAt<1500)return;
    if(credits){ credits=false; Log("ending: credits"); CallText(h,"OpenCreditsMovie",{"1"}); } else { list=false; CallText(m,"OnLevelSelectAndStats",{}); } return; }
  menuAt=t; std::string map=LevelNow(c); if(inHall&&!walkedOut.empty())map=walkedOut; if(map.empty())return;
  if(JustFinished(map)){ bool film=EndingOf(map)!=0; Log("finished %s%s",map.c_str(),map==goalMap?", the final level":""); if(map==goalMap){ credits=map!="try_wingD_02"; if(!film){ done=map; at=t; } } else if(film){ done=map; at=t; std::string to=NextLevel(map); Note(to.empty()?"Back to the level select!":"Next up: "+Title(to)); } }
  if(done.empty()||t-at<3000)return; std::string to=credits?"":NextLevel(done); int id=to.empty()?-1:IdOf(c,to); list=!credits&&id<0; done.clear(); Log("ending: on to %s",id>=0?to.c_str():credits?"the credits":"the level select"); if(id>=0)CallText(c,"SetPlayerCurrentLevelID",{std::to_string(id)});
  ResetSubtitles(c,"leaving the level"); if(Resolve(h,"OpenMenuLevelDestination",p,a))*(u8*)a=id>=0?1:0; CallText(h,"OpenLevelFromMenu",{}); }

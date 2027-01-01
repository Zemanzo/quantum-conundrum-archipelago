// ---- locks on things in the levels (included by bridge.cpp) ----
// Counts maps. The game may reuse the same address for the next map's player, so also look at the map's own clock, which starts again.
static int WorldNo(u32 c){ static u32 player; static float at; static int n; Prop p; u32 a; float t=at; if(Resolve(c,"WorldInfo.RealTimeSeconds",p,a))t=Rd<float>(a); if(c!=player||t<at-0.5f)n++; player=c; at=t; return n; }
static int LevelNo(u32 c){ static int world=-1,n; static u8 lvl; int w=WorldNo(c); Prop p; u32 a; u8 l=Resolve(c,"LevelEnum",p,a)?Rd<u8>(a):lvl; if(w!=world||l!=lvl)n++; world=w; lvl=l; return n; }
// Every lock keeps one field of an object on its locked value and remembers what the game wanted there, so an unlock gives exactly that back.
static const char* CATS[]={"safes","furniture","light","birds","scales","buttons","levers","ids","dollis","glass","fans","pads","beams","vats"};
static const char* CATNAMES[]={"Safes","Furniture","Light Items","Drinking Birds","Weighted Buttons","Buttons","Levers","IDS Power","DOLLIs","Breakable Glass","Fans","Launch Pads","Blue Beams","Dodecahedrons and Vats"};
static std::string CatName(const std::string& s){ for(size_t i=0;i<sizeof(CATS)/sizeof(CATS[0]);i++)if(s==CATS[i])return CATNAMES[i]; return s; }
static bool IsCat(const std::string& s){ for(auto c:CATS)if(s==c)return true; return false; }
struct Vec{ float x,y,z; };
struct Field{ int off; u32 mask; };  // mask 0: a whole float
static bool FieldOf(u32 o,const char* name,Field& f){ static std::map<std::pair<u32,std::string>,Field> known; u32 k=Rd<u32>(o+offClass); auto key=std::make_pair(k,std::string(name)); auto i=known.find(key); if(i==known.end()){ Prop p; Field n={-1,0}; if(FindProp(k,name,p)){ n.off=p.offset; n.mask=p.type=="BoolProperty"?p.mask:0; } i=known.emplace(key,n).first; } f=i->second; return f.off>=0; }
static bool Exists(u32 o){ int i=o?Rd<int>(o+0x20,-1):-1; return i>=0&&i<Count()&&Obj(i)==o; }
struct Held{ std::string cat; u32 obj,cls,mask,locked,wanted; u32 list,data; int index; }; // list: the field is in the memory of a list of the object, which the game can free while the object still exists
static std::map<u32,Held> held; // address of the field -> its lock
static u32 Get(u32 at,u32 mask){ u32 v=Rd<u32>(at); return mask?(v&mask?1:0):v; }
static void Set(u32 at,u32 mask,u32 v){ u32 old=Rd<u32>(at),x=mask?(v?old|mask:old&~mask):v; if(x!=old)*(u32*)at=x; }
static bool Same(const Held& h){ if(!Exists(h.obj)||Rd<u32>(h.obj+offClass)!=h.cls)return false; if(!h.list)return true; TArr t=Rd<TArr>(h.obj+h.list); return t.data==h.data&&h.index<t.num; }
static int freed,saved; // for tests: fields in lists that the game has freed, and how many of those had other contents by then
static void HoldAt(u32 o,const char* cat,u32 at,u32 mask,u32 lockedValue,u32 list=0,u32 data=0,int index=0){ auto i=held.find(at); if(i!=held.end()){ if(i->second.obj==o&&Same(i->second))return; held.erase(i); } Held h={cat,o,Rd<u32>(o+offClass),mask,lockedValue,Get(at,mask),list,data,index}; held[at]=h; Set(at,mask,lockedValue); }
static void Hold(u32 o,const char* cat,const char* field,u32 lockedValue){ Field f; if(FieldOf(o,field,f))HoldAt(o,cat,o+f.off,f.mask,lockedValue); }
// Restarting a level copies its logic, with our cuts in it. So don't take what a wire is now for what it should be: they are all whole, but for these.
static u32 ShipsCut(u32 o,int n){ if(n)return 0; std::string p=Path(o); auto is=[&](const char* level,const char* step){ size_t k=strlen(step); return p.find(level)!=std::string::npos&&p.size()>k&&!p.compare(p.size()-k,k,step); };
  return is("wingA_13",".TrySeqAct_ActorFactory_5")||is("wingE_04",".SeqEvent_Touch_30")||is("wingF_04",".SeqEvent_Touch_28")||is("wingF_04",".SeqEvent_Touch_7"); }
// Cuts one wire (an entry of InputLinks or OutputLinks) of a step in the level's logic.
static void HoldLink(u32 o,const char* cat,const char* list,int n){ Prop p,q; u32 a,at; if(!Resolve(o,list,p,a)||!Resolve(o,std::string(list)+"["+std::to_string(n)+"].bDisabled",q,at))return; HoldAt(o,cat,at,q.mask,1,a-o,Rd<TArr>(a).data,n); held[at].wanted=ShipsCut(o,n); }
static u32 F32(float v){ return *(u32*)&v; }
// Near the end of a fan's stream the level often has a wind field of its own that carries objects the last bit, or keeps them down. It belongs to the fan when it is in line with it.
static bool InLevel(u32 o);
static bool FanField(u32 o){ static std::map<u32,bool> known; static int lvl=-1; if(lvl!=LevelNo(PC())){ lvl=LevelNo(PC()); known.clear(); } auto i=known.find(o); if(i!=known.end())return i->second;
  auto num=[](u32 x,const char* n){ Prop p; u32 a; return Resolve(x,n,p,a)?Rd<float>(a):0.f; }; float x=num(o,"Location.X"),y=num(o,"Location.Y"),ext=num(o,"RoughExtentX"); if(num(o,"RoughExtentY")>ext)ext=num(o,"RoughExtentY"); bool hit=false;
  for(u32 f:Live("TryFan")){ if(!InLevel(f)||Path(f).substr(0,12)!=Path(o).substr(0,12))continue; Prop p; u32 a; if(!Resolve(f,"Rotation.Pitch",p,a)||(((Rd<int>(a)+8192)>>14)&3))continue; if(!Resolve(f,"Rotation.Yaw",p,a))continue; double w=Rd<int>(a)*3.14159265/32768,dx=x-num(f,"Location.X"),dy=y-num(f,"Location.Y"),along=dx*cos(w)+dy*sin(w),side=fabs(dy*cos(w)-dx*sin(w));
    if(side<600&&along>0&&along-ext<num(f,"Range")+300)hit=true; }
  if(!Live("TryFan").empty())known[o]=hit; return hit; }
static std::string LowMesh(u32 o){ std::string m=MeshOf(o); for(auto& c:m)c=(char)tolower(c); return m; }
// What a carried object counts as, or nothing.
static const char* CarryCat(u32 o){ if(IsA(o,"TryBird"))return "birds"; if(IsA(o,"TryKey")||IsA(o,"TryBouncePad")||IsA(o,"TryFan")||IsA(o,"TryConveyorBelt"))return 0; std::string m=LowMesh(o); auto has=[&](const char* s){ return m.find(s)!=std::string::npos; };
  if(has("safe"))return "safes"; if(has("enlighten_sphere")||has("sphere_enlighten")||has("dodec"))return "vats"; if(has("chair")||has("table")||has("couch")||has("ottoman")||has("trunk")||has("armor")||has("pedastal")||has("spear"))return "furniture"; if(has("cardboard")||has("book")||has("urn")||has("lamp")||has("vase"))return "light"; return 0; }
// Hallways between levels have buttons too; those must always work.
static bool InLevelSlow(u32 o); static std::unordered_map<u32,bool> inLevel; // emptied for every new level
static bool InLevel(u32 o){ auto i=inLevel.find(o); if(i!=inLevel.end())return i->second; return inLevel[o]=InLevelSlow(o); }
static bool InLevelSlow(u32 o){ std::string p=Path(o); if(p.compare(0,8,"try_wing"))return false; size_t e=p.find('.'); std::string m=p.substr(0,e); size_t h=m.find("_h"); return h==std::string::npos||!isdigit((u8)m[h+2]); }
static std::vector<Vec> vats; // where the vats of this level are
static bool inHall; // between two levels; the next one is already loaded then
static bool probeAll; // practice mode looks once at everything that could be locked
// ---- locked furniture is not there at all ----
// Pieces are hidden and parked far below their place, without physics; after an unlock they are back where they were. The level can also bring
// new ones, bring one back (a reset) or put a whole room to sleep, so keep looking.
struct Gone{ u32 cls; Vec home,park; u32 phys; std::string cat; }; static std::map<u32,Gone> gone; static std::vector<u32> fresh; // fresh: made this moment
static void Num(char* b,const Vec& v){ sprintf(b,"%f,%f,%f",v.x,v.y,v.z); }
static bool Flag(u32 o,const char* n){ Field f; return FieldOf(o,n,f)&&Get(o+f.off,f.mask); }
static bool InHallway(u32 o){ std::string p=Path(o); if(p.find(".PersistentLevel.")==std::string::npos)return true; /* a template that copies are made from */ if(!p.compare(0,8,"hallway_"))return true; std::string m=p.substr(0,p.find('.')); size_t h=m.find("_h"); return !m.compare(0,8,"try_wing")&&h!=std::string::npos&&isdigit((u8)m[h+2]); }
// Part of the world, with a physics body? Pieces of a level that is still loading are not, and touching those crashes the game.
static bool Ready(u32 o){ Prop p; u32 a; return Resolve(o,"StaticMeshComponent.bAttached",p,a)&&(Rd<u32>(a)&p.mask)&&Resolve(o,"StaticMeshComponent.BodyInstance",p,a)&&Rd<u32>(a); }
static void Vanish(u32 c,u32 o){ Prop p; u32 a; char b[96]; if(!Ready(o))return; if(!Resolve(o,"Location",p,a))return; Vec l=Rd<Vec>(a); auto i=gone.find(o); if(i==gone.end()){ if(Flag(o,"bHidden")||Flag(o,"bDeleteMe")||!IsA(o,"TryKActor")||InHallway(o))return; const char* k=CarryCat(o); Gone g={Rd<u32>(o+offClass),l,l,10,k?k:""}; i=gone.emplace(o,g).first; }
  Gone& g=i->second; if(Resolve(c,"CurrentlyGrabbedObject",p,a)&&Rd<u32>(a)==o)CallText(c,"ManualDrop",{}); if(Resolve(o,"Physics",p,a)&&Rd<u8>(a))g.phys=Rd<u8>(a); g.home=l; g.park={l.x,l.y,l.z-20000};
  static bool tell=getenv("QCAP_TRACE")!=0; auto T=[&](const char* w){ if(tell)Log("vanish %x %s %s at %.0f %.0f %.0f phys %u delete %d",o,Path(o).c_str(),w,l.x,l.y,l.z,g.phys,Flag(o,"bDeleteMe")); };
  T("physics"); CallText(o,"SetPhysics",{"0"}); T("hide"); CallText(o,"SetHidden",{"true"}); T("move"); Num(b,g.park); CallText(o,"SetLocation",{b}); T("done"); }
// The game saves how an object starts, to put it back that way when you die or restart the puzzle. What was saved while it was locked has to be made good, or the lock comes back with every restart.
static void SetSaved(u32 o,const char* n,u32 v){ Field f; if(FieldOf(o,n,f))Set(o+f.off,f.mask,v); }
static void SavedPhysics(u32 o,const char* n,u32 v){ Prop p; u32 a; if(Resolve(o,n,p,a)&&!Rd<u8>(a))*(u8*)a=(u8)v; }
static const char* const SAVED[][2]={{"bActorNotGrabbable","bInitActorNotGrabbable"},{"bActorNotGrabbable","bStartActorNotGrabbable"},{"bActive","bInitActive"},{"bActive","bStartActive"},{"bActive","bActiveAtInit"},{"bActive","bActiveAtStart"},{"bOn","bInitOn"},{"bOn","bStartOn"},{"TimerToWaitUpright","TimerToWaitUprightInit"},{"TimerToWaitUpright","TimerToWaitUprightStart"}}; // a field that gets locked, and the fields of the same object where the game saves it: Init at a checkpoint, Start at the start of the puzzle
static void Released(u32 at,const Held& h){ Set(at,h.mask,h.wanted); if(h.list)return; for(auto& s:SAVED){ Field f; if(FieldOf(h.obj,s[0],f)&&at==h.obj+f.off&&h.mask==f.mask)SetSaved(h.obj,s[1],h.wanted); } }
static void Return(u32 o,const Gone& g){ if(!Ready(o))return; char b[96]; Num(b,g.home); CallText(o,"SetLocation",{b}); if(Flag(o,"bDormant"))return; SavedPhysics(o,"InitPhysics",g.phys); SavedPhysics(o,"StartPhysics",g.phys); SetSaved(o,"bHiddenAtReset",0); SetSaved(o,"bHiddenAtStart",0); CallText(o,"SetHidden",{"false"}); char n[8]; sprintf(n,"%u",g.phys); CallText(o,"SetPhysics",{n}); Prop p; u32 a; if(Resolve(o,"StaticMeshComponent",p,a)&&Rd<u32>(a)){ CallText(Rd<u32>(a),"WakeRigidBody",{}); } }
// Rarely, the physics engine moves a piece that just came back to where it was parked. Look again for a few seconds.
static std::map<u32,std::pair<Gone,DWORD>> back;
static void StillBack(){ for(auto i=back.begin();i!=back.end();){ u32 o=i->first; Gone& g=i->second.first; if(!Exists(o)||Rd<u32>(o+offClass)!=g.cls||Flag(o,"bDeleteMe")||GetTickCount()-i->second.second>5000||gone.count(o)){ i=back.erase(i); continue; }
    Prop p; u32 a; if(Resolve(o,"Location",p,a)){ Vec l=Rd<Vec>(a); if(fabsf(l.x-g.park.x)+fabsf(l.y-g.park.y)<2000&&fabsf(l.z-g.park.z)<3000){ Log("unlock: %s was back in the parking place, moving it again",Path(o).c_str()); CallText(o,"SetPhysics",{"0"}); Return(o,g); } } ++i; } }
// These kinds are gone while they're locked. The others stay where they are, but can't be used.
static bool Removed(const char* k){ return k&&(!strcmp(k,"furniture")||!strcmp(k,"safes")); }
static void Furniture(u32 c){ StillBack(); for(u32 o:fresh)if(Exists(o)&&IsA(o,"TryKActor")){ const char* k=CarryCat(o); if(Removed(k)&&locks.count(k))Vanish(c,o); } fresh.clear();
  for(auto i=gone.begin();i!=gone.end();){ u32 o=i->first; Gone& g=i->second; if(!Exists(o)||Flag(o,"bDeleteMe")||Rd<u32>(o+offClass)!=g.cls){ i=gone.erase(i); continue; } if(!locks.count(g.cat)){ Return(o,g); back[o]={g,GetTickCount()}; i=gone.erase(i); continue; }
    Prop p; u32 a; if(Resolve(o,"Location",p,a)){ Vec l=Rd<Vec>(a); if(fabsf(l.x-g.park.x)+fabsf(l.y-g.park.y)+fabsf(l.z-g.park.z)>50)Vanish(c,o); else if(!Flag(o,"bHidden"))CallText(o,"SetHidden",{"true"}); } ++i; } }
static std::string Arch(u32 o){ Prop p; u32 a; return Resolve(o,"ObjectArchetype",p,a)?Name(Rd<u32>(a)):""; }
// More things in the game are a TryDolli: doors that robots come out of, and hatches (ar_crate_enter) that drop things on a conveyor belt. Neither looks like a DOLLI, so they keep working.
static bool IsDolli(u32 o){ if(!IsA(o,"TryDolli"))return false; std::string a=Arch(o); return a.find("robot_door")==std::string::npos&&a!="ar_crate_enter"; }
static bool MadeByDolli(u32 o){ Prop p; u32 a; for(int i=0;i<4;i++){ if(!Resolve(o,("VariableLinks["+std::to_string(i)+"].LinkedVariables").c_str(),p,a))break; TArr v=Rd<TArr>(a); for(int k=0;k<v.num&&k<16;k++){ u32 var=Rd<u32>(v.data+4*k),b; Prop q; if(var&&Resolve(var,"ObjValue",q,b))if(u32 d=Rd<u32>(b))if(IsDolli(d))return true; } } return false; }
// Three levels have a film (and credits) behind them and then go to the main menu. Unless it's the final level of the seed, cut that off: the finish has been saved by then. ending.h does what comes after it.
static bool StepOf(const std::string& n,const char* pack,const char* step){ size_t k=strlen(step); return !n.compare(0,strlen(pack),pack)&&n.size()>k&&!n.compare(n.size()-k,k,step)&&n.find(".Prefabs.")==std::string::npos; }
static const char* const ENDINGS[][4]={{"try_wingD_02","try_wingD_02.",".TrySeqAct_FadeToBlack_1",".TrySeqAct_LevelSelectCallback_3"},{"try_wingE_04","try_wingE_04_geo.",".TrySeqAct_FadeToBlack_2",".TrySeqAct_LevelSelectCallback_0"},{"try_wingF_10","try_wingF_10.",".TrySeqAct_FadeToBlack_2",".TrySeqAct_LevelSelectCallback_2"}}; // level, package, the step that starts the film, the step before it that saves the result
static bool cutEndings; static std::string keepEnding; // the level that keeps its ending
static void Scan(){ auto L=[&](const char* c){ return locks.count(c)>0; };
  if(L("safes")||L("furniture")||L("light")||L("birds")||L("vats")) for(u32 o:Live("TryKActor")){ static std::map<u32,std::pair<u32,const char*>> cat; u32 mesh=0; Prop p; u32 a; if(Resolve(o,"StaticMeshComponent.StaticMesh",p,a))mesh=Rd<u32>(a); auto& k=cat[o]; if(k.first!=mesh||!mesh){ k.first=mesh; k.second=CarryCat(o); } if(k.second&&L(k.second)){ Hold(o,k.second,"bActorNotGrabbable",1); if(!probeAll&&Removed(k.second)&&!gone.count(o))fresh.push_back(o); } }
  // Birds that work a button: they stay upright, and their signal to press it is cut. Pressing the button by hand has its own signal.
  if(L("birds")){ for(u32 o:Live("TryBird"))if(InLevel(o))Hold(o,"birds","TimerToWaitUpright",F32(3.f)); for(u32 ev:Live("TrySeqEvent_BirdActions"))if(InLevel(ev))HoldLink(ev,"birds","OutputLinks",0); }
  if(L("scales")) for(u32 o:Live("TryWeighingActor"))if(InLevel(o))Hold(o,"scales","bActive",0);
  if(L("levers")) for(u32 o:Live("TryButton"))if(ClassName(o)=="TryButton"&&InLevel(o)&&Arch(o)=="ar_tech_lever")Hold(o,"levers","bActive",0); // most of them open the exit
  if(L("buttons")) for(u32 o:Live("TryButton"))if(ClassName(o)=="TryButton"&&InLevel(o)&&Arch(o)!="ar_tech_lever")Hold(o,"buttons","bActive",0); // not TryCollectible, which is a button too
  if(L("ids")) for(u32 o:Live("TryDimensionReceptacle"))if(InLevel(o))Hold(o,"ids","bActive",0);
  // The Safe-est Way To Travel: the button that switches to Reverse Gravity also plays an animation that lifts the safes, whatever the dimension is.
  if(L("lift")){ static std::unordered_map<u32,bool> known; static int lvl=-1; if(lvl!=LevelNo(PC())){ lvl=LevelNo(PC()); known.clear(); }
    for(u32 o:Live("AirSeqAct_Interp")){ auto i=known.find(o); if(i==known.end()){ std::string n=Path(o); i=known.emplace(o,n.find("try_wingC_02")==0&&n.size()>17&&!n.compare(n.size()-17,17,".SeqAct_Interp_12")).first; } if(i->second)HoldLink(o,"lift","InputLinks",0); } }
  if(L("ending")) for(u32 o:Live("TrySeqAct_FadeToBlack")){ std::string n=Path(o); for(auto& e:ENDINGS)if(keepEnding!=e[0]&&StepOf(n,e[1],e[2]))HoldLink(o,"ending","InputLinks",0); }
  if(L("dollis")) for(u32 o:Live("TryDolli"))if(InLevel(o)&&IsDolli(o))Hold(o,"dollis","bStallBurping",1); // robot doors only send out robots
  // What a DOLLI makes comes from a script step that puts it at the DOLLI's mouth, not from the DOLLI: close the way into that step.
  if(L("dollis")) for(u32 o:Live("SeqAct_ActorFactory"))if(InLevel(o)&&MadeByDolli(o))HoldLink(o,"dollis","InputLinks",0);
  if(L("glass")) for(u32 o:Live("TryFracturedMeshActor"))if(InLevel(o))Hold(o,"glass","ImpactShatterThreshold",F32(1e9f));
  if(L("fans")) for(u32 o:Live("TryFan"))if(InLevel(o)){ Hold(o,"fans","bOn",0); Prop p; u32 a,w; if(Resolve(o,"ForceFieldActor",p,a)&&(w=Rd<u32>(a))&&Exists(w))Hold(w,"fans","bForceActive",0); } // a fan far away doesn't run its own code, so its wind would go on
  if(L("fans")) for(u32 o:Live("NxForceFieldGeneric"))if(InLevel(o)&&FanField(o))Hold(o,"fans","bForceActive",0);
  if(L("pads")) for(u32 o:Live("TryBouncePad"))if(InLevel(o))Hold(o,"pads","SpringStiffness_Heavy",F32(100000.f)); // too stiff to be pressed down in Heavy, so nothing is launched
  // Vats for the glowing dodecahedron: a trigger volume next to the vat's electrodes notices what falls in. Cut the wires behind it.
  if(L("vats")){ static int world=-1; Prop p; u32 a; if(world!=LevelNo(PC())){ world=LevelNo(PC()); vats.clear(); }
    if(vats.empty())for(u32 o:Live("TryShiftInterpActor")){ std::string m=LowMesh(o); if((m.find("vat_electrodes")!=std::string::npos||m.find("vat_lg_inside_glow")!=std::string::npos)&&InLevel(o)&&Resolve(o,"Location",p,a))vats.push_back(Rd<Vec>(a)); }
    if(!vats.empty())for(u32 ev:Live("SeqEvent_Touch")){ if(!InLevel(ev)||!Resolve(ev,"Originator",p,a))continue; u32 vol=Rd<u32>(a); if(!vol||!Resolve(vol,"Location",p,a))continue; Vec l=Rd<Vec>(a); bool near_=false; for(auto& v:vats){ float x=v.x-l.x,y=v.y-l.y,z=v.z-l.z; if(x*x+y*y+z*z<350.f*350.f)near_=true; }
      if(!near_||!Resolve(ev,"ClassProximityTypes",p,a))continue; TArr t=Rd<TArr>(a); if(t.num<1||Name(Rd<u32>(t.data))!="TryKActor")continue;
      for(int n=0;n<2;n++)HoldLink(ev,"vats","OutputLinks",n); } }
  // (Cutting the wires behind the touch event: the event itself fires even when its bEnabled is off.)
  // Blue beams (no damage) touch a trigger volume; blocking them is what does something. Ignore that touch, after the first moments of a level have passed.
  if(L("beams")){ static std::map<u32,DWORD> since; DWORD t=GetTickCount(); for(u32 o:Live("TryBeamDevice")){ Prop p; u32 a; if(!InLevel(o)||!Resolve(o,"DamagePerSecond",p,a)||Rd<float>(a)>0)continue; if(!since.count(o))since[o]=t; if((!probeAll&&t-since[o]<3000)||!Resolve(o,"TriggerableVolumes",p,a))continue;
      TArr v=Rd<TArr>(a); for(int i=0;i<v.num&&i<16;i++){ u32 vol=Rd<u32>(v.data+4*i); if(!vol||!Resolve(vol,"GeneratedEvents",p,a))continue; TArr e=Rd<TArr>(a); for(int k=0;k<e.num&&k<16;k++)if(u32 ev=Rd<u32>(e.data+4*k))for(int n=0;n<2;n++)HoldLink(ev,"beams","OutputLinks",n); } } } }
// Locked things look the same as working ones, so say it: once at the start of a level, and when you look at one from close by.
static void Note(const std::string& s);
// (Vats are big and their trigger is not in the middle, so be less strict there.)
static const std::string* LookedAt(u32 c,u32 pawn){ Prop p; u32 a;
  if(!Resolve(pawn,"Location",p,a))return 0; Vec e=Rd<Vec>(a); if(Resolve(pawn,"EyeHeight",p,a))e.z+=Rd<float>(a); if(!Resolve(c,"Rotation",p,a))return 0; const float R=3.14159265f/32768; float pit=(short)Rd<int>(a)*R,yaw=(short)Rd<int>(a+4)*R; Vec d={cosf(pit)*cosf(yaw),cosf(pit)*sinf(yaw),sinf(pit)};
  float best=0.95f; const std::string* cat=0; for(auto& k:held){ Held& h=k.second; if(!Same(h))continue; u32 o=h.obj; if(Resolve(o,"Originator",p,a)&&!(o=Rd<u32>(a)))continue; if(!Resolve(o,"Location",p,a))continue; Vec l=Rd<Vec>(a); float x=l.x-e.x,y=l.y-e.y,z=l.z-e.z,n=sqrtf(x*x+y*y+z*z); bool big=h.cat=="vats"&&o!=h.obj; if(big&&!vats.empty()){ float b=1e18f; Vec was=l; for(auto& v:vats){ float X=v.x-was.x,Y=v.y-was.y,Z=v.z-was.z,D=X*X+Y*Y+Z*Z; if(D<b){ b=D; l=v; } } x=l.x-e.x; y=l.y-e.y; z=l.z-e.z; n=sqrtf(x*x+y*y+z*z); } if(n<1||n>(big?750:450))continue; float s=(x*d.x+y*d.y+z*d.z)/n+(big?0.12f:0); if(s>best){ best=s; cat=&h.cat; } }
  return cat; }
static void Hints(u32 c){ static DWORD last,start; static int world=-1; static std::map<std::string,DWORD> said; DWORD t=GetTickCount(); if(t-last<250)return; last=t;
  if(world!=LevelNo(c)){ world=LevelNo(c); start=t; said.clear(); }
  Prop p; u32 a; if(held.empty()||!Resolve(c,"Pawn",p,a)||!Rd<u32>(a)){ start=t; return; } u32 pawn=Rd<u32>(a);
  if(inHall||t-start<3000)return;
  const std::string* cat=LookedAt(c,pawn);
  static std::string look; static DWORD since; if(!cat){ look.clear(); return; } if(*cat!=look){ look=*cat; since=t; return; } // look at it for a moment
  if(t-since<500||(said.count(look)&&t-said[look]<45000))return; said[look]=t; Note("Still locked: "+CatName(look)); }
static void ObjectLocks2(u32 c);
// "lift" and "ending" aren't items of their own, and nobody outside of this sees them. The lift goes with Reverse Gravity.
static void ObjectLocks(u32 c){ if(lockedDims.count("ReverseGrav")||locks.count("safes"))locks.insert("lift"); if(cutEndings)locks.insert("ending"); ObjectLocks2(c); locks.erase("lift"); locks.erase("ending"); }
// The game keeps copies of the level's logic for a restart, and a copy isn't always recognised by what it's connected to. So after an unlock make every wire of that kind whole, wherever it is. A copy that belongs to another lock is cut again once it's in use.
static void Mend(const std::string& cat){ struct W{ const char *cat,*cls,*list; int n; }; static const W wires[]={{"vats","SeqEvent_Touch","OutputLinks",2},{"beams","SeqEvent_Touch","OutputLinks",2},{"birds","TrySeqEvent_BirdActions","OutputLinks",1},{"dollis","SeqAct_ActorFactory","InputLinks",1}}; int mended=0;
  for(auto& w:wires)if(cat==w.cat)for(u32 o:Live(w.cls)){ if(!InLevel(o))continue; for(int n=0;n<w.n;n++){ Prop q; u32 at; if(!Resolve(o,std::string(w.list)+"["+std::to_string(n)+"].bDisabled",q,at)||!Get(at,q.mask)||held.count(at)||ShipsCut(o,n))continue; Set(at,q.mask,0); mended++; } } if(mended)Log("unlock %s: mended %d more wires",cat.c_str(),mended); }
static void ObjectLocks2(u32 c){ static DWORD last; static std::set<std::string> was; DWORD t=GetTickCount(); Prop p; u32 a; static int world=-1; if(WorldNo(c)!=world){ world=WorldNo(c); held.clear(); gone.clear(); back.clear(); fresh.clear(); } // new map, all objects are new
  for(auto i=held.begin();i!=held.end();){ u32 at=i->first; Held& h=i->second; if(!Same(h)){ if(h.list&&Exists(h.obj)){ freed++; if(Get(at,h.mask)!=h.locked)saved++; } i=held.erase(i); continue; }
    if(!locks.count(h.cat)){ Released(at,h); i=held.erase(i); continue; }
    u32 v=Get(at,h.mask); if(v!=h.locked){ h.wanted=v; Set(at,h.mask,h.locked); } ++i; }
  static bool first=true; if(first){ first=false; Track({"TryKActor","TryWeighingActor","TryButton","TryDimensionReceptacle","TryDolli","TryFracturedMeshActor","TryFan","TryBouncePad","TryShiftInterpActor","SeqEvent_Touch","TryBeamDevice","TryBird","TrySeqEvent_BirdActions","SeqAct_ActorFactory","AirSeqAct_Interp","NxForceFieldGeneric","TrySeqAct_FadeToBlack","TrySeqAct_LevelSelectCallback"}); }
  static int round=-1,lvl=-1; if(LevelNo(c)!=lvl){ lvl=LevelNo(c); inLevel.clear(); } int now=Sweep(); Furniture(c);
  // Something got unlocked: go through everything once more, for copies made since the last look that still have the cut in them.
  bool less=false; for(auto& x:was)if(!locks.count(x))less=true; if(less){ std::set<std::string> gone_; for(auto& x:was)if(!locks.count(x))gone_.insert(x); std::set<std::string> now_=locks; locks.insert(was.begin(),was.end()); SweepAll(); Scan(); locks=now_; was=locks; for(auto i=held.begin();i!=held.end();){ Held& h=i->second; if(locks.count(h.cat)){ ++i; continue; } if(Same(h))Released(i->first,h); i=held.erase(i); } for(auto& x:gone_)Mend(x); }
  if(locks.empty()){ was.clear(); return; } if(now!=round||was!=locks){ round=now; was=locks; Scan(); }
  Hints(c);
  if(Resolve(c,"CurrentlyGrabbedObject",p,a))if(u32 o=Rd<u32>(a)){ const char* k=IsA(o,"TryKActor")?CarryCat(o):0; if(k&&locks.count(k)){ blockedGrabs++; Event(std::string("took out of hand: ")+k); CallText(c,"ManualDrop",{}); Hold(o,k,"bActorNotGrabbable",1); } } }
// Practice mode: which kinds of lockable things does this level have, and which one are you looking at?
static std::string Probe(u32 c,std::set<std::string>& here){ std::set<std::string> was=locks; for(auto x:CATS)locks.insert(x); probeAll=true; SweepAll(); Scan(); probeAll=false; locks=was; Prop p; u32 a; std::string r;
  for(auto& k:held)if(k.second.cat!="lift"&&k.second.cat!="ending")here.insert(k.second.cat); if(Resolve(c,"Pawn",p,a)&&Rd<u32>(a))if(const std::string* s=LookedAt(c,Rd<u32>(a)))r=*s;
  for(auto i=held.begin();i!=held.end();){ Held& h=i->second; if(locks.count(h.cat)){ ++i; continue; } if(Same(h))Released(i->first,h); i=held.erase(i); } return r; }
// Birds and buttons can switch the dimension without asking if it's available. Not to a locked one. The rest of the level's logic goes on.
// The finale (D_02) and the opening switch dimensions by themselves as part of the story: left alone.
static bool DimBlocked(u32 fn,u32 parms){ if(lockedDims.empty())return false; static u32 f; if(!f&&Name(fn)=="OnSetShiftDimension")f=fn; if(fn!=f)return false; u32 act=parms?Rd<u32>(parms):0; Prop p; u32 a; if(!act||!IsA(act,"TrySeqAct_SetShiftDimension")||!Resolve(act,"ShiftDimension",p,a))return false;
  static const char* const D[]={"","Heavy","Fluffy","SlowMo","ReverseGrav"}; static const char* const SAY[]={"","Heavy","Fluffy","Slow Motion","Reverse Gravity"}; u8 d=Rd<u8>(a); if(d<1||d>4||!lockedDims.count(D[d]))return false;
  std::string m=Path(act); if(m.find("try_wingD_02")==0||m.find("try_wing0")==0)return false;
  static DWORD said[5]; DWORD t=GetTickCount(); if(!said[d]||t-said[d]>45000){ said[d]=t; Note(std::string("Still locked: ")+SAY[d]); } return true; }
// The game switches, saves and resets these objects itself. Let it do that with the value it wants, not with the locked one.
static bool Around(u32 fn){ static std::map<u32,bool> known; auto i=known.find(fn); if(i==known.end()){ std::string n=Name(fn); i=known.emplace(fn,n=="OnToggle"||n=="ResetShiftActor"||n=="SetupShiftRoomData").first; } return i->second; }
static bool LockBefore(u32 o,u32 fn){ if(held.empty()||!Around(fn))return false; bool any=false; for(auto& k:held)if(k.second.obj==o&&Same(k.second)){ Set(k.first,k.second.mask,k.second.wanted); any=true; } return any; }
static void LockAfter(u32 o){ for(auto& k:held)if(k.second.obj==o&&Same(k.second)){ k.second.wanted=Get(k.first,k.second.mask); Set(k.first,k.second.mask,k.second.locked); } }
// Something new in the level: have a look at it right away, so locked furniture isn't seen for a moment first.
// Touching a fan knocks the player back and hurts, in every dimension but Slow Motion, even when the blades don't move. A locked fan does nothing.
static bool FanBlocked(u32 fn,u32 parms){ if(!locks.count("fans"))return false; static std::unordered_map<u32,bool> known; auto i=known.find(fn); if(i==known.end())i=known.emplace(fn,Name(fn)=="Bump"&&Path(fn).find("TryPawn.Bump")!=std::string::npos).first; if(!i->second||!parms)return false; u32 o=Rd<u32>(parms); return o&&IsA(o,"TryFan"); }
static void Born(u32 o,u32 fn){ static std::unordered_map<u32,bool> known; if(!locks.count("furniture")&&!locks.count("safes"))return; auto i=known.find(fn); if(i==known.end())i=known.emplace(fn,Name(fn)=="PostBeginPlay").first; if(i->second&&fresh.size()<500&&IsA(o,"TryKActor"))fresh.push_back(o); }
// ---- subtitles that never end ----
// A line disappears when its sound ends. When a level is left in the middle of a line, that end never comes, and the line keeps coming back.
// The jumps below reset the subtitles like the game's own menu does; this catches whatever is left.
static u32 subText(u32 fn){ static std::unordered_map<u32,int> known; auto i=known.find(fn); if(i==known.end())i=known.emplace(fn,Name(fn)=="HandleSubtitleText"||Name(fn)=="ShowSubtitle"?1:0).first; return i->second; }
static std::map<std::string,DWORD> lineSince; static std::string lineNow; static DWORD lineAt;
static void Subtitle(u32 fn,u32 parms){ if(!parms||!subText(fn))return; std::string s; for(auto& p:Props(fn))if(p.type=="StrProperty"){ s=FStr(parms+p.offset); break; } if(s==lineNow)return; lineNow=s; lineAt=GetTickCount(); if(!s.empty()&&!lineSince.count(s))lineSince[s]=lineAt; }
static void ResetSubtitles(u32 c,const char* why){ Log("subtitles reset: %s",why); CallText(c,"ResetSubtitles",{}); lineSince.clear(); }
static void OldLines(u32 c){ DWORD t=GetTickCount(); if(lineNow.empty()){ if(t-lineAt>20000)lineSince.clear(); return; } auto i=lineSince.find(lineNow); if(i==lineSince.end())return; if(t-i->second>10000+(DWORD)lineNow.size()*130)ResetSubtitles(c,"a line stayed too long"); } // people speak about 15 characters a second, this allows half that speed and 10 seconds more

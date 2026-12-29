#include "qcap.h"
#include <algorithm>
#include <unordered_map>
namespace ue {
u32 gNames, gObjects, processEvent; std::vector<u32> cands; int offName=-1, offClass=-1, offOuter=-1;
static int offStr=-1, offIdx=-1, offSuper=-1, offChildren=-1, offNext=-1, offPropOff=-1, offMask=-1, offFlags=-1, offPropsSize=-1, offInner=-1, offElem=-1;
static u32 base, textLo, textHi, rdLo, rdHi, daLo, daHi;
static void Sections(){ base=(u32)GetModuleHandleW(0); auto nt=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew); auto s=IMAGE_FIRST_SECTION(nt);
  for(int i=0;i<nt->FileHeader.NumberOfSections;i++){ u32 lo=base+s[i].VirtualAddress, hi=lo+s[i].Misc.VirtualSize; if(!memcmp(s[i].Name,".text",5)){textLo=lo;textHi=hi;} if(!memcmp(s[i].Name,".rdata",6)){rdLo=lo;rdHi=hi;} if(!memcmp(s[i].Name,".data",6)){daLo=lo;daHi=hi;} } }
static std::string Str(u32 a){ char b[128]={0}; for(int i=0;i<127;i++){ if(!SafeRead((void*)(a+i),b+i,1)||!b[i])break; } return b; }
static bool FindNames(){
  for(u32 a=daLo;a+12<daHi;a+=4){ TArr t=*(TArr*)a; if(t.num<5000||t.num>400000||t.max<t.num||t.max>800000||t.data<0x10000)continue;
    u32 e0=Rd<u32>(t.data), e1=Rd<u32>(t.data+4); if(e0<0x10000||e1<0x10000)continue;
    for(int o=4;o<=24;o+=4) if(Str(e0+o)=="None"&&Str(e1+o)=="ByteProperty"){ gNames=a;offStr=o;Log("GNames %08x num %d str+%x",a,t.num,o);return true; } }
  return false; }
// Names never change or move while the game runs, so read each one once.
static std::string NameIdx(int i,int n){ TArr t=*(TArr*)gNames; if(i<0||i>=t.num)return "?"; static std::vector<std::string> known; if((int)known.size()<t.num)known.resize(t.num+4096); std::string s=known[i]; if(s.empty()){ u32 e=Rd<u32>(t.data+4*i); if(!e)return "?"; s=Str(e+offStr); known[i]=s; } if(n>0)s+="_"+std::to_string(n-1); return s; }
std::string NameAt(u32 a){ return NameIdx(Rd<int>(a,-1),Rd<int>(a+4)); }
static bool FindObjects(){
  for(u32 a=daLo;a+12<daHi;a+=4){ TArr t=*(TArr*)a; if(t.num<3000||t.num>1000000||t.max<t.num||t.max>2000000||t.data<0x10000)continue;
    int good=0,tot=0; std::map<int,int> hit; for(int i=100;i<1100;i+=10){ u32 o=Rd<u32>(t.data+4*i); if(!o)continue; tot++; u32 v=Rd<u32>(o); if(v>=rdLo&&v<rdHi){good++; for(int k=4;k<0x40;k+=4) if(Rd<int>(o+k,-1)==i)hit[k]++;} }
    if(tot<50||good<tot*9/10)continue; for(auto&h:hit) if(h.second>=good*9/10){ gObjects=a;offIdx=h.first;Log("GObjects %08x num %d idx+%x",a,t.num,h.first);return true; } }
  return false; }
int Count(){ return ((TArr*)gObjects)->num; }
u32 Obj(int i){ TArr t=*(TArr*)gObjects; return i<t.num?Rd<u32>(t.data+4*i):0; }
std::string Name(u32 o){ return o?NameAt(o+offName):"None"; }
std::string ClassName(u32 o){ return o?Name(Rd<u32>(o+offClass)):"None"; }
std::string Path(u32 o){ std::string s; for(int d=0;o&&d<12;d++){ s=s.empty()?Name(o):Name(o)+"."+s; o=Rd<u32>(o+offOuter);} return s; }
static bool FindObjOffsets(){ // Name, Class, Outer: use the metaclass, whose class is itself
  int n=Count(); for(int nm=0x10;nm<0x50;nm+=4) for(int cl=0x10;cl<0x50;cl+=4){ if(cl==nm)continue; int ok=0; for(int i=0;i<n&&i<20000&&ok<1;i++){ u32 o=Obj(i); if(o&&Rd<u32>(o+cl)==o&&NameAt(o+nm)=="Class"&&Rd<int>(o+nm+4,-1)==0)ok++; }
      if(ok){ offName=nm; offClass=cl; } }
  if(offName<0)return false;
  for(int i=0;i<n;i++){ u32 o=Obj(i); if(o&&Name(o)=="ShiftUserDefinedDimension"&&ClassName(o)=="Function"){ for(int k=0x10;k<0x50;k+=4){ if(k==offClass)continue; u32 q=Rd<u32>(o+k); if(q>0x10000&&Name(q)=="TryPlayerController"&&ClassName(q)=="Class"){offOuter=k;break;} } } }
  Log("name+%x class+%x outer+%x",offName,offClass,offOuter); return offOuter>=0; }
u32 Find(const char* c,const char* p){ int n=Count(); std::string P=p, leaf=P.substr(P.rfind('.')+1); for(int i=0;i<n;i++){ u32 o=Obj(i); if(!o||Name(o)!=leaf||ClassName(o)!=c)continue; std::string s=Path(o); if(s==P||(s.size()>P.size()&&s.compare(s.size()-P.size()-1,std::string::npos,"."+P)==0))return o; } return 0; }
static bool Struct(){
  u32 co=Find("Class","Core.Object"),pc=Find("Class","TryPlayerController"),apc=Find("Class","AirPlayerController"); u32 fN=Find("NameProperty","Object.Name"),fO=Find("ObjectProperty","Object.Outer"),fC=Find("ObjectProperty","Object.Class");
  Log("core.object %x pc %x props %x %x %x",co,pc,fN,fO,fC); if(!co||!pc||!apc)return false;
  if(fN&&fO) for(int k=0x30;k<0xA0;k+=4) if(Rd<int>(fN+k)==offName&&Rd<int>(fO+k)==offOuter){offPropOff=k;break;}
  for(int k=0x38;k<0x70;k+=4) if(Rd<u32>(pc+k)==apc){offSuper=k;break;}
  // Children: first child has Outer==class; Next chains to another with the same Outer
  for(int k=0x38;k<0x80&&offChildren<0;k+=4){ u32 q=Rd<u32>(pc+k); if(q>0x10000&&Rd<u32>(q+offOuter)==pc){ for(int m=0x38;m<0x50;m+=4){ u32 r=Rd<u32>(q+m); if(r>0x10000&&Rd<u32>(r+offOuter)==pc){offChildren=k;offNext=m;break;} } } }
  // Bool masks: bAllowHeavy=2, bAllowFluffy=4 in the allowed-dimensions action
  u32 h=Find("BoolProperty","TrySeqAct_SetAvailableDimensions.bAllowHeavy"),f=Find("BoolProperty","TrySeqAct_SetAvailableDimensions.bAllowFluffy"),nrm=Find("BoolProperty","TrySeqAct_SetAvailableDimensions.bAllowNormal");
  for(int k=0x60;k<0xB0;k+=4){ u32 a=Rd<u32>(h+k),b=Rd<u32>(f+k),c=Rd<u32>(nrm+k); auto one=[](u32 x){return x&&!(x&(x-1));}; if(one(a)&&one(b)&&one(c)&&b==a*2&&a==c*2){offMask=k;break;} }
  u32 fn=Find("Function","TryPlayerController.AllowDimensions"),g=Find("Function","TryPlayerController.GetShiftVolume"); for(int k=0x60;k<0xC0;k+=4) if(Rd<u32>(fn+k)==0x20202&&Rd<u32>(g+k)==0x20902){offFlags=k;break;}
  // Array inner / struct type / elem size: MasterLevelList is an array property
  u32 ml=Find("ArrayProperty","TryPlayerController.MasterLevelList"); for(int k=0x50;k<0xA0;k+=4){ u32 q=Rd<u32>(ml+k); if(q>0x10000&&Rd<u32>(q+offOuter)==ml){offInner=k;break;} }
  for(int k=0x38;k<0x60;k+=4){ if(Rd<int>(ml+k)==1&&Rd<int>(ml+k+4)==12){offElem=k+4;break;} }
  // PropertiesSize of Core.Object equals the size of UObject; check with a sane range and a larger child
  for(int k=0x38;k<0x80;k+=4){ int a=Rd<int>(co+k),b=Rd<int>(pc+k),c=Rd<int>(apc+k); if(a>=0x38&&a<=0x60&&c>0x200&&b>c&&b<0x4000){offPropsSize=k;break;} }
  Log("propoff %x super %x children %x next %x mask %x fflags %x inner %x elem %x psize %x",offPropOff,offSuper,offChildren,offNext,offMask,offFlags,offInner,offElem,offPropsSize);
  return offPropOff>0&&offSuper>0&&offChildren>0&&offMask>0&&offFlags>0&&offInner>0&&offElem>0&&offPropsSize>0; }
static bool IsASlow(u32 o,const char* c){ for(u32 k=Rd<u32>(o+offClass);k;k=Rd<u32>(k+offSuper)) if(Name(k)==c)return true; return false; }
bool IsA(u32 o,const char* c){ static std::unordered_map<u32,std::unordered_map<std::string,std::pair<u64,bool>>> known; u32 k=Rd<u32>(o+offClass); if(!k)return false; u64 me=Rd<u64>(k+offName); auto& m=known[k]; auto i=m.find(c); if(i!=m.end()&&i->second.first==me)return i->second.second; bool y=IsASlow(o,c); m[c]=std::make_pair(me,y); return y; }
// The objects of a few kinds, kept up to date by looking at a slice of all objects each frame. Going through all of them at once takes long enough to feel.
static std::vector<std::string> kinds; static std::vector<std::vector<u32>> liveNow,liveNext; static int sweepAt; static int sweeps;
static bool Lives(u32 o){ int i=o?Rd<int>(o+offIdx,-1):-1; return i>=0&&i<Count()&&Obj(i)==o; }
static void SweepSlice(int count){ static std::unordered_map<u32,std::pair<u64,std::vector<int>>> which; TArr t=*(TArr*)gObjects; int end=std::min(t.num,sweepAt+count);
  for(int i=sweepAt;i<end;i++){ u32 o=((u32*)t.data)[i]; if(!o)continue; u32 k=*(u32*)(o+offClass); if(!k)continue; auto it=which.find(k); if(it==which.end()||it->second.first!=*(u64*)(k+offName)){ std::vector<int> v; for(size_t j=0;j<kinds.size();j++)if(IsA(o,kinds[j].c_str()))v.push_back((int)j); it=which.insert_or_assign(k,std::make_pair(*(u64*)(k+offName),v)).first; }
    if(!it->second.second.empty()&&Name(o).compare(0,9,"Default__"))for(int j:it->second.second)liveNext[j].push_back(o); }
  sweepAt=end; if(end>=t.num){ sweepAt=0; sweeps++; liveNow.swap(liveNext); for(auto& v:liveNext)v.clear(); } }
void Track(const std::vector<std::string>& k){ kinds=k; liveNow.assign(k.size(),{}); liveNext.assign(k.size(),{}); }
int Sweep(){ SweepSlice(std::max(1500,Count()/24)); return sweeps; } // everything in about 24 frames
void SweepAll(){ sweepAt=0; for(auto& v:liveNext)v.clear(); SweepSlice(1<<30); }
std::vector<u32> Live(const char* c){ std::vector<u32> r; for(size_t j=0;j<kinds.size();j++)if(kinds[j]==c){ for(u32 o:liveNow[j])if(Lives(o)&&IsA(o,c))r.push_back(o); return r; } return Instances(c); }
std::vector<u32> Instances(const char* c){ std::vector<u32> r; std::map<u32,bool> ok; int n=Count(); for(int i=0;i<n;i++){ u32 o=Obj(i); if(!o)continue; u32 k=Rd<u32>(o+offClass); auto it=ok.find(k); bool y; if(it==ok.end()){ y=false; for(u32 q=k;q;q=Rd<u32>(q+offSuper)) if(Name(q)==c){y=true;break;} ok[k]=y; } else y=it->second; if(y&&Name(o).compare(0,9,"Default__")!=0) r.push_back(o); } return r; }
static Prop Mk(u32 p){ Prop r; r.obj=p; r.type=ClassName(p); r.offset=Rd<int>(p+offPropOff); r.mask=r.type=="BoolProperty"?Rd<u32>(p+offMask):0; r.elem=Rd<int>(p+offElem); return r; }
std::string PName(const Prop&p){ return Name(p.obj); }
// Name of an enum value, for example TCOLL_Nine for 8. The enum hangs on the property like a struct does; its names are a list right after the field header.
std::string EnumName(const Prop& p,int v){ u32 e=StructOf(p); if(!e||ClassName(e)!="Enum")return ""; for(int k=offNext+4;k<offNext+0x14;k+=4){ TArr t=Rd<TArr>(e+k); if(t.num>1&&t.num<=256&&t.max>=t.num&&v>=0&&v<t.num){ std::string n=NameAt(t.data+v*8); if(!n.empty()&&NameAt(t.data).size()>1)return n; } } return ""; }
std::vector<Prop> Props(u32 s){ std::vector<Prop> r; for(u32 q=Rd<u32>(s+offChildren);q;q=Rd<u32>(q+offNext)){ std::string t=ClassName(q); if(t.size()>8&&t.compare(t.size()-8,8,"Property")==0) r.push_back(Mk(q)); } return r; }
static bool FindPropSlow(u32 k,const char* n,Prop& o){ for(;k;k=Rd<u32>(k+offSuper)) for(u32 q=Rd<u32>(k+offChildren);q;q=Rd<u32>(q+offNext)) if(Name(q)==n){ std::string t=ClassName(q); if(t.size()>8&&t.compare(t.size()-8,8,"Property")==0){o=Mk(q);return true;} } return false; }
// Classes stay loaded too: remember where their fields and functions are. The class's own name is checked, in case an address is used again.
typedef std::unordered_map<std::string,std::pair<u64,Prop>> PropMap;
bool FindProp(u32 k,const char* n,Prop& o){ static std::unordered_map<u32,PropMap> known; if(!k)return false; u64 me=Rd<u64>(k+offName); auto& m=known[k]; auto i=m.find(n); if(i!=m.end()&&i->second.first==me){ o=i->second.second; return o.obj!=0; } Prop p; p.obj=0; p.offset=0; p.mask=0; p.elem=0; bool y=FindPropSlow(k,n,p); m[n]=std::make_pair(me,p); if(y)o=p; return y; }
static u32 FindFuncSlow(u32 k,const char* n);
u32 FindFunc(u32 k,const char* n){ static std::unordered_map<u32,std::unordered_map<std::string,std::pair<u64,u32>>> known; if(!k)return 0; u64 me=Rd<u64>(k+offName); auto& m=known[k]; auto i=m.find(n); if(i!=m.end()&&i->second.first==me)return i->second.second; u32 f=FindFuncSlow(k,n); m[n]=std::make_pair(me,f); return f; }
static u32 FindFuncSlow(u32 k,const char* n){ for(;k;k=Rd<u32>(k+offSuper)) for(u32 q=Rd<u32>(k+offChildren);q;q=Rd<u32>(q+offNext)) if(Name(q)==n&&ClassName(q)=="Function")return q; return 0; }
int PropSize(u32 s){ return Rd<int>(s+offPropsSize); } int FuncParmSize(u32 f){ return PropSize(f); } u32 FuncFlags(u32 f){ return Rd<u32>(f+offFlags); } u32 FuncNumAddr(u32 f){ return f+offFlags+4; }
u32 StructOf(const Prop&p){ return Rd<u32>(p.obj+offInner); } Prop InnerOf(const Prop&p){ return Mk(Rd<u32>(p.obj+offInner)); }
static bool FindPE(){ // UObject virtual with 3 dword args that tests FunctionFlags
  u32 vt=Rd<u32>(Find("Class","Core.Object")); if(!vt)return false; u32 vt2=Rd<u32>(Obj(200)); std::vector<std::pair<int,u32>> c;
  for(int i=20;i<110;i++){ u32 f=Rd<u32>(vt+4*i); if(f<textLo||f>=textHi)break; if(Rd<u32>(vt2+4*i)!=f)continue; u8 b[0x700]; if(!SafeRead((void*)f,b,sizeof b))continue; int refs=0,ret=0; for(int k=0;k<0x6f8;k++){ if(*(u32*)(b+k)==(u32)offFlags)refs++; if(b[k]==0xC2&&b[k+1]==0x0C&&b[k+2]==0&&b[k+3]==0xCC){ret=k;break;} if(b[k]==0xCC&&b[k+1]==0xCC&&b[k+2]==0xCC)break; }
    if(ret&&refs){ char h[64]; for(int k=0;k<12;k++)sprintf(h+3*k,"%02x ",b[k]); Log("PE candidate vt[%d]=%08x refs %d len %x : %s",i,f,refs,ret,h); c.push_back({refs*10000+ret,f}); } }
  if(c.empty())return false; std::sort(c.begin(),c.end()); for(auto&x:c)cands.push_back(x.second); processEvent=c.back().second; return true; }
bool Discover(){ if(!base)Sections(); if(!gNames&&!FindNames())return false; if(!gObjects&&!FindObjects())return false; if(offOuter<0&&!FindObjOffsets())return false; static bool st; if(!st&&!(st=Struct()))return false; if(!processEvent&&!FindPE())return false; Log("ProcessEvent %08x",processEvent); return true; }
}

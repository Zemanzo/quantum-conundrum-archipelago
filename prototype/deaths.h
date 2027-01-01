// ---- extra lines on the death screen (included by bridge.cpp), see death-lines.txt ----
extern std::wstring ModFile(const wchar_t* name); extern std::string ModResource(const wchar_t* name);
struct DeathLines{ int chance=10; std::vector<std::pair<std::string,std::string>> lines; }; // number (can be empty), text
static DeathLines ReadDeathLines(){ DeathLines d; std::string all; if(FILE* f=_wfopen(ModFile(L"death-lines.txt").c_str(),L"rb")){ char b[4096]; size_t n; while((n=fread(b,1,sizeof b,f))>0&&all.size()<1000000)all.append(b,n); fclose(f); } else all=ModResource(L"DEATHLINES");
  if(all.compare(0,3,"\xEF\xBB\xBF")==0)all.erase(0,3); std::stringstream ss(all); std::string l; auto trim=[](std::string s){ size_t a=s.find_first_not_of(" \t\r"),b=s.find_last_not_of(" \t\r"); return a==std::string::npos?std::string():s.substr(a,b-a+1); };
  while(std::getline(ss,l)){ l=trim(l); if(l.empty()||l[0]=='#')continue; if(!l.compare(0,7,"chance:")){ d.chance=atoi(l.c_str()+7); continue; }
    size_t c=l.find(':'); std::string no=c==std::string::npos?"":trim(l.substr(0,c)); if(!no.empty()&&no.find_first_not_of("0123456789,.")==std::string::npos){ l=trim(l.substr(c+1)); if(l.empty())continue; } else no.clear(); d.lines.push_back({no,l}); } return d; }
// The game has just filled the death screen: sometimes put one of ours there. Every line has its turn before one comes back.
static void DeathScreen(u32 obj,u32 fn,u32 parms){ static std::map<u32,bool> is; auto i=is.find(fn); if(i==is.end())i=is.emplace(fn,Name(fn)=="DoDeathMessage").first; if(!i->second||!ap||!parms)return; bool on=Rd<u32>(parms)&1;
  // The text box ends halfway down to "Press Space Bar to restart". For our lines it goes on until just above that. If that's not enough, everything above "Press Space Bar" moves up as far as needed. The game's own lines always get the usual places.
  Prop p; u32 a; if(!Resolve(obj,"HudMovie",p,a)||!Alive(Rd<u32>(a)))return; u32 m=Rd<u32>(a); static const std::string CLIP="_root.deathMessageLabel_mc",BOX=CLIP+".textFieldMessage",RED=CLIP+".redlabel_mc"; static float clipY,boxH,redY; static bool moved;
  auto get=[&](const std::string& n){ u32 was=canvas; canvas=m; float v=(float)FlashNumber(n); canvas=was; return v; }; auto set=[&](const std::string& n,float v){ CallText(m,"SetVariableNumber",{n,std::to_string(v)}); };
  if(moved){ moved=false; set(CLIP+"._y",clipY); set(BOX+"._height",boxH); set(RED+"._y",redY); } if(!on)return;
  static std::set<std::string> used; static std::mt19937 rnd(GetTickCount()^GetCurrentProcessId()); DeathLines d=ReadDeathLines(); if(d.lines.empty()||(int)(rnd()%100)>=d.chance)return;
  std::vector<std::pair<std::string,std::string>> left; for(int k=0;k<2&&left.empty();k++){ for(auto& l:d.lines)if(!used.count(l.second))left.push_back(l); if(left.empty())used.clear(); } auto l=left[rnd()%left.size()]; used.insert(l.second);
  if(l.first.empty()){ char b[16]; int n=1052+rnd()%(90244-1052); sprintf(b,"%d,%03d",n/1000,n%1000); l.first=b; } // the game's own numbers go up to 1,051, and there is a 90,245
  CallText(m,"SetVariableString",{BOX+".text","Thing # "+l.first+" you will never experience:\n"+l.second});
  clipY=get(CLIP+"._y"); boxH=get(BOX+"._height"); redY=get(RED+"._y"); float room=redY-get(BOX+"._y")-4,need=get(BOX+".textHeight")+5,up=std::max(0.f,std::min(80.f,need-room)); // 80: the title stays well inside the screen
  if(boxH>0&&need>boxH&&room>boxH){ moved=true; set(BOX+"._height",room+up); if(up>0){ set(CLIP+"._y",clipY-up); set(RED+"._y",redY+up); } } Log("death screen: our line %s, %d letters, text %.0f high, moved up %.0f",l.first.c_str(),(int)l.second.size(),need-5,up); }

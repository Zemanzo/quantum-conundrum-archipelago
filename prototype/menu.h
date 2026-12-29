// ---- drawing in the game's own menus: "ARCHIPELAGO" with the logo in the main menu, and what is locked in the pause menu (included by bridge.cpp) ----
// Everything is drawn from code with Flash's own lines and shapes. The stage is 1280 x 720. No pictures of the game are used or included.
// The six circles follow the Archipelago logo, (c) 2022 by Krista Corkos and Christopher Wilson, CC BY-NC 4.0.
struct AsValue{ u32 type,yes; float n; TArr s; }; // GFxMoviePlayer.ASValue: 2 is a number, 3 is text
struct Arg{ bool text; float n; std::string s; Arg(double v):text(false),n((float)v){} Arg(const char* v):text(true),n(0),s(v){} Arg(const std::string& v):text(true),n(0),s(v){} };
// `drawn` holds what was drawn last, for tests
static u32 canvas; static std::string pen;
static void Flash(const std::string& path,const std::vector<Arg>& args){ static std::map<u32,u32> known; u32 k=Rd<u32>(canvas+offClass); u32& f=known[k]; if(!f)f=FindFunc(k,"Invoke"); if(!f)return;
  std::vector<std::wstring> text; for(auto& a:args)text.push_back(std::wstring(a.s.begin(),a.s.end())); std::vector<AsValue> v(args.size()+1); memset(v.data(),0,v.size()*sizeof(AsValue)); std::string log=path;
  for(size_t i=0;i<args.size();i++){ v[i].type=args[i].text?3:2; v[i].n=args[i].n; if(args[i].text){ int n=(int)text[i].size()+1; TArr s={(u32)text[i].c_str(),n,n}; v[i].s=s; } char b[40]; sprintf(b,"%.9g",args[i].n); log+="\t"+(args[i].text?args[i].s:std::string(b)); }
  static u8 buf[512]; memset(buf,0,sizeof buf); std::wstring m(path.begin(),path.end()); int at=0; for(auto& p:Props(f)){ if(p.type=="StrProperty"&&at==0){ TArr s={(u32)m.c_str(),(int)m.size()+1,(int)m.size()+1}; *(TArr*)(buf+p.offset)=s; at=1; } else if(p.type=="ArrayProperty"&&at==1){ TArr a={(u32)v.data(),(int)args.size(),(int)args.size()}; *(TArr*)(buf+p.offset)=a; at=2; } }
  if(at!=2)return; WORD num=Rd<WORD>(FuncNumAddr(f)); *(WORD*)FuncNumAddr(f)=0; Call(canvas,f,buf); *(WORD*)FuncNumAddr(f)=num; drawn.push_back(log); }
static void Pen(const std::string& m,const std::vector<Arg>& a){ Flash(pen+"."+m,a); }
static float FlashNumber(const std::string& path){ return (float)atof(Unquote(CallText(canvas,"GetVariableNumber",{path})).c_str()); }
static bool NewClip(const char* name,int depth){ drawn.clear(); pen=std::string("_root.")+name; Flash("_root.createEmptyMovieClip",{name,depth-16384}); return true; }
static void Oval(float x,float y,float rx,float ry,int color){ Pen("lineStyle",{}); Pen("beginFill",{color,100}); Pen("moveTo",{x+rx,y}); const float s=0.785398f,k=1/cosf(s/2); for(int i=1;i<=8;i++){ float a=i*s,b=a-s/2; Pen("curveTo",{x+rx*k*cosf(b),y+ry*k*sinf(b),x+rx*cosf(a),y+ry*sinf(a)}); } Pen("endFill",{}); }
static void Shape(const std::vector<float>& p,int color,int alpha){ Pen("lineStyle",{}); Pen("beginFill",{color,alpha}); Pen("moveTo",{p[0],p[1]}); for(size_t i=2;i+1<p.size();i+=2)Pen("lineTo",{p[i],p[i+1]}); Pen("endFill",{}); }
static void Line(const std::vector<float>& p,float x,float y,float w,float h,float thick,int color){ Pen("lineStyle",{thick,color,100}); Pen("moveTo",{x+p[0]*w,y+p[1]*h}); for(size_t i=2;i+1<p.size();i+=2)Pen("lineTo",{x+p[i]*w,y+p[i+1]*h}); }
static std::vector<std::vector<float>> Letter(char c){ switch(c){
  case 'A':return {{0,1,0,.2f,.2f,0,.8f,0,1,.2f,1,1},{0,.62f,1,.62f}}; case 'R':return {{0,1,0,0,.8f,0,1,.15f,1,.42f,.8f,.57f,0,.57f},{.5f,.57f,1,1}};
  case 'C':return {{1,.28f,1,.17f,.8f,0,.2f,0,0,.17f,0,.83f,.2f,1,.8f,1,1,.83f,1,.72f}}; case 'H':return {{0,0,0,1},{1,0,1,1},{0,.5f,1,.5f}}; case 'I':return {{0,0,0,1}};
  case 'P':return {{0,1,0,0,.8f,0,1,.15f,1,.45f,.8f,.6f,0,.6f}}; case 'E':return {{1,0,0,0,0,1,1,1},{0,.5f,.8f,.5f}}; case 'L':return {{0,0,0,1,1,1}};
  case 'G':return {{1,.28f,1,.17f,.8f,0,.2f,0,0,.17f,0,.83f,.2f,1,.8f,1,1,.83f,1,.55f,.6f,.55f}}; default:return {{.2f,0,.8f,0,1,.17f,1,.83f,.8f,1,.2f,1,0,.83f,0,.17f,.2f,0}}; } }
static void DrawLogo(){ // under "CONUNDRUM", and Archipelago's circles in the window of the Q
  Shape({636,304,1022,300,1027,353,632,357},0,100);
  for(int layer=0;layer<3;layer++){ static const float thick[]={9,6,2.5f}; static const int color[]={0x3D7BE8,0x9CCBFF,0xF2F9FF}; float x=661; for(char c:std::string("ARCHIPELAGO")){ float w=c=='I'?0.f:22.f; for(auto& s:Letter(c))Line(s,x,313-(layer==2?1.f:0.f),w,31,thick[layer],color[layer]); x+=w+12; } }
  const float x=417.6f,y=174.7f,z=0.183f; Oval(x,y+1,62.5f,58.5f,0x16275A);
  struct Ball{ int x,y,color; }; for(auto& b:std::vector<Ball>{{0,-155,0xC97682},{-146,-73,0xEEE391},{145,-73,0x75C275},{-146,69,0x767EBD},{145,69,0xCA94C2},{0,155,0xD9A07D}}){ Oval(x+b.x*z,y+b.y*z,128*z,128*z,0x16275A); Oval(x+b.x*z,y+b.y*z,100*z,100*z,b.color); } }
static int texts; static void Text(const std::string& s,float x,float y,float w,float size,const char* color){ std::string n="t"+std::to_string(texts++),t=pen+"."+n; Pen("createTextField",{n,100+texts,x,y,w,size*1.7f});
  for(const char* v:{"embedFonts","html"})CallText(canvas,"SetVariableBool",{t+"."+v,"true"}); CallText(canvas,"SetVariableBool",{t+".selectable","false"}); std::string html="<font face='$WonkersFont' size='"+std::to_string((int)size)+"' color='"+color+"'>"+s+"</font>"; CallText(canvas,"SetVariableString",{t+".htmlText",html}); drawn.push_back("TEXT\t"+std::to_string((int)x)+"\t"+std::to_string((int)y)+"\t"+std::to_string((int)size)+"\t"+color+"\t"+s); }
static void Row(const std::string& name,bool open,float x,float y){
  if(open)Line({0,.5f,.35f,.9f,1,0},x,y+5,14,13,3,0x7BE08A); else { Shape({x,y+10,x+14,y+10,x+14,y+20,x,y+20},0xE0707A,100); Line({0,1,0,.4f,.3f,0,.7f,0,1,.4f,1,1},x+3,y+3,8,8,2,0xE0707A); }
  Text(name,x+24,y,270,16,open?"#FFFFFF":"#8FA3BF"); }
static const char* DIMS[][2]={{"Fluffy","Fluffy"},{"Heavy","Heavy"},{"SlowMo","Slow Motion"},{"ReverseGrav","Reverse Gravity"}};
static void DrawTracker(){ texts=0; const float x=70; float y=112; Shape({x-22,y-14,x+318,y-18,x+322,y+506,x-18,y+510},0x0A1430,78);
  Text("DIMENSIONS",x,y,290,20,"#9CCBFF"); y+=32; for(auto& d:DIMS){ Row(d[1],!lockedDims.count(d[0]),x,y); y+=25; }
  y+=10; Text("PUZZLE ELEMENTS",x,y,290,20,"#9CCBFF"); y+=32; for(auto k:CATS){ Row(CatName(k),!locks.count(k),x,y); y+=25; } }
static bool Open(u32 hud,const char* name,u32& movie){ Prop p; u32 a; if(!Resolve(hud,name,p,a))return false; movie=Rd<u32>(a); return Alive(movie)&&Resolve(movie,"bMovieIsOpen",p,a)&&(Rd<u32>(a)&p.mask); }
static void MenuDraw(u32 c){ static DWORD last; DWORD t=GetTickCount(); if(t-last<200)return; last=t; Prop p; u32 a; if(!Resolve(c,"myHUD",p,a))return; u32 hud=Rd<u32>(a),m; if(!Alive(hud))return;
  if(Open(hud,"MainMenuMovie",m)){ canvas=m; if(FlashNumber("_root.qcap._height")<1&&FlashNumber("_root.btn_PressStart._x")>0){ NewClip("qcap",27); DrawLogo(); Log("menu: drew the logo, height %g",FlashNumber("_root.qcap._height")); } }
  static u32 on; static std::string shown; if(!(ap||practice)||!Open(hud,"PauseMenuMovie",m)){ on=0; return; }
  std::string now; for(auto& s:lockedDims)now+=s+","; for(auto& s:locks)now+=s+","; canvas=m; if(on==m&&shown==now&&FlashNumber("_root.qcap._height")>1)return; on=m; shown=now; NewClip("qcap",19); /* 19: the last layer that turns with the page */ DrawTracker(); Log("pause menu: drew what is locked, height %g",FlashNumber("_root.qcap._height")); }

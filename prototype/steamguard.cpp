// Test runs only: lets the game see the real Steam licence, but keeps every write away from the account.
// Cloud saves go to a local folder, achievements and stats are ignored, leaderboards are never found.
#include "qcap.h"
static wchar_t root[MAX_PATH]; static bool noDlc;
static std::wstring F(const char* n){ std::wstring s(root); s+=L"\\cloud_"; for(;*n;n++) s+=(*n=='/'||*n=='\\')?L'_':(wchar_t)*n; return s; }
static bool __fastcall FileWrite(void*,int,const char* n,const void* d,int c){ FILE* f=_wfopen(F(n).c_str(),L"wb"); if(f){ fwrite(d,1,c,f); fclose(f);} Log("save %s (%d bytes) kept local",n,c); return f!=0; }
static int __fastcall FileRead(void*,int,const char* n,void* d,int c){ FILE* f=_wfopen(F(n).c_str(),L"rb"); int r=0; if(f){ r=(int)fread(d,1,c,f); fclose(f);} Log("load %s: %d bytes from local",n,r); return r; }
static bool __fastcall One(void*,int,const char*){ return false; }
static UINT64 __fastcall Share(void*,int,const char*){ return 0; }
static bool __fastcall Two(void*,int,const char*,int){ return false; }
static bool __fastcall Exists(void*,int,const char* n){ return GetFileAttributesW(F(n).c_str())!=INVALID_FILE_ATTRIBUTES; }
static int __fastcall Size(void*,int,const char* n){ FILE* f=_wfopen(F(n).c_str(),L"rb"); if(!f)return 0; fseek(f,0,SEEK_END); int r=ftell(f); fclose(f); return r; }
static bool __fastcall SetStat(void*,int,const char*,u32){ return true; }
static bool __fastcall SetAch(void*,int,const char* n){ Log("achievement %s ignored",n); return true; }
static bool __fastcall Store(void*,int){ return true; }
static bool __fastcall Progress(void*,int,const char*,u32,u32){ return true; }
static bool __fastcall Reset(void*,int,bool){ return true; }
static UINT64 __fastcall Find3(void*,int,const char* n,int,int){ Log("leaderboard %s hidden",n); return 0; }
static UINT64 __fastcall Find1(void*,int,const char* n){ Log("leaderboard %s hidden",n); return 0; }
typedef bool(__fastcall* App)(void*,int,u32); static App realSub,realDlc;
static bool __fastcall Sub(void* t,int e,u32 id){ bool r=realSub(t,e,id); if(noDlc&&id!=200010)r=false; Log("licence %u: %d",id,r); return r; }
static bool __fastcall Dlc(void* t,int e,u32 id){ bool r=realDlc(t,e,id); if(noDlc)r=false; Log("dlc installed %u: %d",id,r); return r; }
static void* Shadow(void* o,std::map<int,void*> over,void** keep6=0){ static std::map<void*,void**> made; if(!o)return o; if(made.count(o))return o; void** v=*(void***)o; void** n=new void*[80]; for(int i=0;i<80;i++) if(!SafeRead(v+i,n+i,4))n[i]=0; if(keep6){keep6[0]=n[6];keep6[1]=n[7];} for(auto& k:over)n[k.first]=k.second; *(void***)o=n; made[o]=n; return o; }
typedef void*(__cdecl* Get)();
static void* Real(const char* n){ return ((Get)GetProcAddress(GetModuleHandleA("steam_api.dll"),n))(); }
void* __cdecl GuardStorage(){ return Shadow(Real("SteamRemoteStorage"),{{0,FileWrite},{1,FileRead},{2,One},{3,One},{4,Share},{5,Two},{6,Exists},{7,Exists},{8,Size}}); }
void* __cdecl GuardStats(){ return Shadow(Real("SteamUserStats"),{{3,SetStat},{4,SetStat},{7,SetAch},{8,SetAch},{10,Store},{13,Progress},{19,Reset},{20,Find3},{21,Find1}}); }
void* __cdecl GuardApps(){ void* k[2]={0}; void* o=Shadow(Real("SteamApps"),{{6,Sub},{7,Dlc}},k); if(k[0]){realSub=(App)k[0];realDlc=(App)k[1];} return o; }
void GuardInit(const wchar_t* dir){ wcscpy(root,dir); char v[8]; noDlc=GetEnvironmentVariableA("QCAP_NODLC",v,8)>0; Log("steam guard on, dlc hidden: %d",noDlc); }

// Proxy dinput8.dll: loads with the game, finds the engine, listens on 127.0.0.1.
#include "qcap.h"
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <shlobj.h>
#include <stdarg.h>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib,"user32.lib")
static HMODULE self; static wchar_t dir[MAX_PATH]; static CRITICAL_SECTION logCs;
std::wstring ModFile(const wchar_t* name){ return std::wstring(dir)+L"\\"+name; }
std::string ModResource(const wchar_t* name){ HRSRC r=FindResourceW(self,name,(LPCWSTR)RT_RCDATA); HGLOBAL g=r?LoadResource(self,r):0; const char* p=g?(const char*)LockResource(g):0; return p?std::string(p,SizeofResource(self,r)):std::string(); }
void Log(const char* f,...){ EnterCriticalSection(&logCs); wchar_t p[MAX_PATH]; swprintf(p,MAX_PATH,L"%s\\qcap.log",dir); FILE* h=_wfopen(p,L"a"); if(h){ SYSTEMTIME t;GetLocalTime(&t); fprintf(h,"%02d:%02d:%02d.%03d ",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds); va_list a;va_start(a,f);vfprintf(h,f,a);va_end(a); fputc('\n',h); fclose(h);} LeaveCriticalSection(&logCs); }
static __declspec(thread) int probing; // set during a guarded read: a fault there is expected and not worth logging
bool SafeRead(const void* p,void* o,size_t n){ probing++; __try{ memcpy(o,p,n); probing--; return true; }__except(1){ probing--; return false; } }
extern void StartBridge();
static bool testMode; static wchar_t userDir[MAX_PATH];
// Test mode keeps the run away from the player's own settings folder, Steam cloud save and leaderboards.
const wchar_t* UserDir(){ return userDir; }
static HRESULT WINAPI MyFolder(HWND,int,HANDLE,DWORD,LPWSTR out){ wcscpy(out,userDir); return S_OK; }
extern void* __cdecl GuardStorage(); extern void* __cdecl GuardStats(); extern void* __cdecl GuardApps(); extern void GuardInit(const wchar_t*);
static bool PatchImport(const char* dll,const char* fn,void* to){ u32 b=(u32)GetModuleHandleW(0); auto nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); auto d=(IMAGE_IMPORT_DESCRIPTOR*)(b+nt->OptionalHeader.DataDirectory[1].VirtualAddress);
  for(;d->Name;d++) if(!_stricmp((char*)(b+d->Name),dll)){ auto o=(IMAGE_THUNK_DATA*)(b+(d->OriginalFirstThunk?d->OriginalFirstThunk:d->FirstThunk)); auto t=(IMAGE_THUNK_DATA*)(b+d->FirstThunk); for(;o->u1.AddressOfData;o++,t++) if(!(o->u1.Ordinal&0x80000000)&&!strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b+o->u1.AddressOfData))->Name,fn)){ DWORD p;VirtualProtect(t,4,PAGE_READWRITE,&p);t->u1.Function=(u32)to;VirtualProtect(t,4,p,&p);return true; } } return false; }
// Mouse and focus calls act on the whole Windows session, even from a hidden desktop, so test runs must never make them.
static BOOL WINAPI NoClip(const RECT*){ return TRUE; }
static BOOL WINAPI NoSetPos(int,int){ return TRUE; }
static BOOL WINAPI NoFore(HWND){ return TRUE; }
static HWND WINAPI NoWnd(HWND h){ return h; }
static UINT WINAPI NoInput(UINT n,LPINPUT,int){ return n; }
static BOOL WINAPI NoRelease(){ return TRUE; }
static LONG WINAPI NoMode(DEVMODEW*,DWORD){ return DISP_CHANGE_SUCCESSFUL; }
static BOOL WINAPI NoHotKey(HWND,int,UINT,UINT){ return TRUE; }
static HHOOK WINAPI NoHook(int,HOOKPROC,HINSTANCE,DWORD){ return (HHOOK)1; }
static BOOL (WINAPI* realSpi)(UINT,UINT,PVOID,UINT)=SystemParametersInfoW;
static BOOL WINAPI SafeSpi(UINT a,UINT u,PVOID p,UINT w){ switch(a){ case SPI_SETSCREENSAVEACTIVE: case SPI_SETSTICKYKEYS: case SPI_SETTOGGLEKEYS: case SPI_SETFILTERKEYS: case SPI_SETMOUSE: case SPI_SETMOUSESPEED: case SPI_SETSCREENSAVERRUNNING: case SPI_SETSCREENSAVETIMEOUT: Log("blocked system setting change %x",a); return TRUE; } return realSpi(a,u,p,0); }
static bool Overwrite(const char* fn,void* to){ u32 f=(u32)GetProcAddress(LoadLibraryA("user32.dll"),fn); if(!f)return false; DWORD p; if(!VirtualProtect((void*)f,5,PAGE_EXECUTE_READWRITE,&p))return false; *(u8*)f=0xE9; *(u32*)(f+1)=(u32)to-(f+5); VirtualProtect((void*)f,5,p,&p); FlushInstructionCache(GetCurrentProcess(),(void*)f,5); return *(u8*)f==0xE9; }
static bool QuietInput(){ struct{const char* n;void* f;} t[]={{"ClipCursor",NoClip},{"SetCursorPos",NoSetPos},{"SetForegroundWindow",NoFore},{"SetCapture",NoWnd},{"ReleaseCapture",NoRelease},{"SendInput",NoInput},{"ChangeDisplaySettingsW",NoMode},{"RegisterHotKey",NoHotKey}}; bool all=true; for(auto& x:t){ bool ok=Overwrite(x.n,x.f); PatchImport("USER32.dll",x.n,x.f); Log("blocked %s: %d",x.n,ok); all&=ok; }
  all&=PatchImport("USER32.dll","SetWindowsHookExW",NoHook); all&=PatchImport("USER32.dll","SystemParametersInfoW",SafeSpi); if(!all)return false;
  RECT r={10,10,20,20},b,a; GetClipCursor(&b); ClipCursor(&r); GetClipCursor(&a); bool same=!memcmp(&a,&b,sizeof a); Log("cursor self-test: %s",same?"unaffected":"CHANGED"); return all&&same; }
extern volatile u32 lastObj,lastFn;
static LONG WINAPI Veh(EXCEPTION_POINTERS* e){ if(probing)return 0; static int n; u32 c=e->ExceptionRecord->ExceptionCode, a=(u32)e->ExceptionRecord->ExceptionAddress; CONTEXT* x=e->ContextRecord; if(c==0xC0000005&&(a==0x91f981||a==0x91f9c1||a==0x91fa01||a==0x91fa41)&&!x->Ecx){ static int k; if(k++<5)Log("null render object at %08x from %08x, skipped",a,((u32*)x->Esp)[1]); x->Eax=0; x->Eip=((u32*)x->Esp)[1]; x->Esp+=8; return -1; }
  HMODULE m=0; GetModuleHandleExA(6,(char*)a,&m); static int cx; bool cpp=c==0xE06D7363; if((c==0xC0000005||c==0xC0000409||c==0xC00000FD||c==0x80000003||cpp&&cx++<3)&&n<60){ n++; char nm[MAX_PATH]="?"; if(m)GetModuleFileNameA(m,nm,MAX_PATH); Log("exception %08x at %08x (%s+%x) ebp %08x",c,a,strrchr(nm,'\\')?strrchr(nm,'\\')+1:nm,a-(u32)m,e->ContextRecord->Ebp); if(c==0xC0000005){ std::string s; char t[16]; u32* p=(u32*)x->Esp; for(int i=0,k=0;i<600&&k<24;i++){ u32 v; if(!SafeRead(p+i,&v,4))break; if(v>0x401000&&v<0xffa000){ BYTE q[5]; if(SafeRead((void*)(v-5),q,5)&&(q[0]==0xe8||q[3]==0xff||q[2]==0xff)){ sprintf(t,"%08x ",v); s+=t; k++; } } } Log("   in %s . %s, fn %x flags %x regs eax %x ecx %x edx %x esi %x edi %x; stack %s",ue::processEvent?ue::Path(lastObj).c_str():"",ue::processEvent?ue::Path(lastFn).c_str():"",lastFn,Rd<u32>(x->Ebp+0xa0),x->Eax,x->Ecx,x->Edx,x->Esi,x->Edi,s.c_str()); } u32 b=e->ContextRecord->Ebp; for(int i=0;i<8&&b;i++){ u32 r[2]; if(!SafeRead((void*)b,r,8))break; Log("   from %08x",r[1]); b=r[0]; } } return 0; }
static bool muteOn=true,said;
static void Mute(){ IMMDeviceEnumerator* e=0; if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),0,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&e)))return; IMMDeviceCollection* c=0; UINT n=0; if(SUCCEEDED(e->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&c))){ c->GetCount(&n); for(UINT i=0;i<n;i++){ IMMDevice* d=0; IAudioSessionManager* m=0; ISimpleAudioVolume* v=0; if(SUCCEEDED(c->Item(i,&d))&&SUCCEEDED(d->Activate(__uuidof(IAudioSessionManager),CLSCTX_ALL,0,(void**)&m))&&SUCCEEDED(m->GetSimpleAudioVolume(0,FALSE,&v))){ HRESULT h=v->SetMute(muteOn,0); BOOL is=0; v->GetMute(&is); if(!said)Log("audio device %u mute hr %x muted %d",i,h,is); } if(v)v->Release(); if(m)m->Release(); if(d)d->Release(); } c->Release(); } said=n>0; e->Release(); }
// Windows remembers the mute for this program. So a muted run leaves a mark, and the next run a person starts turns the sound back on.
static void MarkPath(wchar_t* p){ swprintf(p,MAX_PATH,L"%s\\qcap_muted.txt",dir); }
static DWORD WINAPI Muter(void*){ CoInitializeEx(0,COINIT_MULTITHREADED); wchar_t f[MAX_PATH]; MarkPath(f); if(FILE* h=_wfopen(f,L"w")){ fputs("muted by a test run",h); fclose(h); } for(int i=0;;i++){ Mute(); Sleep(2000); if(i==8&&getenv("QCAP_TESTSOUND")){ said=false; muteOn=false; Mute(); said=false; muteOn=true; Mute(); } } }
static DWORD WINAPI Unmuter(void*){ wchar_t f[MAX_PATH]; MarkPath(f); if(GetFileAttributesW(f)==INVALID_FILE_ATTRIBUTES)return 0; CoInitializeEx(0,COINIT_MULTITHREADED); muteOn=false; Log("sound back on after a muted test run"); for(int i=0;i<20;i++){ Mute(); Sleep(1000); } DeleteFileW(f); return 0; }
// Hidden test runs have no renderer, so texture streaming never finishes: skip the endless wait for it (in memory only).
static void SkipStreamWait(){ static const BYTE pat[]={0x8b,0x0d,0,0,0,0,0xd9,0xee,0x8b,0x01,0x8b,0x50,0x10,0x6a,0x00,0x51,0xd9,0x1c,0x24,0xff,0xd2,0xc3}; auto b=(BYTE*)GetModuleHandleW(0); auto nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); auto s=IMAGE_FIRST_SECTION(nt); BYTE* hit=0; int n=0; for(BYTE* p=b+s->VirtualAddress,*e=p+s->Misc.VirtualSize-sizeof pat;p<e;p++){ size_t i=0; for(;i<sizeof pat;i++) if((i<2||i>5)&&p[i]!=pat[i])break; if(i==sizeof pat){hit=p;n++;} } if(n==1){ DWORD o; VirtualProtect(hit,3,PAGE_EXECUTE_READWRITE,&o); BYTE c[]={0x31,0xc0,0xc3}; memcpy(hit,c,3); VirtualProtect(hit,3,o,&o); FlushInstructionCache(GetCurrentProcess(),hit,3);} Log("streaming wait: %d match, %p",n,hit); }
static DWORD WINAPI Main(void*){ for(int i=0;i<600;i++){ Sleep(500); if(ue::Discover()){ if(testMode&&wcsstr(GetCommandLineW(),L"nullrhi"))SkipStreamWait(); StartBridge(); return 0; } } Log("engine not found"); return 0; }
extern "C" HRESULT WINAPI DirectInput8Create_(HINSTANCE h,DWORD v,REFIID r,void** o,void* u){ static HRESULT(WINAPI*real)(HINSTANCE,DWORD,REFIID,void**,void*); if(!real){ wchar_t p[MAX_PATH]; GetSystemDirectoryW(p,MAX_PATH); wcscat(p,L"\\dinput8.dll"); *(FARPROC*)&real=GetProcAddress(LoadLibraryW(p),"DirectInput8Create"); } return real(h,v,r,o,u); }
#pragma comment(linker,"/export:DirectInput8Create=_DirectInput8Create_@20")
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,void*){ if(why==DLL_PROCESS_ATTACH){ self=h; InitializeCriticalSection(&logCs); GetModuleFileNameW(h,dir,MAX_PATH); *wcsrchr(dir,'\\')=0; char v[8]; testMode=GetEnvironmentVariableA("QCAP_TEST",v,8)>0; Log("--- loaded, test mode %d",testMode);
    // The Steam guard and the separate settings folder are always on in this prototype, also when a person plays it.
    if(testMode&&!QuietInput()){ Log("input block failed, exiting"); TerminateProcess(GetCurrentProcess(),99); }
    AddVectoredExceptionHandler(1,Veh); swprintf(userDir,MAX_PATH,L"%s\\..\\..\\%s",dir,testMode?L"testuser":_wgetenv(L"QCAP_GLITCH")?L"glitchuser":_wgetenv(L"QCAP_PRACTICE")?L"practiceuser":L"playuser"); { wchar_t full[MAX_PATH]; if(GetFullPathNameW(userDir,MAX_PATH,full,0))wcscpy(userDir,full); } CreateDirectoryW(userDir,0); GuardInit(userDir);
    bool steamSafe=PatchImport("steam_api.dll","SteamRemoteStorage",GuardStorage)&PatchImport("steam_api.dll","SteamUserStats",GuardStats)&PatchImport("steam_api.dll","SteamApps",GuardApps), own=PatchImport("SHELL32.dll","SHGetFolderPathW",MyFolder);
    Log("redirect settings %d, steam writes blocked %d",own,steamSafe); if(!steamSafe||!own){ Log("guard failed, exiting"); TerminateProcess(GetCurrentProcess(),95); }
    CreateThread(0,0,testMode||getenv("QCAP_MUTE")?Muter:Unmuter,0,0,0);
    CreateThread(0,0,Main,0,0,0); } return TRUE; }

// Shared declarations for the Quantum Conundrum prototype mod.
#pragma once
#include <winsock2.h>
#include <windows.h>
#include <string>
#include <random>
#include <vector>
#include <map>
#include <set>
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64;
void Log(const char* fmt, ...);
bool SafeRead(const void* p, void* out, size_t n);
template<class T> T Rd(u32 a, T def = T()) { T v; return SafeRead((void*)a, &v, sizeof v) ? v : def; }
struct TArr { u32 data; int num; int max; };

// Unreal Engine 3 reflection, discovered at run time (see reflect.cpp).
namespace ue {
  extern u32 gNames, gObjects, processEvent;
  extern std::vector<u32> cands; extern int offName, offClass, offOuter;
  bool Discover();                  // true once every offset below is known
  int Count(); u32 Obj(int i);
  std::string NameAt(u32 fnameAddr); std::string Name(u32 obj); std::string ClassName(u32 obj); std::string Path(u32 obj);
  bool IsA(u32 obj, const char* cls);
  u32 Find(const char* cls, const char* path);             // object by class and (suffix of) path
  std::vector<u32> Instances(const char* cls);             // live instances, no defaults
  void Track(const std::vector<std::string>& kinds); int Sweep(); void SweepAll(); std::vector<u32> Live(const char* cls); // cheap: kept up to date in slices
  struct Prop { u32 obj; std::string type; int offset; u32 mask; int elem; };
  bool FindProp(u32 klass, const char* name, Prop& out);   // searches parent classes too
  u32 FindFunc(u32 klass, const char* name);
  std::string EnumName(const Prop& p,int v); std::vector<Prop> Props(u32 strct); std::string PName(const Prop&);
  int FuncParmSize(u32 fn); u32 FuncFlags(u32 fn); u32 FuncNumAddr(u32 fn);
  u32 StructOf(const Prop& p); Prop InnerOf(const Prop& p); int PropSize(u32 strct);
}

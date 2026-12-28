// src/boot.h against a pretended disk. With a manifest as an argument: that one, as the build makes it.
#include <ihu/ihu.h>
#include "../src/boot.h"
#include <algorithm>
static std::map<std::wstring,std::string> disk; static std::wstring name_[8]; static size_t place[8]; static bool locked,full_;
void ihu_log(const wchar_t*,...) {} void Sleep(DWORD) {} DWORD GetTickCount() { return 1; }
HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; }
static DWORD seek_(HANDLE h,LONG d,LONG*,DWORD how) { assert(!how); return (DWORD)(place[(size_t)h]=(size_t)d); }
void *GetProcAddressW(HANDLE,const wchar_t *n) { assert(std::wstring(n)==L"SetFilePointer"); return (void*)seek_; }
HANDLE CreateFileW(const wchar_t *n,DWORD access,DWORD,void*,DWORD how,DWORD,HANDLE) {
    if(access==GENERIC_WRITE && locked) return INVALID_HANDLE_VALUE;
    if(how==CREATE_ALWAYS) disk[n]=""; else if(!disk.count(n)) return INVALID_HANDLE_VALUE;
    for(size_t i=1;i<8;i++) if(name_[i].empty()) { name_[i]=n; place[i]=0; return (HANDLE)i; }
    assert(!"files are left open"); return 0;
}
BOOL CloseHandle(HANDLE h) { assert(!name_[(size_t)h].empty()); name_[(size_t)h].clear(); return 1; }
BOOL ReadFile(HANDLE h,void *to,DWORD n,DWORD *got,void*) { auto &f=disk[name_[(size_t)h]]; *got=(DWORD)f.copy((char*)to,n,place[(size_t)h]); return 1; }
BOOL WriteFile(HANDLE h,const void *p,DWORD n,DWORD *put,void*) { if(full_) return 0; auto &f=disk[name_[(size_t)h]]; f.resize(std::max(f.size(),place[(size_t)h]+n)); f.replace(place[(size_t)h],n,(const char*)p,n); place[(size_t)h]+=n; *put=n; return 1; }
BOOL FlushFileBuffers(HANDLE) { return 1; } DWORD GetFileSize(HANDLE h,DWORD*) { return (DWORD)disk[name_[(size_t)h]].size(); }
BOOL DeleteFileW(const wchar_t *n) { return (BOOL)disk.erase(n); }
HANDLE FindFirstFileW(const wchar_t *n,WIN32_FIND_DATAW*) { return disk.count(n) ? (HANDLE)9 : INVALID_HANDLE_VALUE; } BOOL FindClose(HANDLE) { return 1; }
int wsprintfW(wchar_t *to,const wchar_t *f,...) { std::wstring s(f); for(size_t i=0;(i=s.find(L"%s",i))!=s.npos;i+=3) s.replace(i,2,L"%ls"); va_list v; va_start(v,f); const int n=vswprintf(to,340,s.c_str(),v); va_end(v); return n; }
static std::string wide(const char *s) { std::string o; for(;*s;s++) { o+=*s; o+='\0'; } return o; }
int main(int c,char **v) {
    const wchar_t *base=L"\\q\\",*app=L"\\q\\app\\",*M=L"\\q\\app\\ManifestFile.ini",*S=L"\\q\\data\\autostart",*T=L"\\q\\data\\autostart-try";
    std::string asleep="\xff\xfe"+wide("[Common]\nPackageID = 0x000000E9\n;erviceProcessName1 = \"SensusCarPlayReceiver.exe\"\n\n[Framework]\n");
    if(c>1) { FILE *f=fopen(v[1],"rb"); assert(f); char b[32768]; asleep.assign(b,fread(b,1,sizeof b,f)); fclose(f); assert(asleep.size()<32768); }
    std::string awake=asleep; const size_t at=asleep.find(wide(";erviceProcessName1")); assert(at!=asleep.npos && asleep.find(wide("[Common]"))<at && asleep.find(wide("[ApplicationName"))>at); awake[at]='S';
    // The switch: one letter, there and back
    disk[M]=asleep; assert(!boot::wanted(base)); assert(boot::set(base,app,true) && boot::wanted(base) && disk[M]==awake); assert(boot::set(base,app,true) && disk[M]==awake);
    disk[T]="1"; assert(boot::set(base,app,false) && !boot::wanted(base) && disk[M]==asleep && !disk.count(T)); assert(boot::manifest(app,false) && disk[M]==asleep);
    // It cannot be written: what is shown is what there is
    disk[S]="1"; disk[M]=awake; locked=true; assert(!boot::set(base,app,false) && boot::wanted(base) && disk[M]==awake); locked=false; disk[M]=asleep; disk.erase(S); full_=true; assert(!boot::set(base,app,true)); full_=false; disk.erase(S);
    // Another manifest: not on, and nothing in it is changed; off is always possible
    disk[M]="\xff\xfe"+wide("[Common]\nServiceProcessName1 = \"Other.exe\"\n"); const std::string other=disk[M]; assert(!boot::set(base,app,true) && !boot::wanted(base) && disk[M]==other); assert(boot::set(base,app,false)); disk.erase(M); assert(!boot::set(base,app,true) && !boot::wanted(base));
    // Starts: good ones leave nothing; after two bad ones one goes without, and then it is tried again
    for(int i=0;i<3;i++) { assert(boot::begin(base) && disk[T].size()==1); boot::good(base); assert(!disk.count(T)); }
    assert(boot::begin(base) && boot::begin(base) && disk[T].size()==2); assert(!boot::begin(base) && !disk.count(T)); assert(boot::begin(base)); boot::good(base);
    full_=true; assert(!boot::begin(base)); full_=false;
    assert(!boot::update()); disk[L"\\HDD3\\homebrew\\Store\\qta\\0x000000E9.zip"]=""; assert(boot::update());
    for(auto &n:name_) assert(n.empty());
    puts("OK");
}

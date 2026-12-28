#pragma once
// "Start with the car". The file data\autostart says that it is wanted. The radio starts a program of an app by itself, about a
// minute after it was switched on, if the app's manifest names it as its service. Ours names the receiver, in a line that is
// a comment as shipped: only the switch in the settings brings it to life, by changing its first letter in place. So a
// receiver that crashes cannot take the radio down at every start for those who never asked for it (known from Homebrew on
// other radios). For those who did, a start that ends badly is counted, and after two of them one start goes without.
// Whether the radio reads a manifest changed like that at its next start is not known yet; an app that was in the fourth
// tile is opened by the radio itself after some 70 s, and begins to listen then (main.cpp).
namespace boot {
enum : unsigned { Most=2, Good=30000 };                   // bad starts in a row; ms after which a start counts as good
static wchar_t file[340];
static const wchar_t *in(const wchar_t *base,const wchar_t *name) { wsprintfW(file,L"%sdata\\%s",base,name); return file; }
static bool there(const wchar_t *path,unsigned *size=0) {
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(h==INVALID_HANDLE_VALUE) return false;
    if(size) *size=GetFileSize(h,0);
    CloseHandle(h);
    return true;
}
static bool put(const wchar_t *path,unsigned size) {
    HANDLE h=CreateFileW(path,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(h==INVALID_HANDLE_VALUE) return false;
    DWORD n=0;
    const bool ok=WriteFile(h,"1111",size,&n,0) && n==size && FlushFileBuffers(h);
    CloseHandle(h);
    return ok;
}
static bool wanted(const wchar_t *base) { return there(in(base,L"autostart")); }
// Where the line's first letter is in the manifest, which is UTF-16; ~0: there is no such line
static unsigned find(const unsigned char *p,unsigned n) {
    static const char line[]="erviceProcessName1 = \"SensusCarPlayReceiver.exe\"";
    for(unsigned at=2;at+sizeof line*2<=n;at+=2) {
        if((p[at]!='S' && p[at]!=';') || p[at+1] || p[at-2]!='\n') continue;
        unsigned i=0;
        while(line[i] && p[at+2+2*i]==(unsigned char)line[i] && !p[at+3+2*i]) ++i;
        if(!line[i]) return at;
    }
    return ~0u;
}
// app: the folder of the programs
static bool manifest(const wchar_t *app,bool on) {
    static unsigned char all[32768];
    static wchar_t path[340];
    auto seek=(DWORD(*)(HANDLE,LONG,LONG*,DWORD))GetProcAddressW(LoadLibraryW(L"coredll.dll"),L"SetFilePointer");
    wsprintfW(path,L"%sManifestFile.ini",app);
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    DWORD n=0;
    const bool read=h!=INVALID_HANDLE_VALUE && ReadFile(h,all,sizeof all,&n,0);
    if(h!=INVALID_HANDLE_VALUE) CloseHandle(h);
    const unsigned at=read ? find(all,n) : ~0u;
    if(at==~0u && read && !on) return true;               // nothing to put to sleep
    if(at==~0u || !seek) { ihu_log(L"[boot] the manifest has no line for the start with the car"); return false; }
    const unsigned char now[2]={(unsigned char)(on ? 'S' : ';'),0};
    if(all[at]==now[0]) return true;
    bool ok=false;
    for(int i=0;i<10 && !ok;i++) {                        // somebody may be reading it
        if(i) Sleep(50);
        h=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
        if(h==INVALID_HANDLE_VALUE) continue;
        ok=seek(h,(LONG)at,0,0)==at && WriteFile(h,now,2,&n,0) && n==2 && FlushFileBuffers(h);
        CloseHandle(h);
    }
    ihu_log(L"[boot] the radio %s the receiver by itself%s",on ? L"starts" : L"does not start",ok ? L", from its next start on" : L": the manifest could not be changed");
    return ok;
}
// The switch. False: it stays as it was
static bool set(const wchar_t *base,const wchar_t *app,bool on) {
    if(on) {
        if(!put(in(base,L"autostart"),1)) return false;
        if(manifest(app,true)) return true;
        DeleteFileW(in(base,L"autostart"));
        return false;
    }
    if(!manifest(app,false)) return false;
    DeleteFileW(in(base,L"autostart-try"));
    DeleteFileW(in(base,L"autostart"));
    return !wanted(base);
}
// ---- in the receiver, started by the radio
static bool trying;
static bool begin(const wchar_t *base) {
    unsigned bad=0;
    if(there(in(base,L"autostart-try"),&bad) && bad>=Most) {
        ihu_log(L"[boot] the last %u starts ended badly: this one goes without",bad);
        DeleteFileW(file);
        return false;
    }
    trying=put(in(base,L"autostart-try"),bad+1);
    return trying;                                        // without the note nothing would end a chain of bad starts
}
static void good(const wchar_t *base) { if(trying) { trying=false; DeleteFileW(in(base,L"autostart-try")); } }
// Homebrew has put an update of this app where the radio takes it from. It cannot replace programs that run.
static bool update() {
    static WIN32_FIND_DATAW e;
    HANDLE h=FindFirstFileW(L"\\HDD3\\homebrew\\Store\\qta\\0x000000E9.zip",&e);
    if(h==INVALID_HANDLE_VALUE) return false;
    FindClose(h);
    return true;
}
}

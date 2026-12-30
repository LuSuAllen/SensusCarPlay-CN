#pragma once
// Copies the report to the first stick that takes files: a phone in the other socket may
// be in the list as well. 1 done, 2 no stick, 3 failed.
namespace stick {
static bool copy(const wchar_t *from,const wchar_t *to) {
    static unsigned char block[16384];
    HANDLE in=CreateFileW(from,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(in==INVALID_HANDLE_VALUE) return false;
    const DWORD size=GetFileSize(in,0);
    if(size==0 || size==0xFFFFFFFFu) { CloseHandle(in); return false; }   // empty source: leave no empty file on the stick
    HANDLE out=CreateFileW(to,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    bool ok=out!=INVALID_HANDLE_VALUE;
    DWORD n=0,put=0,done=0;
    while(ok) { if(!ReadFile(in,block,sizeof block,&n,0)) ok=false; else if(!n) break; else { ok=WriteFile(out,block,n,&put,0) && put==n; done+=put; } }
    if(out!=INVALID_HANDLE_VALUE) { ok=FlushFileBuffers(out) && ok && done==size; CloseHandle(out); }
    CloseHandle(in);
    if(!ok) DeleteFileW(to);                             // never leave a 0 byte or half written file
    return ok;
}
static wchar_t folder[300];
// Whether a stick is mounted right now (the same \UH<digits> folders run() writes into).
// AOA 探测本身不需要 U 盘；这里只用来给界面的 U 盘提示和"插上后再点保存"用。
static bool found() {
    WIN32_FIND_DATAW entry;
    HANDLE h=FindFirstFileW(L"\\UH*",&entry);
    if(h==INVALID_HANDLE_VALUE) return false;
    static struct { wchar_t name[32]; unsigned at; bool takes; } checked[8];
    static unsigned next;
    const unsigned t=GetTickCount();
    bool any=false;
    do {
        const wchar_t *s=entry.cFileName+2;
        bool ok=(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && *s;
        for(;*s;s++) ok&=*s>='0' && *s<='9';
        if(!ok) continue;
        unsigned slot=8;
        for(unsigned i=0;i<8;i++) if(checked[i].name[0]) {
            bool same=true;
            for(unsigned k=0;k<32;k++) { if(checked[i].name[k]!=entry.cFileName[k]) { same=false; break; } if(!checked[i].name[k]) break; }
            if(same) { slot=i; break; }
        }
        bool takes;
        if(slot<8 && t-checked[slot].at<10000) takes=checked[slot].takes;
        else {
            wchar_t dir[300],tmp[340];
            wsprintfW(dir,L"\\%s\\SensusCarPlay",entry.cFileName);
            CreateDirectoryW(dir,0);
            wsprintfW(tmp,L"%s\\proba.tmp",dir);
            HANDLE out=CreateFileW(tmp,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
            DWORD put=0;
            takes=out!=INVALID_HANDLE_VALUE && WriteFile(out,L"SensusCarPlay",26,&put,0) && put==26 && FlushFileBuffers(out);
            if(out!=INVALID_HANDLE_VALUE) { CloseHandle(out); DeleteFileW(tmp); }
            if(slot==8) slot=next++%8;
            for(unsigned i=0;i<32;i++) checked[slot].name[i]=entry.cFileName[i];
            checked[slot].at=t|1; checked[slot].takes=takes;
        }
        if(takes) { any=true; break; }
    } while(FindNextFileW(h,&entry));
    FindClose(h);
    return any;
}
// Each report saved to the stick carries the time it was made in its name: a later run then
// does not write over the report of an earlier one.
static void stampOf(wchar_t *out) {
    WORD t[8]={0};                                       // SYSTEMTIME: year, month, weekday, day, hour, minute, second, ms
    GetLocalTime((void*)t);
    wsprintfW(out,L"%04u%02u%02u-%02u%02u%02u",t[0],t[1],t[3],t[4],t[5],t[6]);
}
static void datedName(const wchar_t *mark,const wchar_t *name,wchar_t *to) {
    const wchar_t *dot=0; for(const wchar_t *p=name;*p;p++) if(*p==L'.') dot=p;
    unsigned n=0; if(dot) { while(name+n<dot) { to[n]=name[n]; n++; } to[n++]=L'_'; for(const wchar_t *m=mark;*m;m++) to[n++]=*m; while(*dot) to[n++]=*dot++; }
    else for(const wchar_t *p=name;*p;p++) to[n++]=*p;
    to[n]=0;
}
static unsigned run(const wchar_t *base) {
    WIN32_FIND_DATAW entry;
    folder[0]=0;
    wchar_t from[340],to[400];
    HANDLE h=FindFirstFileW(L"\\UH*",&entry);
    if(h==INVALID_HANDLE_VALUE) return 2;
    do {
        const wchar_t *s=entry.cFileName+2;
        bool good=(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && *s;
        for(;*s;s++) good&=*s>='0' && *s<='9';
        if(!good) continue;
        wsprintfW(folder,L"\\%s\\SensusCarPlay",entry.cFileName);
        CreateDirectoryW(folder,0);
        wsprintfW(to,L"%s\\proba.tmp",folder);
        HANDLE out=CreateFileW(to,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
        DWORD put=0;
        const bool takes=out!=INVALID_HANDLE_VALUE && WriteFile(out,L"SensusCarPlay",26,&put,0) && put==26 && FlushFileBuffers(out);
        if(out!=INVALID_HANDLE_VALUE) { CloseHandle(out); DeleteFileW(to); }
        ihu_log(L"[stick] %s: %s",entry.cFileName,takes ? L"takes files" : L"takes none");
        if(!takes) folder[0]=0;
    } while(!folder[0] && FindNextFileW(h,&entry));
    FindClose(h);
    if(!folder[0]) return 2;
    wchar_t mark[24]; stampOf(mark);
    static const struct { const wchar_t *name; bool dated; } files[]={
        {L"odbiornik.txt",true},{L"odbiornik-1.txt",true},{L"odbiornik-2.txt",true},{L"odbiornik-3.txt",true},
        {L"view.log",true},{L"view_prev.log",true},
        {L"bluetooth.txt",true},{L"bluetooth_prev.txt",true},
        {L"aoaprobe.txt",true},{L"aoaprobe_prev.txt",true},
        {L"names.txt",false}};
    unsigned good=0;
    for(auto &f:files) {
        wchar_t outName[80];
        wsprintfW(from,L"%sdata\\%s",base,f.name);
        if(f.dated) datedName(mark,f.name,outName); else { unsigned i=0; for(;f.name[i];i++) outName[i]=f.name[i]; outName[i]=0; }
        wsprintfW(to,L"%s\\%s",folder,outName);
        if(copy(from,to)) { ++good; ihu_log(L"[stick] saved %s",outName); }
        else {
            WIN32_FIND_DATAW fd;
            HANDLE hh=FindFirstFileW(from,&fd);
            const bool there=hh!=INVALID_HANDLE_VALUE && !(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY);
            const DWORD size=there ? fd.nFileSizeLow : 0;
            if(hh!=INVALID_HANDLE_VALUE) FindClose(hh);
            ihu_log(L"[stick] not saved %s (%s)",f.name,!there ? L"missing" : size ? L"copy failed" : L"empty");
        }
    }
    ihu_log(L"[stick] report: %u of %u files saved to %s",good,(unsigned)(sizeof files/sizeof files[0]),folder);
    return good ? 1 : 3;
}
}

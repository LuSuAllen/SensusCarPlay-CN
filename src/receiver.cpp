// SensusCarPlayReceiver.exe. No Qt. An own CarPlay receiver next to the radio's: the
// session with the phone, the map on the driver display, and a report of how far it came. Changes
// no files or settings of the radio; its rules in the firewall end with it.
// Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI), GPL-3.0-or-later.
#include <ihu/ihu.h>
static unsigned begun;
// Every line of the report with its time in ms
#define ihu_log(text,...) ihu_log(L"%u " text,GetTickCount()-begun,##__VA_ARGS__)
#include "session.h"
#include "chip.h"
#include "wall.h"
#include "finder.h"
#include "decoder.h"
#include "dim.h"
#include "export.h"
#include "programs.h"
#include "quiet.h"
#include "places.h"
#include "call.h"
using namespace check;
static Status status;
static wchar_t base[260];
extern "C" int cr_random(void *out,unsigned n) {
    static BOOL (*make)(DWORD,BYTE*);
    if(!make) { HANDLE core=LoadLibraryW(L"coredll.dll"); if(core) *(void**)&make=GetProcAddressW(core,L"CeGenRandom"); }
    return make && make(n,(BYTE*)out);
}
namespace pairing {
static void name(wchar_t *to,const char *s) { unsigned i=0; for(;s[i] && i<31;i++) to[i]=(wchar_t)s[i]; to[i]=0; }
bool load(const char *file,void *to,unsigned n) { wchar_t w[32]; name(w,file); return check::readFile(base,w,to,n); }
void save(const char *file,const void *from,unsigned n) { wchar_t w[32]; name(w,file); check::writeFile(base,w,from,n); }
unsigned certificate(const u8 *&at) { return chip::certificate(at); }
unsigned sign(const u8 digest[20],u8 *to,unsigned room) { return chip::sign(digest,to,room); }
}
// The radio gives a thread its stack page by page, and only in order.
__attribute__((noinline)) static void touchStack(int pages) {
    char page[3800];
    page[0]=page[3799]=(char)pages;
    __asm__ volatile("" : : "r"(page) : "memory");
    if(pages>1) touchStack(pages-1);
    __asm__ volatile("" : : "r"(page) : "memory");
}
// The same sums as at home? An example of RFC 8032, both ways.
static bool selfTest() {
    static const u8 seed[32]={0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb},
        pk[32]={0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c},
        first[4]={0x92,0xa0,0x09,0xa9},text=0x72;
    static cr_srp srp;
    u8 own[32],sig[64];
    const unsigned t=GetTickCount();
    const cr_part m={&text,1};
    cr_ed_public(own,seed); cr_ed_sign(sig,&m,1,seed,own);
    const unsigned signedAt=GetTickCount();
    const bool good=!memcmp(own,pk,32) && !memcmp(sig,first,4) && cr_ed_verify(sig,&m,1,pk);
    const bool started=cr_srp_start(&srp,"Pair-Setup","3939");
    ihu_log(L"[receiver] sums %u, signature %u ms, pairing key %u, all %u ms",good,signedAt-t,started,GetTickCount()-t);
    return good && started;
}
// ---- the map's way into the decoder
static volatile unsigned over;
static bool mapOver() { return over; }
static bool mapPaused() { return false; }
static const u8 *mapPeek(unsigned &n,unsigned &w,unsigned &h,bool) {
    const u8 *p=session::flow.peek(n);
    if(!p) return 0;
    if(projection::inspect(p,n).mask&projection::NalSps) { const auto s=projection::pictureSize(p,n); w=(unsigned)s.w; h=(unsigned)s.h; }
    return p;
}
static void mapPop() { session::flow.pop(); }
static void mapWant() { session::wantMap=1; }
static unsigned openWall() {
    unsigned e=wall::open();
    if(e) return e;
    auto add=[&](const wall::Guid &layer,unsigned protocol,bool local,unsigned first,unsigned count,bool allow) { const unsigned now=wall::rule(layer,protocol,local,first,count,allow); if(!e) e=now; };
    const unsigned first=session::port[0];
    const wall::Guid &in=sock::four ? wall::In4 : wall::In6,&out=sock::four ? wall::Out4 : wall::Out6;
    add(in,6,true,first,session::Clock,true);
    add(in,17,true,first+session::Clock,session::Doors-session::Clock,true);
    add(out,17,true,first+session::Clock,session::Doors-session::Clock,true);
    add(out,6,true,finder::FirstPort,finder::Ports,true);
    if(sock::four) { add(in,17,true,call::Port,1,true); add(out,17,true,call::Port,1,true); add(out,1,true,8,1,true); }        // the last: echoes
    wall::lets=!e;
    if(!wall::lets) return e;                             // or we would only shut ourselves out
    add(wall::In6,6,true,7000,1,false);
    add(wall::In4,6,true,7000,1,false);
    return e;
}
extern "C" int ihu_main(void) {
    static wchar_t file[320];
    touchStack(10);
    int n=(int)GetModuleFileNameW(0,base,260);
    for(int level=0;level<2;level++) { if(level) n--; while(n>0 && base[n-1]!=L'\\') n--; }
    base[n]=0;
    SetLastError(0);
    CreateMutexW(0,FALSE,L"SensusCarPlayReceiverRun");
    if(GetLastError()==183) return 1;
    path(file,base,L"odbiornik.txt");
    wchar_t prev[320];
    path(prev,base,L"odbiornik_prev.txt");
    DeleteFileW(prev);
    stick::copy(file,prev);                               // keep the report of the run before
    DeleteFileW(file);
    ihu_log_to_file(file);
    begun=GetTickCount();
    ihu_log(L"[receiver] SensusCarPlay 0.14.3");
    status.magic=Magic; status.run=begun; status.step=StepStart;
    if(!shared::open()) status.problem=5;
    else { shared::clear(); shared::area->stop=shared::area->wantMain=shared::area->calls=0; shared::area->status=status; sock::four=shared::area->air.on!=0; }
    if(sock::four) ihu_log(L"[receiver] without a cable");
    if(status.problem) ;
    else if(!sock::start()) status.problem=1;
    else if(!pairing::begin() || !selfTest()) status.problem=2;
    else if(!session::openDoors()) status.problem=3;
    plane::begin(base);
    HANDLE thread[4]={};
    if(!status.problem) {
        const u8 *at=0;
        pairing::certificate(at);
        const unsigned e=openWall();
        status.wall=e ? e : 1;
        session::begin(status);
        hw::source={mapOver,mapPaused,mapPeek,mapPop,mapWant};
        finder::status=&status; finder::door=session::port[session::Control];
        DWORD (*const work[4])(void*)={finder::run,hw::run,dim::run,quiet::run};
        if(sock::four) {
            // The phone hears of us over Bluetooth, from the other program.
            auto &a=shared::area->air;
            a.port=session::port[session::Control];
            memcpy(a.id,pairing::me.id,sizeof a.id); memcpy(a.mac,session::macText,sizeof a.mac); memcpy(a.number,pairing::me.mac,6);
            __atomic_store_n(&a.known,1u,__ATOMIC_RELEASE);
        }
        // On the cable the phone is looked for in Bonjour, without it among the guests of the hotspot.
        for(int i=0;i<4;i++) if(!(thread[i]=CreateThread(0,0,!i && sock::four ? call::run : work[i],0,0,0))) ihu_log(L"[receiver] no thread %d, error %u",i,GetLastError());
        while(!shared::area->stop) {
            // A finger must not wait.
            session::step(status.now ? 10 : 100);
            const unsigned t=GetTickCount();
            finder::joined=session::lines[0].line!=sock::None || session::lines[1].line!=sock::None || session::lines[2].line!=sock::None;
            if(sock::four) { const unsigned far=shared::area->blue.step; status.shown=far>=2; status.phone=far>=3; status.asked=status.joined ? 200 : 0; }
            quiet::wanted=finder::joined || status.now;
            if(session::screen[1].line!=sock::None) dim::lastAt.put(session::heard);
            status.step=status.now ? StepLive : status.joined ? StepJoined : status.phone ? StepPhone : StepWait;
            status.ms=t-begun;
            status.decoded=hw::motion.decoded.get(); status.decoder=hw::ended.get(); status.drawn=dim::drawn; status.display=dim::code;
            shared::area->status=status;
        }
        ihu_log(L"[receiver] stopped by the app");
        finder::stop=call::stop=over=1; quiet::over=1;
        session::finish();
        if(!dim::finished) dim::finished=1;
        // The display first: it is wiped before anything else goes.
        for(int i=3;i>=0;i--) if(thread[i]) { if(WaitForSingleObject(thread[i],8000)) ihu_log(L"[receiver] thread %d does not end",i); CloseHandle(thread[i]); }
        wall::close();
    }
    ihu_log(L"[receiver] end: problem %u, wall %x, shown %x, phone %u, asked %u, joined %u, paired %u, verified %u, chip %x",
            status.problem,status.wall,status.shown,status.phone,status.asked,status.joined,status.paired,status.verified,status.chip);
    ihu_log(L"[receiver] sessions %u, second screen %u, live %u, events %u, main %u (%u x %u), map %u (%u x %u), broken %u, sound %u",
            status.session,status.offers,status.live,status.events,status.main,status.mainWidth,status.mainHeight,status.map,status.mapWidth,status.mapHeight,status.broken,status.audio);
    ihu_log(L"[receiver] map: decoded %u, decoder %x, drawn %u, display %u, dropped %u",status.decoded,status.decoder,status.drawn,status.display,session::flow.dropped);
    status.exported=stick::run(base);
    if(status.exported==1 && shared::area && status.drawn && !dim::own) {
        status.saving=1; shared::area->status=status;
        programs::save(stick::folder,[]{ status.ms=GetTickCount()-begun; shared::area->status=status; });
        status.saving=0;
        stick::run(base);
    }
    status.step=StepDone;
    if(shared::area) shared::area->status=status;
    return 0;
}

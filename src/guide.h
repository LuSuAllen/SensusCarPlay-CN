#pragma once
// The car's own source for spoken directions, as its own CarPlay asks for it (upstream guide.c).
//
// The car plays a spoken direction on a channel of its own, with a volume of its own. A program
// gets that channel from the car's HMI manager: "information source 21 (guidance), for the
// CarPlay application", asked with IPILib.dll; the answer comes as an event. The samples then go
// to the wave device "RG Output". All of it as the radio's own CarPlay does it on these units.
//
// IPILib needs an end of its own in the program: an IPI_ExternalInterface, an event handler hung
// on it, and a thread for each. Every function is looked for where it lies in the IPILib of an
// IHU 3.2; anything else is left alone (an IHU 3.0 has another). The setting is on by default in
// this test version; a mark is kept while it starts (data\guide.try), so a run that ended there
// is not followed by another try until the setting is chosen anew. Whatever does not work, the
// prompt stays on the old path (lent.h, the assistant channel).
#include "lent.h"
namespace guide {
enum : unsigned { AppCarPlay=0x23, KindGuidance=21, RefusedFor=30000 };
typedef void *(*instance_fn)();
typedef void *(*ctor_int_fn)(void*,int);
typedef void *(*ctor_ints_fn)(void*,int,int);
typedef void (*method_fn)(void*);
typedef void (*attach_fn)(void*,void*);
typedef int (*query_fn)(void*);
typedef int (*with_mute_fn)(long,unsigned char,unsigned short,unsigned short,unsigned char);
typedef int (*status_fn)(long,unsigned char,unsigned short,unsigned short);
#ifdef TEST
static bool enabled=false;
static int status() { return 0; }
static bool ready() { return false; }
static bool starting() { return false; }
static bool ask() { return false; }
static int reply() { return 0; }
static void refused() {}
static void give_back() {}
static void check() {}
static void dare() {}
static bool held() { return false; }
static void start() {}
static void settle(unsigned) {}
static bool cooling() { return false; }
static void again() {}
#else
static bool enabled;                                   // the setting in the engineering page, on by default
static unsigned int iface[256], dispatcher[256], receiver[16], receiver_calls[128];   // the library's objects, in memory of ours: never given back
static method_fn loop, event_loop, quit, stop;
static ctor_int_fn event_ctor;
static instance_fn owner;
static query_fn connected;
static void *nav;
static with_mute_fn with_mute;
static status_fn status_fn_p;
static HANDLE rx, dispatch, made;
static int state, reply_, hold;                       // state 0: not begun, 1: starting, 2: ready, 3: it does not work, 4: closed. reply 1: permitted, 2: denied
static int held_;                                      // the source is asked for or ours
static bool built;                                     // our IPI_ExternalInterface was constructed already
static volatile int dispatching;                       // the event handler loop is running
static volatile int receiving;                         // the answer thread is running
static bool receiverMade;                              // the HMI reply object was constructed already
static unsigned refused_at;

static void marker(wchar_t *w) { wsprintfW(w, L"%sdata\\guide.try", g_base); }
static void mark(int on) {
    wchar_t w[320];
    marker(w);
    if(!on) { DeleteFileW(w); return; }
    HANDLE f=CreateFileW(w,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f!=INVALID_HANDLE_VALUE) CloseHandle(f);
}
static void check() {                                  // at the start
    wchar_t w[320];
    marker(w);
    if(!ihu_file_exists(w)) return;
    hold=1;
    ihu_log(L"[guide] the last run ended while the car's source for directions was starting: it is left alone until the setting is chosen anew");
}
static void dare() { if(hold) { mark(0); hold=0; } }
static int status() { return hold ? 4 : __atomic_load_n(&state,__ATOMIC_ACQUIRE); }

template<class F> static void take(F &f,HANDLE dll,const wchar_t *name) {
    void *p=dll ? (void*)GetProcAddressW(dll,name) : 0;
    if(!p) ihu_log(L"[guide] missing %s",name);
    memcpy(&f,&p,sizeof p);
}
static HANDLE thread(const wchar_t *name,DWORD (*fn)(void*),DWORD stack,int priority) {
    HANDLE h=CreateThread(0,stack,fn,0,0,0);
    if(!h) { ihu_log(L"[guide] no thread for %s, error %u",name,GetLastError()); return 0; }
    static BOOL (*setPriority)(HANDLE,int);
    static bool looked;
    if(!looked) { looked=true; take(setPriority,LoadLibraryW(L"coredll.dll"),L"CeSetThreadPriority"); }
    if(setPriority) setPriority(h,priority);
    return h;
}

// The car's answer, on the library's thread: an event with the state at +28 (0: permitted) and
// the kind of source at +36.
static void on_sound_out(void *self,const unsigned char *event) {
    (void)self;
    unsigned stat=event[28],kind=(unsigned)event[36]|(unsigned)event[37]<<8;
    ihu_log(L"[guide] the car: source %u is %s (%u)",kind,stat ? L"refused" : L"ours",stat);
    if(kind==KindGuidance) __atomic_store_n(&reply_,stat ? 2 : 1,__ATOMIC_RELEASE);
}

static DWORD events(void *unused) {                   // the event handler is made on the thread that it runs on
    (void)unused;
    event_ctor(dispatcher,0);
    if(dispatcher[116]) { __atomic_store_n(&state,3,__ATOMIC_RELEASE); SetEvent(made); return 0; }
    __atomic_store_n(&dispatching,1,__ATOMIC_RELEASE);
    SetEvent(made);
    event_loop(dispatcher);
    __atomic_store_n(&dispatching,0,__ATOMIC_RELEASE);
    if(__atomic_load_n(&state,__ATOMIC_ACQUIRE)!=4) __atomic_store_n(&state,3,__ATOMIC_RELEASE);
    return 0;
}
static DWORD receive(void *unused) {
    (void)unused;
    loop(iface);
    __atomic_store_n(&receiving,0,__ATOMIC_RELEASE);
    if(__atomic_load_n(&state,__ATOMIC_ACQUIRE)!=4) __atomic_store_n(&state,3,__ATOMIC_RELEASE);
    return 0;
}

static int begin() {
    HANDLE ipi=LoadLibraryW(L"\\Windows\\IPILib.dll"), ne=LoadLibraryW(L"\\Windows\\NEventBaseLib.dll");
    if(!ipi || !ne) { ihu_log(L"[guide] the car's library for it is not there"); return 0; }
    take(owner,ipi,L"?GetInstance@IPI_ExternalInterface@@KAPAV1@XZ");
    ctor_ints_fn ctor;
    take(ctor,ipi,L"??0IPI_ExternalInterface@@QAA@HH@Z");
    method_fn init, receiver_ctor;
    take(init,ipi,L"?Initialize@IPI_ExternalInterface@@UAAXXZ");
    take(receiver_ctor,ipi,L"??0IPI_HMIReplyEventReceiver@@QAA@XZ");
    attach_fn attach;
    take(attach,ipi,L"?NotifyEventHandler@IPI_ExternalInterface@@UAAXPAVNEventHandler@@@Z");
    take(loop,ipi,L"?MsgWaitLoop@IPI_ExternalInterface@@MAAXXZ");
    take(quit,ipi,L"?QuitWait@IPI_ExternalInterface@@UAAXXZ");
    instance_fn nav_instance;
    take(nav_instance,ipi,L"?GetInstance@IPI_Navi@@CAPAV1@XZ");
    query_fn connect;
    take(connect,ipi,L"?ConnectProc@IPI_Core@@MAA?AW4IPI_RESULT@@XZ");
    take(connected,ipi,L"?IsConnected@IPI_Core@@MAAHXZ");
    take(with_mute,ipi,L"?GetSoundOutStatusWithMute@IPI_HMIManager@@SA?AW4IPI_RESULT@@JEGGE@Z");
    take(status_fn_p,ipi,L"?GetSoundOutStatus@IPI_HMIManager@@SA?AW4IPI_RESULT@@JEGG@Z");
    void **receiver_now;
    take(receiver_now,ipi,L"?receiver@IPI_HMIReplyEvent@@0PAVIPI_HMIReplyEventReceiver@@A");
    take(event_ctor,ne,L"??0NEventHandler@@QAA@H@Z");
    take(event_loop,ne,L"?EventWaitLoop@NEventHandler@@QAAXXZ");
    take(stop,ne,L"?Stop@NEventHandler@@QAAXXZ");
    size_t o=(size_t)owner;
    if(!owner || !ctor || !init || !attach || !loop || !quit || !nav_instance || !connect || !connected || !with_mute || !status_fn_p || !receiver_ctor || !receiver_now || !event_ctor || !event_loop || !stop ||
       (size_t)ctor-o!=0x32FE8 || (size_t)init-o!=0x31678 || (size_t)attach-o!=0x316FC || (size_t)loop-o!=0x31AB4 || (size_t)quit-o!=0x31A10 || (size_t)nav_instance-o!=0x62958 ||
       (size_t)connect-o!=0x327F4 || (size_t)connected-o!=0x32854 || (size_t)event_loop-(size_t)event_ctor!=0xED4 || (size_t)event_ctor-(size_t)stop!=0x3B4) {
        ihu_log(L"[guide] the car's library is another than the one that was read (an IHU 3.2's): nothing of it is touched");
        return 0;
    }
    if(owner() && !(built && owner()==(void*)iface)) { ihu_log(L"[guide] the program has an end in the car's library already: it is not replaced"); return 0; }
    if(*receiver_now) { ihu_log(L"[guide] somebody in the program hears the HMI manager's answers already: left alone"); return 0; }
    mark(1);                                             // from here on memory of ours is the library's
    if(!built) {
        made=CreateEventW(0,1,0,0);
        dispatch=made ? thread(L"guide events",events,65536,251) : 0;
        if(!dispatch || WaitForSingleObject(made,5000)!=0 || __atomic_load_n(&state,__ATOMIC_ACQUIRE)==3) {
            ihu_log(L"[guide] the event handler does not start");
            if(dispatch && __atomic_load_n(&state,__ATOMIC_ACQUIRE)==3) { CloseHandle(dispatch); dispatch=0; }
            if(!dispatch && made) { CloseHandle(made); made=0; }
            return 0;
        }
        ctor(iface,8192,8192); attach(iface,dispatcher); init(iface);
        built=true;
    }
    if(!__atomic_load_n(&dispatching,__ATOMIC_ACQUIRE)) { ihu_log(L"[guide] the event handler has ended: it is not restarted"); return 0; }
    if(owner()!=(void*)iface || !iface[33] || iface[32]!=8192) { ihu_log(L"[guide] the end in the car's library is not as it was read: %x %x",iface[32],iface[33]); return 0; }
    if(!(nav=nav_instance())) { ihu_log(L"[guide] no way to the car's programs"); return 0; }
    int r=connect(nav),is=connected(nav);
    ihu_log(L"[guide] connected to the car's programs: %d, %d",r,is);
    if(is!=1) return 0;
    if(!__atomic_load_n(&receiving,__ATOMIC_ACQUIRE)) {
        __atomic_store_n(&receiving,1,__ATOMIC_RELEASE);
        if(!(rx=thread(L"guide answers",receive,65536,251))) { __atomic_store_n(&receiving,0,__ATOMIC_RELEASE); return 0; }
    }
    if(!receiverMade) {
        receiver_ctor(receiver);
        memcpy(receiver_calls,(void*)(size_t)receiver[0],sizeof receiver_calls);
        receiver_calls[2]=(unsigned int)(size_t)on_sound_out;      // its third call: the state of a sound source
        receiver[0]=(unsigned int)(size_t)receiver_calls;
        receiverMade=true;
    }
    if(*receiver_now!=(void*)receiver) { ihu_log(L"[guide] the HMI manager's answers do not come to us"); return 0; }
    return 1;
}

static DWORD starting(void *unused) {
    (void)unused;
    int ok=begin();
    mark(0);
    if(__atomic_load_n(&state,__ATOMIC_ACQUIRE)==1) __atomic_store_n(&state,ok ? 2 : 3,__ATOMIC_RELEASE);
    ihu_log(L"[guide] the car's own source for directions %s",__atomic_load_n(&state,__ATOMIC_ACQUIRE)==2 ? L"can be asked for" : L"is not used: prompts stay on the old channel");
    return 0;
}

static void start() {                                  // once, and only if the setting asks for it
    int none=0;
    if(!enabled || hold) return;
    if(!__atomic_compare_exchange_n(&state,&none,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) return;
    if(!thread(L"guide start",starting,65536,251)) __atomic_store_n(&state,3,__ATOMIC_RELEASE);
}
static bool starting() { return __atomic_load_n(&state,__ATOMIC_ACQUIRE)==1; }
static void settle(unsigned ms) { for(unsigned i=0;i<ms/25 && starting();i++) Sleep(25); }
static bool ready() {
    if(!enabled) return false;
    if(__atomic_load_n(&state,__ATOMIC_ACQUIRE)!=2) return false;
    return owner==(void*)0 || (owner()==(void*)iface && nav && connected && connected(nav)==1);
}
static bool cooling() { return refused_at && (int)(GetTickCount()-refused_at)<RefusedFor; }

// 1: asked, the answer comes to reply(). After a refusal (a call has the sound, say) it is not
// asked again for half a minute: asking, being refused and giving back several times a second
// left a car without the sound of a call, as the other program found.
static bool ask() {
    if(!ready()) return false;
    if(cooling()) return false;
    refused_at=0;
    __atomic_store_n(&reply_,0,__ATOMIC_RELEASE);
    int r=with_mute((long)AppCarPlay,1,0,KindGuidance,0);
    ihu_log(L"[guide] asked the car for its source for directions: %d (0 is good)",r);
    held_=r==0;
    return held_;
}
static int reply() { return __atomic_load_n(&reply_,__ATOMIC_ACQUIRE); }
static void refused() { refused_at=GetTickCount()|1; }
static void give_back() {
    if(!held_) return;
    held_=0;
    ihu_log(L"[guide] the source for directions is given back: %d",status_fn_p((long)AppCarPlay,0,0,KindGuidance));
}
static bool held() { return held_!=0; }
static void again() { if(!enabled || hold) return; if(__atomic_load_n(&state,__ATOMIC_ACQUIRE)!=2) __atomic_store_n(&state,0,__ATOMIC_RELEASE); }
#endif
}

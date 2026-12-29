#pragma once
// What the car says about itself: doors, boot, windows, roof, tyres and the trip computer, read from
// QtVictoriaIF.dll (QVICIFCarSignal) that every app on the unit may use. The API names, the structure
// layout and the idea of a "normal" sample for the door/window/tyre codes are taken from car.c of Lysview
// (GPL-3.0); this file is written anew. There is no odometer and no oil level in what the car offers.
namespace car {
// units: fuel, speed, distance; values: average fuel, average speed, fuel now, distance to empty
typedef struct { int light; char night; unsigned char tyre[4]; int unit[3], value[4]; } Info;
// part[0..4]: four doors and the boot; part[5..9]: four windows and the roof
typedef struct { unsigned char part[10], climate[2], air, spare; } More;
enum { Parts = 14 };
static_assert(sizeof(Info) == 0x28 && __builtin_offsetof(Info, unit) == 0xC && sizeof(More) == 0xE, "car signal layout");
static struct {
    bool tried, has;
    void *(*instance)(void);
    void (*init)(void *);
    void *(*get)(void *, void *);
    void *(*getMore)(void *, void *);
    Info info;
    More more;
    unsigned char normal[Parts];
    bool known;                         // a sample when everything was shut and right is kept on disk
    bool any;                           // a door, window, roof or tyre says something other than zero
    int openMask, tyreMask;             // those that differ from the normal sample
    unsigned readAt;
} s;

static wchar_t *file()
{
    static wchar_t path[320];
    wsprintfW(path, L"%scar-normal", g_base);
    return path;
}

static void begin()
{
    if (s.tried) return;
    s.tried = true;
    HANDLE lib = LoadLibraryW(L"QtVictoriaIF.dll");
    if (lib) {
        s.init = (void (*)(void *))GetProcAddressW(lib, L"?Initialize@QVICIFCarSignal@@QAAXXZ");
        s.instance = (void *(*)(void))GetProcAddressW(lib, L"?GetInstance@QVICIFCarSignal@@SAPAV1@XZ");
        s.get = (void *(*)(void *, void *))GetProcAddressW(lib, L"?GetInfo@QVICIFCarSignal@@QBA?AUQVICIF_CarSignal_Info@@XZ");
        s.getMore = (void *(*)(void *, void *))GetProcAddressW(lib, L"?GetInfoExtension@QVICIFCarSignal@@QBA?AUQVICIF_CarSignal_Info_Extension@@XZ");
        if (s.instance && s.init && s.instance()) s.init(s.instance());
        s.has = s.instance && s.get && s.getMore;
    }
    HANDLE f = CreateFileW(file(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD got = 0;
        s.known = ReadFile(f, s.normal, Parts, &got, 0) && got == Parts;
        CloseHandle(f);
    }
    ihu_log(L"[car] car signals: %s, %s", s.has ? L"read" : L"not available", s.known ? L"normal state kept" : L"no normal state yet");
}

// Once a second. True when the car was read now.
static bool beat()
{
    const unsigned t = GetTickCount();
    if (s.tried && t - s.readAt < 1000) return false;
    s.readAt = t | 1;
    if (!s.tried) begin();
    if (!s.has) return false;
    memset(&s.info, 0, sizeof s.info); memset(&s.more, 0, sizeof s.more);
    s.get(s.instance(), &s.info);
    s.getMore(s.instance(), &s.more);
    unsigned char now[Parts];
    memcpy(now, s.more.part, 10); memcpy(now + 10, s.info.tyre, 4);
    s.any = false;
    for (int k = 0; k < Parts; k++) if (now[k]) s.any = true;
    s.openMask = s.tyreMask = 0;
    if (s.known) {
        for (int k = 0; k < 10; k++) if (now[k] != s.normal[k]) s.openMask |= 1 << k;
        for (int k = 0; k < 4; k++) if (now[10 + k] != s.normal[10 + k]) s.tyreMask |= 1 << k;
    }
    return true;
}

// Everything is shut and right at this moment: keep it as the sample to compare with.
static bool record()
{
    unsigned char now[Parts];
    memcpy(now, s.more.part, 10); memcpy(now + 10, s.info.tyre, 4);
    HANDLE f = CreateFileW(file(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD put = 0;
    const bool ok = WriteFile(f, now, Parts, &put, 0) && put == Parts;
    FlushFileBuffers(f); CloseHandle(f);
    if (ok) { memcpy(s.normal, now, Parts); s.known = true; }
    return ok;
}
}

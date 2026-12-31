#pragma once
/* CarLife over USB (AOA) protocol core: framing, protobuf helpers, CarLife 4.1
 * encryption handshake (RSA-2048 + AES-128/256-ECB) and the CarLife 3.0 plaintext
 * handshake, plus touch/key/heartbeat packet builders and media decryption.
 *
 * The wire format and handshake order follow the verified research in
 * tools/carlife_probe/probe_carlife_usb.py (fython/wheelplay's CARLIFE_USB.md and
 * the probe self-test). It is plain C++ without STL so it builds both with the
 * WinCE toolchain in build.py and with clang++ for tests/carlife.cpp.
 * Needs BearSSL (AES, MD5, RSA i32) and the platform's cr_random().
 * Not part of CarPlay; used by the AOA probe (aoaprobe.h). */
#include "../third_party/bearssl/inc/bearssl_hash.h"
#include "../third_party/bearssl/inc/bearssl_block.h"
#include "../third_party/bearssl/inc/bearssl_rsa.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include "carlife_key.inc"

extern "C" int cr_random(void *out,unsigned n);   /* 0: there is none. Given by the platform */
extern "C" void *cl_alloc(unsigned n);            /* zeroed; given by the platform */
extern "C" void cl_free(void *p);

namespace carlife {

typedef unsigned char u8;
typedef unsigned u32;

/* ports (logical) and their outer channel numbers 1..7 */
enum {
    PORT_CMD = 7240, PORT_VIDEO = 8240, PORT_MEDIA = 9240, PORT_TTS = 9241,
    PORT_TTS2 = 9242, PORT_INPUT = 9340, PORT_OTHER = 9440
};

/* message types (shared numbering of the 4.1 Xiaomi handshake and the 3.0 one) */
enum {
    MSG_VERSION_REQ = 0x18001, MSG_VERSION_ACK = 0x10002, MSG_HU_STATS = 0x18027,
    MSG_MD_INFO = 0x10004, MSG_HU_INFO = 0x18003,
    MSG_CHALLENGE = 0x18048, MSG_PROOF = 0x10049, MSG_PROOF_ACK = 0x1804A,
    MSG_PHONE_ADMIT = 0x1004B, MSG_PHONE_ADMIT_ACK = 0x1804C,
    MSG_FEATURE_REQ = 0x10051, MSG_FEATURES = 0x18052,
    MSG_RSA_REQ = 0x1006A, MSG_RSA_REPLY = 0x1806B,
    MSG_AES_SEED = 0x1006C, MSG_AES_SEED_ACK = 0x1806D, MSG_ENCRYPT_READY = 0x1006E,
    MSG_FOREGROUND = 0x1001B, MSG_FG_ACK = 0x18025,
    MSG_VIDEO_REQ = 0x18007, MSG_ENCODER_CONFIRM = 0x10008, MSG_VIDEO_START = 0x18009,
    MSG_HEARTBEAT = 0x20002, MSG_VIDEO_DATA_TYPE = 0x20001,
    MSG_TOUCH_DOWN = 0x68002, MSG_TOUCH_UP = 0x68003, MSG_TOUCH_MOVE = 0x68004,
    MSG_TOUCH_GENERIC = 0x68001, MSG_HARDKEY = 0x68008,
    MSG_MEDIA_INIT = 0x30001, MSG_MEDIA_STOP = 0x30002, MSG_MEDIA_PAUSE = 0x30003,
    MSG_MEDIA_RESUME = 0x30004, MSG_MEDIA_DATA = 0x30006,
    MSG_TTS_INIT = 0x40001, MSG_TTS_STOP = 0x40002, MSG_TTS_DATA = 0x40003,
    LEGACY_VIDEO_REQ = 65551, LEGACY_ENCODER_CONFIRM = 65544, LEGACY_AUTH_RESULT = 65611,
    LEGACY_FEATURE_REQ = 65617, LEGACY_ENCRYPTION_REQUIRED = 65642
};

enum { Mode30 = 30, Mode41 = 41 };

/* ---------------------------------------------------------------- buffers */
struct Out {
    u8 *p; u32 n, cap; bool bad;
    Out(u8 *buf, u32 c) : p(buf), n(0), cap(c), bad(false) {}
    void raw(const void *d, u32 len) {
        if (bad || len > cap - n) { bad = true; return; }
        if (len) memcpy(p + n, d, len);
        n += len;
    }
    void byte(u8 v) { if (bad || n >= cap) { bad = true; return; } p[n++] = v; }
};

inline void varint(Out &o, unsigned long long v) {
    for (;;) {
        u8 b = (u8)(v & 0x7F);
        v >>= 7;
        if (v) o.byte((u8)(b | 0x80)); else { o.byte(b); return; }
    }
}
inline void pNum(Out &o, unsigned field, unsigned long long v) {
    varint(o, ((unsigned long long)field) << 3); varint(o, v);
}
inline void pBytes(Out &o, unsigned field, const void *data, u32 len) {
    varint(o, (((unsigned long long)field) << 3) | 2); varint(o, len); o.raw(data, len);
}
inline void pStr(Out &o, unsigned field, const char *s) {
    pBytes(o, field, s, (u32)strlen(s));
}

/* ---------------------------------------------------------------- parsing */
inline bool readVarint(const u8 *p, u32 n, u32 &pos, unsigned long long &out) {
    unsigned long long r = 0; unsigned shift = 0;
    while (shift < 64) {
        if (pos >= n) return false;
        u8 b = p[pos++];
        r |= ((unsigned long long)(b & 0x7F)) << shift;
        if (!(b & 0x80)) { out = r; return true; }
        shift += 7;
    }
    return false;
}
inline bool nextField(const u8 *p, u32 n, u32 &pos, unsigned &id, unsigned &wire,
                      unsigned long long &num, const u8 *&data, u32 &len) {
    unsigned long long tag;
    if (!readVarint(p, n, pos, tag)) return false;
    id = (unsigned)(tag >> 3); wire = (unsigned)(tag & 7);
    if (id == 0) return false;
    num = 0; data = 0; len = 0;
    if (wire == 0) return readVarint(p, n, pos, num);
    if (wire == 2) {
        unsigned long long ln;
        if (!readVarint(p, n, pos, ln) || ln > n - pos) return false;
        data = p + pos; len = (u32)ln; pos += (u32)ln; return true;
    }
    if (wire == 1) { if (n - pos < 8) return false; pos += 8; return true; }
    if (wire == 5) { if (n - pos < 4) return false; pos += 4; return true; }
    return false;
}
inline bool firstNum(const u8 *p, u32 n, unsigned field, unsigned long long &out) {
    u32 pos = 0; unsigned id, wire; unsigned long long num; const u8 *data; u32 len;
    while (pos < n) {
        if (!nextField(p, n, pos, id, wire, num, data, len)) return false;
        if (id == field && wire == 0) { out = num; return true; }
    }
    return false;
}
inline long long firstInt(const u8 *p, u32 n, unsigned field, long long def) {
    unsigned long long v;
    if (!firstNum(p, n, field, v)) return def;
    return (long long)v;
}
inline bool firstBytes(const u8 *p, u32 n, unsigned field, const u8 *&data, u32 &len) {
    u32 pos = 0; unsigned id, wire; unsigned long long num; const u8 *d; u32 l;
    while (pos < n) {
        if (!nextField(p, n, pos, id, wire, num, d, l)) return false;
        if (id == field && wire == 2) { data = d; len = l; return true; }
    }
    return false;
}
inline bool firstStr(const u8 *p, u32 n, unsigned field, char *out, u32 cap, const char *def) {
    const u8 *d; u32 l;
    u32 k = 0;
    if (out && cap) {
        if (firstBytes(p, n, field, d, l)) {
            while (l && (d[0] == ' ' || d[0] == '\t' || d[0] == '\r' || d[0] == '\n')) { d++; l--; }
            while (l && (d[l-1] == ' ' || d[l-1] == '\t' || d[l-1] == '\r' || d[l-1] == '\n')) l--;
            for (; k < l && k + 1 < cap; k++) out[k] = (char)d[k];
        } else if (def) {
            for (; def[k] && k + 1 < cap; k++) out[k] = def[k];
        }
        out[k] = 0;
    }
    return true;
}

/* ---------------------------------------------------------------- framing */
inline bool isCommandPort(unsigned port) {
    return port == PORT_CMD || port == PORT_INPUT || port == PORT_OTHER;
}
inline unsigned channelOf(unsigned port) {
    switch (port) {
    case PORT_CMD: return 1; case PORT_VIDEO: return 2; case PORT_MEDIA: return 3;
    case PORT_TTS: return 4; case PORT_TTS2: return 5; case PORT_INPUT: return 6;
    case PORT_OTHER: return 7; default: return 0;
    }
}
inline unsigned portOfChannel(unsigned ch) {
    static const unsigned ports[7] = { PORT_CMD, PORT_VIDEO, PORT_MEDIA, PORT_TTS, PORT_TTS2, PORT_INPUT, PORT_OTHER };
    return ch >= 1 && ch <= 7 ? ports[ch - 1] : 0;
}
inline void put32be(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
inline u32 get32be(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3]; }
inline void put16be(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
inline u32 get16be(const u8 *p) { return ((u32)p[0] << 8) | (u32)p[1]; }

/* outer header channel + inner length (8 bytes, written separately from inner) */
inline void packOuter(unsigned ch, u32 innerLen, u8 out[8]) { put32be(out, ch); put32be(out + 4, innerLen); }

inline u32 packInner(unsigned port, unsigned type, const u8 *body, u32 blen, u8 *out, u32 cap) {
    if (isCommandPort(port)) {
        if (blen > 65535 || cap < 8 + blen) return 0;
        put16be(out, blen); put16be(out + 2, 0); put32be(out + 4, type);
        if (blen) memcpy(out + 8, body, blen);
        return 8 + blen;
    }
    if (cap < 12 + blen) return 0;
    put32be(out, blen); put32be(out + 4, 0); put32be(out + 8, type);
    if (blen) memcpy(out + 12, body, blen);
    return 12 + blen;
}
inline bool unpackInner(unsigned port, const u8 *inner, u32 len, unsigned &type, u32 &seq,
                        const u8 *&body, u32 &blen, u32 &hdr) {
    if (isCommandPort(port)) {
        if (len < 8) return false;
        blen = get16be(inner); seq = get16be(inner + 2); type = get32be(inner + 4); hdr = 8;
        if (blen != len - 8) return false;
    } else {
        if (len < 12) return false;
        blen = get32be(inner); seq = get32be(inner + 4); type = get32be(inner + 8); hdr = 12;
        if (blen != len - 12) return false;
    }
    body = inner + hdr;
    return true;
}

/* RX reassembler: fragmented/coalesced outer frames, resync after corruption */
struct Assembler {
    static const u32 MAXBUF = 2u * 1024u * 1024u;
    typedef void (*FrameFn)(void *ctx, unsigned port, unsigned type, u32 seq, const u8 *body, u32 blen);
    u8 *buf; u32 cap, head, tail;
    unsigned resyncs, badFrames;
    bool overflows;
    Assembler() : buf(0), cap(0), head(0), tail(0), resyncs(0), badFrames(0), overflows(false) {}
    void release() { if (buf) { cl_free(buf); buf = 0; } cap = head = tail = 0; }
    void reset() { head = tail = 0; }
    bool have(u32 need) {
        if (need > cap) {
            u32 nc = cap ? cap : 16384;
            while (nc < need) nc *= 2;
            if (nc > MAXBUF) { overflows = true; head = tail = 0; return false; }
            u8 *nb = (u8 *)cl_alloc(nc);
            if (!nb) { overflows = true; head = tail = 0; return false; }
            if (buf && tail > head) memcpy(nb, buf + head, tail - head);
            cl_free(buf); buf = nb; cap = nc;
            tail -= head; head = 0;
        }
        return true;
    }
    void drop(u32 k) { head += k; if (head == tail) head = tail = 0; }
    bool plausible(u32 at) {
        if (tail - at < 8) return false;
        u32 ch = get32be(buf + at), ilen = get32be(buf + at + 4);
        return ch >= 1 && ch <= 7 && ilen >= 8 && ilen <= (MAXBUF - 32);
    }
    void feed(const u8 *data, u32 len, FrameFn fn, void *ctx) {
        if (!len) return;
        /* reclaim space */
        if (head > 0 && head == tail) head = tail = 0;
        if (head > 0 && (cap - tail < len || tail > cap / 2)) {
            memmove(buf, buf + head, tail - head); tail -= head; head = 0;
        }
        if (!have(tail + len)) return;
        if (cap - tail < len) {
            /* existing data too big to grow: reset */
            overflows = true; head = tail = 0;
            if (!have(len)) return;
        }
        memcpy(buf + tail, data, len); tail += len;
        unsigned streak = 0;
        for (;;) {
            if (tail - head < 8) break;
            if (!plausible(head)) {
                resyncs++;
                u32 lim = tail - head - 7; if (lim > 65536) lim = 65536;
                u32 next = 0;
                for (u32 k = 1; k < lim; k++) if (plausible(head + k)) { next = k; break; }
                if (!next) {
                    u32 keep = tail - head < 7 ? tail - head : 7;
                    memmove(buf, buf + tail - keep, keep); head = 0; tail = keep;
                    break;
                }
                drop(next);
                if (++streak > 64) { head = tail = 0; break; }
                continue;
            }
            u32 ch = get32be(buf + head), ilen = get32be(buf + head + 4);
            if (tail - head < 8 + ilen) break;
            u32 port = portOfChannel(ch), mtype = 0, seq = 0, blen = 0, hdr = 0;
            const u8 *body = 0;
            if (!unpackInner(port, buf + head + 8, ilen, mtype, seq, body, blen, hdr)) {
                badFrames++; drop(1); if (++streak > 64) { head = tail = 0; break; } continue;
            }
            streak = 0;
            fn(ctx, port, mtype, seq, body, blen);
            drop(8 + ilen);
        }
    }
};

/* ---------------------------------------------------------------- base64/hex */
inline int b64val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62; if (c == '/') return 63; return -1;
}
inline int b64decode(const char *in, u32 n, u8 *out, u32 cap) {
    u32 o = 0; int quad[4], q = 0, pad = 0;
    for (u32 i = 0; i < n; i++) {
        char c = in[i];
        if (c == '=' ) { quad[q++] = 0; pad++; }
        else { int v = b64val(c); if (v < 0) continue; quad[q++] = v; }
        if (q == 4) {
            u32 v = ((u32)quad[0] << 18) | ((u32)quad[1] << 12) | ((u32)quad[2] << 6) | (u32)quad[3];
            if (o >= cap) return -1;
            out[o++] = (u8)(v >> 16);
            if (pad < 2) { if (o >= cap) return -1; out[o++] = (u8)(v >> 8); }
            if (pad < 1) { if (o >= cap) return -1; out[o++] = (u8)v; }
            q = 0; pad = 0;
        }
    }
    return (int)o;
}
inline void b64encode(const u8 *in, u32 n, char *out, u32 cap) {
    static const char tab[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    u32 o = 0; u32 i = 0;
    while (i + 3 <= n && o + 4 < cap) {
        u32 v = ((u32)in[i] << 16) | ((u32)in[i+1] << 8) | in[i+2];
        out[o++] = tab[(v >> 18) & 63]; out[o++] = tab[(v >> 12) & 63];
        out[o++] = tab[(v >> 6) & 63]; out[o++] = tab[v & 63]; i += 3;
    }
    if (i < n && o + 4 < cap) {
        u32 v = ((u32)in[i] << 16) | ((i + 1 < n ? (u32)in[i+1] : 0) << 8);
        out[o++] = tab[(v >> 18) & 63]; out[o++] = tab[(v >> 12) & 63];
        out[o++] = (i + 1 < n) ? tab[(v >> 6) & 63] : '='; out[o++] = '=';
    }
    if (cap) out[o < cap ? o : cap - 1] = 0;
}
inline int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
inline unsigned hexDecodeRight(const char *hex, u8 *out, u32 outLen) {
    u32 n = (u32)strlen(hex), oi = outLen;
    int hi = -1;
    memset(out, 0, outLen);
    for (u32 i = n; i > 0; i--) {
        int v = hexval(hex[i - 1]);
        if (v < 0) return 0;
        if (hi < 0) hi = v;
        else { if (!oi) break; out[--oi] = (u8)((v << 4) | hi); hi = -1; }
    }
    if (hi >= 0 && oi) out[--oi] = (u8)hi;
    return 1;
}
inline void md5hex(const u8 *data, u32 len, char out[33]) {
    static const char d[] = "0123456789abcdef";
    u8 dig[16];
    br_md5_context c; br_md5_init(&c); br_md5_update(&c, data, len); br_md5_out(&c, dig);
    for (int i = 0; i < 16; i++) { out[i * 2] = d[dig[i] >> 4]; out[i * 2 + 1] = d[dig[i] & 15]; }
    out[32] = 0;
}

/* ---------------------------------------------------------------- crypto */
struct Crypto {
    u8 key[32]; unsigned keyLen;
    u8 rn[256], re[3], rp[128], rq[128], rdp[128], rdq[128], riq[128];
    br_rsa_private_key sk; br_rsa_public_key pk;
    Crypto() : keyLen(0) {
        memset(key, 0, sizeof key); memset(&sk, 0, sizeof sk); memset(&pk, 0, sizeof pk);
        memset(rn, 0, sizeof rn); memset(re, 0, sizeof re);
        memset(rp, 0, sizeof rp); memset(rq, 0, sizeof rq);
        memset(rdp, 0, sizeof rdp); memset(rdq, 0, sizeof rdq); memset(riq, 0, sizeof riq);
    }
    void initRsa() {
        hexDecodeRight(RSA_N, rn, 256); hexDecodeRight(RSA_E, re, 3);
        hexDecodeRight(RSA_P, rp, 128); hexDecodeRight(RSA_Q, rq, 128);
        hexDecodeRight(RSA_DP, rdp, 128); hexDecodeRight(RSA_DQ, rdq, 128);
        hexDecodeRight(RSA_IQ, riq, 128);
        sk.n_bitlen = 2048; sk.p = rp; sk.plen = 128; sk.q = rq; sk.qlen = 128;
        sk.dp = rdp; sk.dplen = 128; sk.dq = rdq; sk.dqlen = 128; sk.iq = riq; sk.iqlen = 128;
        pk.n = rn; pk.nlen = 256; pk.e = re; pk.elen = 3;
    }
    bool hasKey() const { return keyLen == 16 || keyLen == 24 || keyLen == 32; }

    /* PKCS#1 v1.5 decrypt of the 256-byte AES seed (raw RSA + own unpadding) */
    bool decryptSeed(const char *b64, u32 b64len, char *err, u32 errCap) {
        u8 blk[272];
        int n = b64decode(b64, b64len, blk, sizeof blk - 16);
        if (n != 256) { seterr(err, errCap, "seed is not 256 bytes"); return false; }
        if (!br_rsa_i32_private(blk, &sk)) { seterr(err, errCap, "RSA decrypt failed"); return false; }
        if (blk[0] != 0 || blk[1] != 2) { seterr(err, errCap, "seed padding"); return false; }
        u32 i = 2;
        while (i < 256 && blk[i] != 0) i++;
        if (i >= 256) { seterr(err, errCap, "seed padding"); return false; }
        i++;
        u32 len = 256 - i;
        if (len != 16 && len != 24 && len != 32) { seterr(err, errCap, "bad seed length"); return false; }
        memcpy(key, blk + i, len); keyLen = len;
        return true;
    }
    /* PKCS#1 v1.5 encrypt with the embedded public key (used by tests) */
    unsigned publicEncrypt(const u8 *msg, u32 len, u8 *out, u32 cap) {
        if (len + 11 > 256 || cap < 256) return 0;
        u8 block[256];
        block[0] = 0; block[1] = 2;
        u32 ps = 256 - 3 - len;
        for (u32 i = 0; i < ps; i++) block[2 + i] = 0x42;
        block[2 + ps] = 0; memcpy(block + 3 + ps, msg, len);
        memcpy(out, block, 256);
        return br_rsa_i32_public(out, 256, &pk) ? 256 : 0;
    }
    /* AES-ECB with PKCS#7 (CBC over single blocks with zero IV) */
    unsigned encrypt(const u8 *in, u32 len, u8 *out, u32 cap) {
        if (!hasKey() || len == 0) return 0;
        u32 padded = (len / 16 + 1) * 16;
        if (padded > cap) return 0;
        memcpy(out, in, len);
        memset(out + len, (int)(padded - len), padded - len);
        br_aes_ct_cbcenc_keys ctx;
        br_aes_ct_cbcenc_init(&ctx, key, keyLen);
        for (u32 off = 0; off < padded; off += 16) {
            u8 iv[16]; memset(iv, 0, 16);
            br_aes_ct_cbcenc_run(&ctx, iv, out + off, 16);
        }
        return padded;
    }
    int decrypt(const u8 *in, u32 len, u8 *out, u32 cap) {
        if (len == 0) return 0;
        if (!hasKey() || (len % 16) != 0 || len > cap) return -1;
        memcpy(out, in, len);
        br_aes_ct_cbcdec_keys ctx;
        br_aes_ct_cbcdec_init(&ctx, key, keyLen);
        for (u32 off = 0; off < len; off += 16) {
            u8 iv[16]; memset(iv, 0, 16);
            br_aes_ct_cbcdec_run(&ctx, iv, out + off, 16);
        }
        u32 pad = out[len - 1];
        if (pad == 0 || pad > 16 || pad > len) return -1;
        for (u32 i = 0; i < pad; i++) if (out[len - 1 - i] != pad) return -1;
        return (int)(len - pad);
    }
    static void seterr(char *err, u32 cap, const char *m) {
        if (!err || !cap) return;
        u32 i = 0; for (; m[i] && i + 1 < cap; i++) err[i] = m[i]; err[i] = 0;
    }
};

/* ---------------------------------------------------------------- handshake */
struct Session {
    typedef void (*SendFn)(void *ctx, unsigned port, unsigned type, const u8 *body, u32 len);
    typedef void (*LogFn)(void *ctx, const char *line);
    SendFn send; void *sendCtx;
    LogFn log; void *logCtx;
    Crypto crypto;
    int mode;
    unsigned w, h;
    bool matched, info_seen, proof_accepted, feature_requested, features_sent;
    bool admitted, aes_seed_accepted, ready, video_requested, streaming;
    unsigned confirmedW, confirmedH;
    char brand[64], model[64], sdk[32], nonce[65];
    bool legacy_started;
    unsigned long featuresDue, videoDue;
    bool failed;
    char error[96];
    unsigned rxCommands, txCount;
    u8 scratch[4608];
    u8 cmdPlain[1600];

    Session() : send(0), sendCtx(0), log(0), logCtx(0), mode(Mode41), w(1280), h(720) {
        reset(); crypto.initRsa();
    }
    void reset() {
        matched = info_seen = proof_accepted = feature_requested = features_sent = false;
        admitted = aes_seed_accepted = ready = video_requested = streaming = false;
        confirmedW = confirmedH = 0;
        brand[0] = model[0] = sdk[0] = nonce[0] = 0;
        legacy_started = false; featuresDue = videoDue = 0;
        failed = false; error[0] = 0; rxCommands = txCount = 0;
        crypto.keyLen = 0;
    }
    bool xiaomi() const { return mode == Mode41; }
    bool txEncrypts() const { return xiaomi() && crypto.hasKey(); }
    void say(const char *s) { if (log) log(logCtx, s); }
    void fail(const char *m) {
        failed = true; failmsg(error, sizeof error, m); say(m);
    }
    static void failmsg(char *to, u32 cap, const char *m) {
        u32 i = 0; for (; m[i] && i + 1 < cap; i++) to[i] = m[i]; to[i] = 0;
    }

    void sendCmd(unsigned type, const u8 *plain, u32 len, bool encrypt) {
        txCount++;
        const u8 *body = plain; u32 blen = len;
        if (encrypt && len > 0) {
            unsigned n = crypto.encrypt(plain, len, scratch, sizeof scratch);
            if (!n) { fail("AES encrypt failed"); return; }
            body = scratch; blen = n;
        }
        if (send) send(sendCtx, PORT_CMD, type, body, blen);
    }
    void sendPort(unsigned port, unsigned type, const u8 *plain, u32 len, bool encrypt) {
        const u8 *body = plain; u32 blen = len;
        if (encrypt && len > 0) {
            unsigned n = crypto.encrypt(plain, len, scratch, sizeof scratch);
            if (!n) { fail("AES encrypt failed"); return; }
            body = scratch; blen = n;
        }
        if (send) send(sendCtx, port, type, body, blen);
    }

    void buildStats(u8 *buf, u32 cap, u32 &n, bool xiaomiMode) {
        Out o(buf, cap);
        pStr(o, 1, "carplay-plus-probe");
        pStr(o, 2, xiaomiMode ? "0.1.0" : "3.0.0");
        pNum(o, 3, xiaomiMode ? 1 : 16);
        pStr(o, 4, xiaomiMode ? "29999999" : "20029999");
        pNum(o, 5, 1); pNum(o, 6, 0); pNum(o, 7, 0);
        n = o.bad ? 0 : o.n;
    }
    void addFeature(Out &o, const char *key, unsigned value) {
        u8 ent[128]; Out e(ent, sizeof ent);
        pStr(e, 1, key); pNum(e, 2, value);
        pBytes(o, 2, ent, e.n);
    }
    void buildFeatures(u8 *buf, u32 cap, u32 &n, bool legacy) {
        Out o(buf, cap);
        if (legacy) {
            pNum(o, 1, 4);
            addFeature(o, "CONNECT_TYPE", 2);
            addFeature(o, "I_FRAME_INTERVAL", 20);
            addFeature(o, "DISABLE_RESOLUTION_OPTION", 1);
            addFeature(o, "CONTENT_ENCRYPTION", 0);
            pNum(o, 3, 0); pStr(o, 4, "CarPlayPlusProbe");
        } else {
            pNum(o, 1, 3);
            addFeature(o, "CONTENT_ENCRYPTION", 1);
            addFeature(o, "DISABLE_RESOLUTION_OPTION", 1);
            addFeature(o, "CONNECT_TYPE", 2);
        }
        n = o.bad ? 0 : o.n;
    }
    void buildVideoReq(u8 *buf, u32 cap, u32 &n) {
        Out o(buf, cap);
        pNum(o, 1, w); pNum(o, 2, h); pNum(o, 3, 30);
        if (!xiaomi()) pNum(o, 9, 1);
        n = o.bad ? 0 : o.n;
    }

    void begin(unsigned long now) {
        (void)now;
        u8 body[32]; Out o(body, sizeof body);
        if (xiaomi()) { pNum(o, 1, 4); pNum(o, 2, 1); }
        else { pNum(o, 1, 3); pNum(o, 2, 0); }
        if (o.bad) { fail("version request too large"); return; }
        sendCmd(MSG_VERSION_REQ, body, o.n, false);
    }
    void tick(unsigned long now) {
        if (failed || xiaomi() || !matched || !legacy_started) return;
        if (featuresDue && now >= featuresDue && !features_sent) {
            featuresDue = 0; sendLegacyFeatures();
        }
        if (videoDue && now >= videoDue && !video_requested) {
            videoDue = 0; video_requested = true; sendLegacyVideo();
        }
    }
    void sendLegacyFeatures() {
        u8 body[512]; u32 n = 0; buildFeatures(body, sizeof body, n, true);
        features_sent = true;
        sendCmd(MSG_FEATURES, body, n, false);
        say("[3.0] FEATURES_SENT CONNECT_TYPE=2 CONTENT_ENCRYPTION=0");
    }
    void sendLegacyVideo() {
        if (!features_sent || streaming) return;
        u8 body[64]; u32 n = 0; buildVideoReq(body, sizeof body, n);
        sendCmd(MSG_VIDEO_REQ, body, n, false);
        say("[3.0] VIDEO_REQUESTED");
    }
    bool makeNonce() {
        u8 r[16];
        if (!cr_random(r, 16)) return false;
        static const char d[] = "0123456789abcdef";
        for (int i = 0; i < 16; i++) { nonce[i*2] = d[r[i] >> 4]; nonce[i*2+1] = d[r[i] & 15]; }
        nonce[32] = 0;
        return true;
    }

    void onCommand(unsigned type, const u8 *raw, u32 len, unsigned long now) {
        if (failed) return;
        rxCommands++;
        const u8 *body = raw; u32 blen = len;
        if (xiaomi() && ready) {
            if (len == 0) { body = raw; blen = 0; }
            else {
                int n = crypto.decrypt(raw, len, cmdPlain, sizeof cmdPlain);
                if (n < 0) { fail("cannot decrypt command"); return; }
                body = cmdPlain; blen = (u32)n;
            }
        }
        if (xiaomi()) {
            onXiaomi(type, body, blen, now);
            if (failed) return;
            if (proof_accepted && feature_requested && !features_sent) {
                features_sent = true;
                u8 fb[512]; u32 fn = 0; buildFeatures(fb, sizeof fb, fn, false);
                sendCmd(MSG_FEATURES, fb, fn, txEncrypts());
                say("[4.1] FEATURES_SENT CONTENT_ENCRYPTION=1 DISABLE_RESOLUTION_OPTION=1 CONNECT_TYPE=2");
            }
            if (ready && admitted && !video_requested) {
                video_requested = true;
                u8 vb[64]; u32 vn = 0; buildVideoReq(vb, sizeof vb, vn);
                sendCmd(MSG_VIDEO_REQ, vb, vn, true);
                say("[4.1] VIDEO_REQUESTED 1280x720@30");
            }
        } else {
            onLegacy(type, body, blen, now);
        }
    }

    void onXiaomi(unsigned type, const u8 *body, u32 len, unsigned long now) {
        if (type == MSG_VERSION_ACK) {
            long long result = firstInt(body, len, 1, -1);
            if (result == 0) {
                /* Some phones (vivo X300 with com.baidu.carlife.vivo) only
                   accept the plaintext 3.0 handshake; retry with it instead of
                   ending the probe. Auto mode only falls back on this explicit
                   rejection, never on authentication/decryption errors. */
                if (mode == Mode41) {
                    say("[4.1] VERSION_REJECTED_41 -> retrying with CarLife 3.0");
                    mode = Mode30; reset(); begin(now);
                    return;
                }
                fail("VERSION_REJECTED_41"); return;
            }
            if (result != 1) { say("[4.1] unexpected version ack result"); return; }
            if (!matched) {
                matched = true; say("[4.1] VERSION_MATCHED 4.1");
                u8 sb[256]; u32 sn = 0; buildStats(sb, sizeof sb, sn, true);
                sendCmd(MSG_HU_STATS, sb, sn, false);
            }
        } else if (type == MSG_MD_INFO) {
            firstStr(body, len, 4, brand, sizeof brand, "Xiaomi");
            firstStr(body, len, 14, model, sizeof model, "Phone");
            firstStr(body, len, 20, sdk, sizeof sdk, "35");
            if (!makeNonce()) { fail("no random bytes for nonce"); return; }
            info_seen = true;
            u8 db[256]; { Out o(db, sizeof db);
                pStr(o, 1, "Android"); pStr(o, 4, "CarPlayPlus");
                pStr(o, 14, "Xiaomi"); pStr(o, 20, "CarWith");
                if (o.bad) { fail("HU_INFO too large"); return; }
                sendCmd(MSG_HU_INFO, db, o.n, false);
            }
            u8 cb[96]; { Out o(cb, sizeof cb);
                char ch[40]; // "2.0;" + 32 hex nonce
                ch[0] = '2'; ch[1] = '.'; ch[2] = '0'; ch[3] = ';';
                memcpy(ch + 4, nonce, 33);
                pStr(o, 1, ch);
                if (o.bad) { fail("CHALLENGE too large"); return; }
                sendCmd(MSG_CHALLENGE, cb, o.n, false);
            }
            say("[4.1] MD_INFO received; sent HU_INFO + CHALLENGE");
        } else if (type == MSG_PROOF) {
            char got[80]; firstStr(body, len, 1, got, sizeof got, "");
            u8 buf[512]; Out o(buf, sizeof buf);
            o.raw("CARLIFE", 7); o.raw(brand, (u32)strlen(brand));
            o.raw(model, (u32)strlen(model)); o.raw(sdk, (u32)strlen(sdk));
            o.raw(nonce, (u32)strlen(nonce));
            char exp[33]; md5hex(buf, o.n, exp);
            bool ok = true;
            for (int i = 0; i < 32; i++) {
                char a = got[i], b = exp[i];
                if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
                if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
                if (a != b) { ok = false; break; }
            }
            say(ok ? "[4.1] PHONE_PROOF MD5 OK" : "[4.1] WARN phone proof mismatch");
            proof_accepted = true; nonce[0] = 0;
            u8 pb[16]; Out po(pb, sizeof pb); pNum(po, 1, 1);
            sendCmd(MSG_PROOF_ACK, pb, po.n, false);
        } else if (type == MSG_FEATURE_REQ) {
            feature_requested = true;
        } else if (type == MSG_PHONE_ADMIT) {
            long long status = firstInt(body, len, 1, -1);
            if (status == 1) {
                admitted = true; say("[4.1] PHONE_ADMITTED");
                sendCmd(MSG_PHONE_ADMIT_ACK, 0, 0, false);
            } else { fail("phone admission rejected"); return; }
        } else if (type == MSG_RSA_REQ) {
            u8 rb[512]; Out o(rb, sizeof rb);
            pStr(o, 1, RSA_PUB_B64);
            if (o.bad) { fail("RSA reply too large"); return; }
            sendCmd(MSG_RSA_REPLY, rb, o.n, false);
            say("[4.1] RSA-2048 public key sent (0x1806B)");
        } else if (type == MSG_AES_SEED) {
            char b64[512]; firstStr(body, len, 1, b64, sizeof b64, "");
            char err[48];
            if (!crypto.decryptSeed(b64, (u32)strlen(b64), err, sizeof err)) { fail(err); return; }
            aes_seed_accepted = true;
            say("[4.1] AES seed installed -> sending 0x1806D");
            sendCmd(MSG_AES_SEED_ACK, 0, 0, true);
        } else if (type == MSG_ENCRYPT_READY) {
            ready = true; say("[4.1] ENCRYPT_READY (encrypted command phase starts)");
        } else if (type == MSG_ENCODER_CONFIRM) {
            if (!video_requested) { say("[4.1] WARN encoder reply before video request"); return; }
            confirmedW = (unsigned)firstInt(body, len, 1, 0);
            confirmedH = (unsigned)firstInt(body, len, 2, 0);
            streaming = true;
            sendCmd(MSG_VIDEO_START, 0, 0, true);
            say("[4.1] ENCODER_CONFIRMED -> VIDEO_START (0x18009)");
        } else if (type == MSG_FOREGROUND) {
            sendCmd(MSG_FG_ACK, 0, 0, txEncrypts());
        }
    }

    void onLegacy(unsigned type, const u8 *body, u32 len, unsigned long now) {
        if (type == MSG_VERSION_ACK) {
            long long result = firstInt(body, len, 1, -1);
            if (result != 1) { fail("VERSION_REJECTED_30"); return; }
            if (!matched) {
                matched = true; say("[3.0] VERSION_MATCHED 3.0");
                u8 sb[256]; u32 sn = 0; buildStats(sb, sizeof sb, sn, false);
                sendCmd(MSG_HU_STATS, sb, sn, false);
            }
        } else if (type == MSG_MD_INFO) {
            info_seen = true;
            if (matched && !legacy_started) {
                legacy_started = true;
                u8 db[384]; Out o(db, sizeof db);
                pStr(o, 1, "Android"); pStr(o, 2, "generic"); pStr(o, 3, "generic");
                pStr(o, 4, "CarPlayPlus"); pStr(o, 5, "arm64-v8a"); pStr(o, 6, "arm64-v8a");
                pStr(o, 7, "CarLifeVehicle");
                char wh[32]; unsigned k = 0;
                /* decimal w x h without stdio */
                char num[12]; unsigned a = w, c = 0;
                do { num[c++] = (char)('0' + a % 10); a /= 10; } while (a);
                while (c) wh[k++] = num[--c];
                wh[k++] = 'x';
                a = h; c = 0; do { num[c++] = (char)('0' + a % 10); a /= 10; } while (a);
                while (c) wh[k++] = num[--c];
                wh[k] = 0;
                pStr(o, 8, wh);
                if (!o.bad) sendCmd(MSG_HU_INFO, db, o.n, false);
                featuresDue = now + 1200; videoDue = now + 2400;
                say("[3.0] HU_INFO sent; features/video init scheduled");
            }
        } else if (type == LEGACY_AUTH_RESULT) {
            long long auth = firstInt(body, len, 1, -1);
            if (auth == 1) {
                say("[3.0] AUTH_OK");
                sendCmd(MSG_PHONE_ADMIT_ACK, 0, 0, false);
            } else { fail("AUTH_REJECTED"); return; }
        } else if (type == LEGACY_FEATURE_REQ) {
            if (matched) sendLegacyFeatures();
        } else if (type == LEGACY_VIDEO_REQ) {
            if (matched && !streaming) sendLegacyVideo();
        } else if (type == MSG_ENCODER_CONFIRM) {
            confirmedW = (unsigned)firstInt(body, len, 1, 0);
            confirmedH = (unsigned)firstInt(body, len, 2, 0);
            streaming = true;
            sendCmd(MSG_VIDEO_START, 0, 0, false);
            say("[3.0] ENCODER_CONFIRMED -> VIDEO_START");
        } else if (type == LEGACY_ENCRYPTION_REQUIRED) {
            fail("ENCRYPTION_REQUIRED (phone demands encrypted handshake; use 4.1)");
        }
    }

    /* input packets (port 9340). Return body length in out (with AES when needed). */
    unsigned touch(int kind, unsigned x, unsigned y, unsigned &typeOut, u8 *out, u32 cap) {
        typeOut = kind == 0 ? MSG_TOUCH_DOWN : (kind == 1 ? MSG_TOUCH_MOVE : MSG_TOUCH_UP);
        Out o(out, cap); pNum(o, 1, x); pNum(o, 2, y);
        if (o.bad) return 0;
        if (txEncrypts()) {
            u8 tmp[128]; unsigned n = crypto.encrypt(out, o.n, tmp, sizeof tmp);
            if (!n || n > cap) return 0;
            memcpy(out, tmp, n); return n;
        }
        return o.n;
    }
    unsigned key(unsigned code, unsigned &typeOut, u8 *out, u32 cap) {
        typeOut = MSG_HARDKEY;
        Out o(out, cap); pNum(o, 1, code);
        if (o.bad) return 0;
        if (txEncrypts()) {
            u8 tmp[128]; unsigned n = crypto.encrypt(out, o.n, tmp, sizeof tmp);
            if (!n || n > cap) return 0;
            memcpy(out, tmp, n); return n;
        }
        return o.n;
    }
    unsigned heartbeat(unsigned &typeOut, u8 *out, u32 cap) {
        (void)out; (void)cap;
        typeOut = MSG_HEARTBEAT;
        return 0;
    }
    /* decrypt an incoming video (8240, type 0x20001) or audio packet */
    int decryptMedia(unsigned port, unsigned type, const u8 *in, u32 len, u8 *out, u32 cap) {
        if (!xiaomi()) { if (len > cap) return -1; if (len) memcpy(out, in, len); return (int)len; }
        if (port == PORT_MEDIA && type == MSG_MEDIA_DATA) {
            if (len > cap) return -1; if (len) memcpy(out, in, len); return (int)len;
        }
        return crypto.decrypt(in, len, out, cap);
    }
};

} /* namespace carlife */

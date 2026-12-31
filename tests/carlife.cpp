/* Host test for src/carlife.h: framing, protobuf, BearSSL AES/MD5/RSA and both
 * CarLife handshakes (4.1 Xiaomi encrypted, 3.0 plaintext), mirroring the
 * self-test of tools/carlife_probe/probe_carlife_usb.py. Run: out/test/carlife */
#include "../src/carlife.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <string>

using namespace carlife;

extern "C" int cr_random(void *out, unsigned n) {
    static unsigned state = 0x12345678u;
    for (unsigned i = 0; i < n; i++) {
        state = state * 1103515245u + 12345u;
        ((unsigned char *)out)[i] = (unsigned char)(state >> 16);
    }
    return 1;
}
extern "C" void *cl_alloc(unsigned n) { return calloc(1, n); }
extern "C" void cl_free(void *p) { free(p); }

static int failures = 0;
static void check(bool ok, const char *msg) {
    if (!ok) { failures++; printf("  [FAIL] %s\n", msg); }
    else printf("  [OK] %s\n", msg);
}

struct Sent { unsigned port, type; std::vector<u8> body; };
static std::vector<Sent> sent;
static void onSend(void *ctx, unsigned port, unsigned type, const u8 *body, unsigned len) {
    (void)ctx;
    Sent s; s.port = port; s.type = type; if (len) s.body.assign(body, body + len); sent.push_back(s);
}
static void onLog(void *ctx, const char *line) { (void)ctx; (void)line; }

static int findSent(unsigned type, unsigned from = 0) {
    for (unsigned i = from; i < sent.size(); i++) if (sent[i].type == type) return (int)i;
    return -1;
}
static std::vector<u8> pNumB(unsigned field, unsigned long long v) {
    u8 b[32]; Out o(b, sizeof b); pNum(o, field, v); return std::vector<u8>(b, b + o.n);
}
static std::vector<u8> pStrB(unsigned field, const char *s) {
    u8 b[512]; Out o(b, sizeof b); pStr(o, field, s); return std::vector<u8>(b, b + o.n);
}
static void cat(std::vector<u8> &a, const std::vector<u8> &b) { a.insert(a.end(), b.begin(), b.end()); }
static std::string firstStrOf(const u8 *p, unsigned n, unsigned field) {
    static char s[1024]; firstStr(p, n, field, s, sizeof s, ""); return std::string(s);
}
static bool hasFeature(const u8 *p, unsigned n, const char *key, long long &val) {
    unsigned long long cnt = 0;
    if (!firstNum(p, n, 1, cnt)) return false;
    u32 pos = 0; unsigned id, wire; unsigned long long num; const u8 *d; u32 l;
    while (pos < n) {
        if (!nextField(p, n, pos, id, wire, num, d, l)) return false;
        if (id != 2 || wire != 2) continue;
        std::string k = firstStrOf(d, l, 1);
        if (k == key) { val = firstInt(d, l, 2, -1); return true; }
    }
    return false;
}

static void testProto() {
    printf("== 1. Protobuf helpers ==\n");
    std::vector<u8> blob = pNumB(1, 4); cat(blob, pNumB(2, 1)); cat(blob, pStrB(4, "29999999"));
    unsigned long long v = 0;
    check(firstNum(blob.data(), blob.size(), 1, v) && v == 4, "varint field decoded");
    check(firstStrOf(blob.data(), blob.size(), 4) == "29999999", "string field decoded");
    check(!firstNum(blob.data(), blob.size(), 9, v), "missing field reported");
    std::vector<u8> b2 = pStrB(20, "CarWith");
    check(firstStrOf(b2.data(), b2.size(), 20) == "CarWith", "multi-byte tag field 20");
}

static std::vector<u8> frame(unsigned port, unsigned type, const std::vector<u8> &body) {
    std::vector<u8> out(32 + body.size());
    u32 n = packInner(port, type, body.empty() ? 0 : body.data(), (u32)body.size(), &out[8], (u32)out.size() - 8);
    packOuter(channelOf(port), n, &out[0]);
    out.resize(8 + n);
    return out;
}

struct RxCap {
    std::vector<unsigned> ports, types;
    std::vector<u32> seqs;
    std::vector<std::vector<u8> > bodies;
};
static void onFrame(void *ctx, unsigned port, unsigned type, u32 seq, const u8 *body, u32 blen) {
    RxCap *c = (RxCap *)ctx;
    c->ports.push_back(port); c->types.push_back(type); c->seqs.push_back(seq);
    c->bodies.push_back(std::vector<u8>(body, body + blen));
}

static void testFraming() {
    printf("== 2. USB outer/inner framing ==\n");
    std::vector<u8> body = pNumB(1, 1280); cat(body, pNumB(2, 720));
    std::vector<u8> inner(32);
    u32 n = packInner(PORT_CMD, MSG_VIDEO_REQ, body.data(), (u32)body.size(), inner.data(), (u32)inner.size());
    check(n == 8 + body.size(), "command inner header is 8 bytes");
    check(inner[0] == (u8)(body.size() >> 8) && inner[4] == 0x00 && inner[5] == 0x01 && inner[6] == 0x80 && inner[7] == 0x07,
          "command header big-endian len/type");
    std::vector<u8> vin(32);
    u32 vn = packInner(PORT_VIDEO, MSG_VIDEO_DATA_TYPE, body.data(), (u32)body.size(), vin.data(), (u32)vin.size());
    check(vn == 12 + body.size(), "video inner header is 12 bytes");
    check(vin[8] == 0x00 && vin[9] == 0x02 && vin[10] == 0x00 && vin[11] == 0x01, "video header type");

    /* fragmentation + coalescing + corruption resync */
    std::vector<u8> vbody; vbody.push_back(0); vbody.push_back(0); vbody.push_back(0); vbody.push_back(1);
    vbody.push_back(0x67); vbody.insert(vbody.end(), 300000, 0x42);
    std::vector<u8> blob = frame(PORT_CMD, MSG_VERSION_ACK, pNumB(1, 1));
    std::vector<u8> vf = frame(PORT_VIDEO, MSG_VIDEO_DATA_TYPE, vbody);
    blob.insert(blob.end(), vf.begin(), vf.end());
    std::vector<u8> tf = frame(PORT_INPUT, MSG_TOUCH_DOWN, pNumB(1, 10));
    blob.insert(blob.end(), tf.begin(), tf.end());
    Assembler as;
    RxCap cap;
    unsigned pos = 0;
    const unsigned steps[] = {1, 7, 511, 512, 16384};
    unsigned si = 0;
    while (pos < blob.size()) {
        unsigned step = steps[si++ % 5];
        if (pos + step > blob.size()) step = (unsigned)blob.size() - pos;
        as.feed(blob.data() + pos, step, onFrame, &cap);
        pos += step;
    }
    check(cap.types.size() == 3 && cap.ports.size() == 3, "3 frames reassembled");
    check(cap.types.size() == 3 && cap.bodies[1].size() == vbody.size() && cap.bodies[1] == vbody,
          "300 KB video body intact");
    check(as.resyncs == 0 && as.badFrames == 0, "clean stream: zero resyncs");
    /* garbage prefix + corrupt inner length then valid frame */
    std::vector<u8> bad = frame(PORT_CMD, MSG_VERSION_ACK, pNumB(1, 1));
    bad[12] ^= 0xFF;  // break inner length of command frame
    std::vector<u8> stream; stream.push_back(0xAA); stream.push_back(0xBB);
    stream.insert(stream.end(), bad.begin(), bad.end());
    std::vector<u8> good = frame(PORT_INPUT, MSG_TOUCH_UP, pNumB(1, 20));
    stream.insert(stream.end(), good.begin(), good.end());
    as.reset(); cap = RxCap();
    as.feed(stream.data(), (u32)stream.size(), onFrame, &cap);
    check(cap.types.size() >= 1 && cap.types.back() == MSG_TOUCH_UP && cap.bodies.back() == pNumB(1, 20),
          "resync after garbage/corrupt frame");
    as.release();
}

static void testCrypto() {
    printf("== 3. Crypto (AES-128 known vector, MD5, RSA seed) ==\n");
    Crypto c;
    static const u8 key[16] = {0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f};
    static const u8 pt[16] = {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    static const u8 ct[16] = {0x69,0xc4,0xe0,0xd8,0x6a,0x7b,0x04,0x30,0xd8,0xcd,0xb7,0x80,0x70,0xb4,0xc5,0x5a};
    memcpy(c.key, key, 16); c.keyLen = 16;
    u8 out[64];
    unsigned n = c.encrypt(pt, 16, out, sizeof out);
    check(n == 32 && memcmp(out, ct, 16) == 0, "AES-128 ECB matches FIPS-197 vector");
    u8 back[64];
    int m = c.decrypt(out, n, back, sizeof back);
    check(m == 16 && memcmp(back, pt, 16) == 0, "AES PKCS#7 round-trip");
    check(c.decrypt(out, 15, back, sizeof back) < 0, "non-block ciphertext rejected");
    char hex[33]; md5hex((const u8 *)"abc", 3, hex);
    check(strcmp(hex, "900150983cd24fb0d6963f7d28e17f72") == 0, "MD5(\"abc\")");

    /* RSA seed exchange with the embedded key pair */
    Crypto r; r.initRsa();
    u8 seed[16]; for (int i = 0; i < 16; i++) seed[i] = (u8)i;
    u8 cipher[256];
    unsigned cn = r.publicEncrypt(seed, 16, cipher, sizeof cipher);
    check(cn == 256, "RSA PKCS#1 v1.5 encrypt");
    char b64[400]; b64encode(cipher, 256, b64, sizeof b64);
    char err[64] = "";
    Crypto d; d.initRsa();
    check(d.decryptSeed(b64, (u32)strlen(b64), err, sizeof err) && d.keyLen == 16 && memcmp(d.key, seed, 16) == 0,
          "RSA decryptSeed recovers AES key");
    check(!d.decryptSeed("AAAA", 4, err, sizeof err), "short seed rejected");
}

static void testXiaomi() {
    printf("== 4. CarLife 4.1 handshake (encrypted) ==\n");
    Session s;
    s.mode = Mode41; s.w = 1280; s.h = 720;
    s.send = &onSend; s.sendCtx = 0; s.log = &onLog; s.logCtx = 0;
    sent.clear();
    s.begin(0);
    check(sent.size() == 1 && sent[0].port == PORT_CMD && sent[0].type == MSG_VERSION_REQ, "begin sends VERSION_REQ");
    {
        std::vector<u8> exp = pNumB(1, 4); cat(exp, pNumB(2, 1));
        check(sent[0].body == exp, "4.1 version request 4/1");
    }
    s.onCommand(MSG_VERSION_ACK, pNumB(1, 1).data(), (u32)pNumB(1, 1).size(), 0);
    int k = findSent(MSG_HU_STATS);
    check(k >= 0, "HU_STATS sent after version ack");
    if (k >= 0) {
        check(firstStrOf(sent[k].body.data(), (u32)sent[k].body.size(), 1) == "carplay-plus-probe" &&
              firstStrOf(sent[k].body.data(), (u32)sent[k].body.size(), 4) == "29999999", "HU_STATS fields");
    }
    sent.clear();
    std::vector<u8> md = pStrB(4, "Xiaomi"); cat(md, pStrB(14, "23127PN0CC")); cat(md, pStrB(20, "35"));
    s.onCommand(MSG_MD_INFO, md.data(), (u32)md.size(), 0);
    int h = findSent(MSG_HU_INFO), ch = findSent(MSG_CHALLENGE);
    check(h >= 0 && ch >= 0, "HU_INFO + CHALLENGE sent");
    if (h >= 0) check(firstStrOf(sent[h].body.data(), (u32)sent[h].body.size(), 1) == "Android" &&
                      firstStrOf(sent[h].body.data(), (u32)sent[h].body.size(), 20) == "CarWith", "HU_INFO fields");
    std::string challenge;
    if (ch >= 0) challenge = firstStrOf(sent[ch].body.data(), (u32)sent[ch].body.size(), 1);
    check(challenge.size() == 36 && challenge.substr(0, 4) == "2.0;", "CHALLENGE 2.0;+16-byte nonce hex");
    check(s.nonce[0] && challenge.substr(4) == s.nonce, "nonce matches state");
    /* proof */
    sent.clear();
    std::string proofInput = std::string("CARLIFE") + "Xiaomi" + "23127PN0CC" + "35" + s.nonce;
    char proof[33]; md5hex((const u8 *)proofInput.data(), (u32)proofInput.size(), proof);
    std::vector<u8> pr = pStrB(1, proof);
    s.onCommand(MSG_PROOF, pr.data(), (u32)pr.size(), 0);
    int pa = findSent(MSG_PROOF_ACK);
    check(pa >= 0 && s.proof_accepted, "PROOF_ACK sent, proof accepted");
    sent.clear();
    s.onCommand(MSG_FEATURE_REQ, 0, 0, 0);
    int f = findSent(MSG_FEATURES);
    check(f >= 0 && s.features_sent, "FEATURES sent after PROOF+FEATURE_REQ");
    if (f >= 0) {
        long long v = 0;
        check(hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "CONTENT_ENCRYPTION", v) && v == 1 &&
              hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "DISABLE_RESOLUTION_OPTION", v) && v == 1 &&
              hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "CONNECT_TYPE", v) && v == 2,
              "4.1 feature entries");
        unsigned long long cnt = 0; firstNum(sent[f].body.data(), (u32)sent[f].body.size(), 1, cnt);
        check(cnt == 3, "4.1 features count 3");
    }
    sent.clear();
    std::vector<u8> ap = pNumB(1, 1);
    s.onCommand(MSG_PHONE_ADMIT, ap.data(), (u32)ap.size(), 0);
    check(s.admitted && findSent(MSG_PHONE_ADMIT_ACK) >= 0, "PHONE_ADMIT_ACK sent");
    sent.clear();
    s.onCommand(MSG_RSA_REQ, 0, 0, 0);
    int rr = findSent(MSG_RSA_REPLY);
    check(rr >= 0 && firstStrOf(sent[rr].body.data(), (u32)sent[rr].body.size(), 1) == RSA_PUB_B64,
          "RSA_REPLY carries embedded public key DER base64");
    /* AES seed */
    sent.clear();
    Crypto enc; enc.initRsa();
    u8 cipher[256];
    enc.publicEncrypt((const u8 *)"0123456789abcdef", 16, cipher, sizeof cipher);
    char b64[400]; b64encode(cipher, 256, b64, sizeof b64);
    std::vector<u8> sd = pStrB(1, b64);
    s.onCommand(MSG_AES_SEED, sd.data(), (u32)sd.size(), 0);
    check(s.aes_seed_accepted && s.crypto.hasKey() &&
          memcmp(s.crypto.key, "0123456789abcdef", 16) == 0, "AES seed installed");
    int ak = findSent(MSG_AES_SEED_ACK);
    check(ak >= 0 && sent[ak].body.empty(), "AES_SEED_ACK sent (empty stays plaintext)");
    check(s.txEncrypts(), "TX encrypts after seed");
    /* ENCRYPT_READY (plaintext) -> VIDEO_REQ encrypted */
    sent.clear();
    s.onCommand(MSG_ENCRYPT_READY, 0, 0, 0);
    check(s.ready, "ENCRYPT_READY accepted");
    int vr = findSent(MSG_VIDEO_REQ);
    check(vr >= 0 && s.video_requested, "VIDEO_REQ sent after ENCRYPT_READY+admit");
    Crypto phone; memcpy(phone.key, "0123456789abcdef", 16); phone.keyLen = 16;
    u8 plain[128];
    if (vr >= 0) {
        int pn = phone.decrypt(sent[vr].body.data(), (u32)sent[vr].body.size(), plain, sizeof plain);
        std::vector<u8> vexp = pNumB(1, 1280); cat(vexp, pNumB(2, 720)); cat(vexp, pNumB(3, 30));
        check(pn == (int)vexp.size() && memcmp(plain, vexp.data(), vexp.size()) == 0,
              "encrypted VIDEO_REQ 1280x720@30");
    }
    /* ENCODER_CONFIRM encrypted -> VIDEO_START */
    sent.clear();
    std::vector<u8> ec = pNumB(1, 1280); cat(ec, pNumB(2, 720)); cat(ec, pNumB(3, 30));
    u8 ebuf[128]; unsigned en = phone.encrypt(ec.data(), (u32)ec.size(), ebuf, sizeof ebuf);
    s.onCommand(MSG_ENCODER_CONFIRM, ebuf, en, 0);
    check(s.streaming && s.confirmedW == 1280 && s.confirmedH == 720 && findSent(MSG_VIDEO_START) >= 0,
          "ENCODER_CONFIRM -> VIDEO_START");
    /* touch */
    u8 tb[64]; unsigned tt = 0;
    unsigned tn = s.touch(0, 640, 360, tt, tb, sizeof tb);
    check(tt == MSG_TOUCH_DOWN && tn > 0 && (tn % 16) == 0, "touch encrypted");
    int tp = phone.decrypt(tb, tn, plain, sizeof plain);
    std::vector<u8> texp = pNumB(1, 640); cat(texp, pNumB(2, 360));
    check(tp == (int)texp.size() && memcmp(plain, texp.data(), texp.size()) == 0, "touch fields x/y");
    /* video + audio decrypt */
    const u8 h264[] = {0,0,0,1,0x67,0x64,0,0x1f};
    u8 venc[64]; unsigned ven = phone.encrypt(h264, sizeof h264, venc, sizeof venc);
    u8 vout[64];
    int vn2 = s.decryptMedia(PORT_VIDEO, MSG_VIDEO_DATA_TYPE, venc, ven, vout, sizeof vout);
    check(vn2 == (int)sizeof h264 && memcmp(vout, h264, sizeof h264) == 0, "video packet AES-decrypted");
    const u8 pcm[] = {1,2,3,4,5,6};
    int an = s.decryptMedia(PORT_MEDIA, MSG_MEDIA_DATA, pcm, sizeof pcm, vout, sizeof vout);
    check(an == (int)sizeof pcm && memcmp(vout, pcm, sizeof pcm) == 0, "media PCM 0x30006 stays plaintext");
    /* foreground ack encrypted empty */
    sent.clear();
    s.onCommand(MSG_FOREGROUND, 0, 0, 0);
    check(findSent(MSG_FG_ACK) >= 0 && sent.back().body.empty(), "FG_ACK empty");
}

static void testLegacy() {
    printf("== 5. CarLife 3.0 handshake (plaintext) ==\n");
    Session s; s.mode = Mode30; s.w = 1280; s.h = 720;
    s.send = &onSend; s.sendCtx = 0; s.log = &onLog; s.logCtx = 0;
    sent.clear();
    s.begin(0);
    std::vector<u8> exp = pNumB(1, 3); cat(exp, pNumB(2, 0));
    check(sent.size() == 1 && sent[0].type == MSG_VERSION_REQ && sent[0].body == exp, "3.0 version request 3/0");
    s.onCommand(MSG_VERSION_ACK, pNumB(1, 1).data(), (u32)pNumB(1, 1).size(), 0);
    int k = findSent(MSG_HU_STATS);
    check(k >= 0 && firstStrOf(sent[k].body.data(), (u32)sent[k].body.size(), 2) == "3.0.0" &&
          firstStrOf(sent[k].body.data(), (u32)sent[k].body.size(), 4) == "20029999", "3.0 HU_STATS");
    sent.clear();
    std::vector<u8> md = pStrB(14, "Test");
    s.onCommand(MSG_MD_INFO, md.data(), (u32)md.size(), 1000);
    int h = findSent(MSG_HU_INFO);
    check(h >= 0 && s.legacy_started, "3.0 HU_INFO sent");
    if (h >= 0) check(firstStrOf(sent[h].body.data(), (u32)sent[h].body.size(), 7) == "CarLifeVehicle" &&
                      firstStrOf(sent[h].body.data(), (u32)sent[h].body.size(), 8) == "1280x720", "3.0 HU_INFO fields");
    sent.clear();
    s.tick(2199);
    check(findSent(MSG_FEATURES) < 0, "features not due yet");
    s.tick(2200);
    int f = findSent(MSG_FEATURES);
    check(f >= 0 && s.features_sent, "3.0 FEATURES sent at due time");
    if (f >= 0) {
        long long v = 0;
        check(hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "CONNECT_TYPE", v) && v == 2 &&
              hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "I_FRAME_INTERVAL", v) && v == 20 &&
              hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "DISABLE_RESOLUTION_OPTION", v) && v == 1 &&
              hasFeature(sent[f].body.data(), (u32)sent[f].body.size(), "CONTENT_ENCRYPTION", v) && v == 0,
              "3.0 feature entries");
        check(firstStrOf(sent[f].body.data(), (u32)sent[f].body.size(), 4) == "CarPlayPlusProbe", "3.0 feature tail");
    }
    sent.clear();
    s.tick(3400);
    int vr = findSent(MSG_VIDEO_REQ);
    check(vr >= 0 && s.video_requested, "3.0 VIDEO_REQ sent at due time");
    if (vr >= 0) {
        unsigned long long f9 = 0;
        check(firstNum(sent[vr].body.data(), (u32)sent[vr].body.size(), 9, f9) && f9 == 1, "3.0 VIDEO_REQ field9=1");
    }
    sent.clear();
    std::vector<u8> au = pNumB(1, 1);
    s.onCommand(LEGACY_AUTH_RESULT, au.data(), (u32)au.size(), 3400);
    check(findSent(MSG_PHONE_ADMIT_ACK) >= 0, "3.0 auth -> PHONE_ADMIT_ACK");
    sent.clear();
    std::vector<u8> ec = pNumB(1, 1280); cat(ec, pNumB(2, 720)); cat(ec, pNumB(3, 30));
    s.onCommand(MSG_ENCODER_CONFIRM, ec.data(), (u32)ec.size(), 3400);
    check(s.streaming && findSent(MSG_VIDEO_START) >= 0, "3.0 ENCODER_CONFIRM -> VIDEO_START");
    /* 3.0 plaintext media passes through */
    const u8 h264[] = {0,0,0,1,0x65};
    u8 out[16];
    check(s.decryptMedia(PORT_VIDEO, MSG_VIDEO_DATA_TYPE, h264, sizeof h264, out, sizeof out) == (int)sizeof h264 &&
          memcmp(out, h264, sizeof h264) == 0, "3.0 video plaintext passes");
    /* phone demanding encryption aborts */
    Session s2; s2.mode = Mode30; s2.send = &onSend;
    s2.onCommand(LEGACY_ENCRYPTION_REQUIRED, 0, 0, 0);
    check(s2.failed && strstr(s2.error, "ENCRYPTION_REQUIRED") != 0, "3.0 encryption required reported");
    /* 4.1 rejection falls back to the 3.0 plaintext handshake */
    Session s3; s3.mode = Mode41; s3.send = &onSend; sent.clear();
    s3.onCommand(MSG_VERSION_ACK, pNumB(1, 0).data(), (u32)pNumB(1, 0).size(), 0);
    check(!s3.failed && s3.mode == Mode30 && !sent.empty() && sent.back().type == MSG_VERSION_REQ,
          "4.1 rejection falls back to 3.0 VERSION_REQ");
    s3.onCommand(MSG_VERSION_ACK, pNumB(1, 1).data(), (u32)pNumB(1, 1).size(), 0);
    check(s3.matched && findSent(MSG_HU_STATS) >= 0, "3.0 fallback matches after rejection");
}

int main() {
    testProto();
    testFraming();
    testCrypto();
    testXiaomi();
    testLegacy();
    if (failures) { printf("%d check(s) failed\n", failures); return 1; }
    printf("All CarLife checks passed\n");
    return 0;
}

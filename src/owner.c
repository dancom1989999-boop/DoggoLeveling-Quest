// The maker of this mod can be the admin of its players without asking, so that points made by cheating can be taken away and rewards given.
// Nobody else can: the other side has to sign a number that is new every time, together with the name of the server and both players, and only
// the maker has the secret half of this key (RSA 2048, SHA-256, PKCS#1 1.5). The same as Owner.cs of the PC mod.
#include "owner.h"
#include "update.h"
#include <stdio.h>
#include <string.h>
#define L 64
static const uint32_t N0 = 0x00f9acc1u, N[L] = {
    0xc4931cbfu, 0xb8bb0d39u, 0xb925290cu, 0x0c8fb01bu, 0xa241158eu, 0xbb4146e8u, 0xbee386c6u, 0x622b5847u,
    0xce3c61c6u, 0x9fedcd91u, 0x808be45eu, 0x10428592u, 0x8a0252b4u, 0x4f96cf7du, 0x13749ad8u, 0xec015d21u,
    0xf66611beu, 0x85690e57u, 0x138075efu, 0x7024ef14u, 0x26fbe6b9u, 0x79459bc4u, 0x2041c845u, 0xe53595c8u,
    0x87325758u, 0xbb1bde9du, 0x9f18cc94u, 0x83274a0eu, 0xe7559dd8u, 0x75437f2cu, 0xdc0654eau, 0x6fb3966cu,
    0xb9353b6au, 0x966fb53fu, 0xe2fc50aau, 0x4cc24f33u, 0xabe2f86cu, 0xd4d4df70u, 0xd9ce0ea1u, 0xe5e589d7u,
    0x17bfd55bu, 0x02bec01eu, 0xbe51a225u, 0x564f0c59u, 0xa8ba35cdu, 0xe9bb416eu, 0xd2288e0au, 0x9bd62a77u,
    0x2296a272u, 0x36472d50u, 0x9032c470u, 0x9b49bde6u, 0x291809d0u, 0x3a237239u, 0x3b9e14ebu, 0x515ef2dbu,
    0xb08ac099u, 0xd54b27cbu, 0x60e60b5bu, 0xcad596cfu, 0xa19838fdu, 0x096ef2feu, 0x77beddd4u, 0xbee59d4cu,
}, R2[L] = {
    0xc53fc490u, 0x0a97fd3cu, 0xf87df0fau, 0x313a8fc2u, 0x10d70d8fu, 0xdc54de4eu, 0xc7e3b86cu, 0x8932b224u,
    0xd7d54940u, 0x83ba283bu, 0x383b53ebu, 0xf4bc456au, 0x298b673eu, 0xb8e4ab56u, 0x3e9fcbdfu, 0x57654429u,
    0x672a9d9fu, 0xf6238043u, 0xd1d8e776u, 0x32b831c4u, 0xb81c59c1u, 0x605b3618u, 0x2643fa3fu, 0xd4c42642u,
    0x13322682u, 0x829f9943u, 0xcfa932cbu, 0xf604fddfu, 0xf161b6a0u, 0x6937a677u, 0xc6e82b03u, 0x426772cdu,
    0x2b44ca8bu, 0x3dd0e369u, 0x3a57843fu, 0x97b11ad6u, 0xea192300u, 0x2a634db4u, 0x02266da7u, 0xceec93bdu,
    0x382835adu, 0x70b0cb2bu, 0x02d24785u, 0x92447ee9u, 0xcb767a74u, 0x960569afu, 0x3ad18e46u, 0xa57babe3u,
    0x19dabe96u, 0xac3cb505u, 0xa1fff2c5u, 0xffcee6eau, 0x262aeddbu, 0x48180371u, 0xfa961845u, 0x48a7c179u,
    0xa6abb250u, 0x1e238cc4u, 0xd095fd28u, 0x9bb87952u, 0x1960a196u, 0x099a0b65u, 0x3b8ae951u, 0x301fae88u,
};

int owner_fresh(char *hex)                                   // 32 letters nobody can know before
{
    unsigned char b[16];
    FILE *f = fopen("/dev/urandom", "rb");
    int well = f && fread(b, 1, 16, f) == 16;
    if (f) fclose(f);
    for (int i = 0; i < 16; i++) snprintf(hex + i * 2, 3, "%02x", well ? b[i] : 0);
    return well;
}

static void times(const uint32_t *a, const uint32_t *b, uint32_t *o)      // o = a * b / 2^2048, modulo N
{
    uint32_t t[L + 2] = { 0 };
    for (int i = 0; i < L; i++) {
        uint64_t c = 0;
        for (int k = 0; k < L; k++) { c += (uint64_t)a[i] * b[k] + t[k]; t[k] = (uint32_t)c; c >>= 32; }
        c += t[L]; t[L] = (uint32_t)c; t[L + 1] = (uint32_t)(c >> 32);
        uint32_t m = t[0] * N0;
        c = ((uint64_t)m * N[0] + t[0]) >> 32;
        for (int k = 1; k < L; k++) { c += (uint64_t)m * N[k] + t[k]; t[k - 1] = (uint32_t)c; c >>= 32; }
        c += t[L]; t[L - 1] = (uint32_t)c; t[L] = t[L + 1] + (uint32_t)(c >> 32);
    }
    int big = t[L] != 0;
    if (!big) { big = 1; for (int i = L - 1; i >= 0; i--) if (t[i] != N[i]) { big = t[i] > N[i]; break; } }
    int64_t low = 0;
    for (int i = 0; i < L; i++) { low += t[i]; if (big) low -= N[i]; o[i] = (uint32_t)low; low >>= 32; }
}

int owner_signed(const char *text, const char *hex)
{
    static const unsigned char kind[19] = { 0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
    uint32_t s[L] = { 0 }, x[L], y[L], one[L] = { 1 };
    if (strlen(hex) != L * 8) return 0;
    for (int i = 0; i < L * 8; i++) {
        char c = hex[i];
        int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (v < 0) return 0;
        s[L - 1 - i / 8] = s[L - 1 - i / 8] << 4 | (uint32_t)v;
    }
    int less = 0;
    for (int i = L - 1; i >= 0; i--) if (s[i] != N[i]) { less = s[i] < N[i]; break; }
    if (!less) return 0;
    times(s, R2, x);
    memcpy(y, x, sizeof y);
    for (int i = 0; i < 16; i++) times(y, y, y);              // to the power of 65537
    times(y, x, y);
    times(y, one, y);
    unsigned char want[L * 4];
    char h[65];
    update_sha((const unsigned char *)text, (unsigned)strlen(text), h);
    memset(want, 0xff, sizeof want);
    want[0] = 0; want[1] = 1; want[L * 4 - 52] = 0;
    memcpy(want + L * 4 - 51, kind, 19);
    for (int i = 0; i < 32; i++) { unsigned v = 0; sscanf(h + i * 2, "%2x", &v); want[L * 4 - 32 + i] = (unsigned char)v; }
    int wrong = 0;
    for (int i = 0; i < L * 4; i++) wrong |= want[i] ^ (unsigned char)(y[L - 1 - i / 4] >> (24 - i % 4 * 8));
    return !wrong;
}

#if defined(__x86_64__)
#include "core/hash.h"

namespace nfs {
namespace {
// Same unsigned lookup2 mixing steps as the i686 core at 0x004517C0.
void Mix(unsigned& a, unsigned& b, unsigned& c) {
    a -= b;
    a -= c;
    a ^= c >> 13;
    b -= c;
    b -= a;
    b ^= a << 8;
    c -= a;
    c -= b;
    c ^= b >> 13;
    a -= b;
    a -= c;
    a ^= c >> 12;
    b -= c;
    b -= a;
    b ^= a << 16;
    c -= a;
    c -= b;
    c ^= b >> 5;
    a -= b;
    a -= c;
    a ^= c >> 3;
    b -= c;
    b -= a;
    b ^= a << 10;
    c -= a;
    c -= b;
    c ^= b >> 15;
}
unsigned Word(const unsigned char* p) {
    return unsigned(p[0]) | (unsigned(p[1]) << 8) | (unsigned(p[2]) << 16) | (unsigned(p[3]) << 24);
}
} // namespace

// 0x004519D0: length and unsigned hash arithmetic retain their 32-bit wrap.
unsigned HashString(const char* text) {
    if (text == nullptr || *text == '\0')
        return 0;
    unsigned length = 0;
    for (const char* p = text; *p != '\0'; ++p)
        ++length;
    unsigned a = 0x9e3779b9u, b = a, c = kHashSeed;
    unsigned remaining = length;
    const auto* p = reinterpret_cast<const unsigned char*>(text);
    while (remaining >= 12) {
        a += Word(p);
        b += Word(p + 4);
        c += Word(p + 8);
        Mix(a, b, c);
        p += 12;
        remaining -= 12;
    }
    c += length;
    switch (remaining) {
    case 11:
        c += unsigned(p[10]) << 24;
        [[fallthrough]];
    case 10:
        c += unsigned(p[9]) << 16;
        [[fallthrough]];
    case 9:
        c += unsigned(p[8]) << 8;
        [[fallthrough]];
    case 8:
        b += unsigned(p[7]) << 24;
        [[fallthrough]];
    case 7:
        b += unsigned(p[6]) << 16;
        [[fallthrough]];
    case 6:
        b += unsigned(p[5]) << 8;
        [[fallthrough]];
    case 5:
        b += unsigned(p[4]);
        [[fallthrough]];
    case 4:
        a += unsigned(p[3]) << 24;
        [[fallthrough]];
    case 3:
        a += unsigned(p[2]) << 16;
        [[fallthrough]];
    case 2:
        a += unsigned(p[1]) << 8;
        [[fallthrough]];
    case 1:
        a += unsigned(p[0]);
    }
    Mix(a, b, c);
    return c;
}
unsigned HashStringLower(const char* text) {
    char folded[256];
    unsigned i=0;
    while(i<sizeof(folded)-1 && text[i]) {
        const char c=text[i];
        folded[i]=c>='A' && c<='Z' ? static_cast<char>(c-'A'+'a') : c;
        ++i;
    }
    folded[i]=0;
    return HashString(folded);
}
} // namespace nfs
#endif

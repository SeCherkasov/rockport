#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

namespace nfs::file {
int HuffDecodeBody_64dca0(const unsigned char* source,
                          unsigned char* destination);
}

namespace {

unsigned char g_context[0x31ec + 64];

// HUFF_packfile 0x0064FF50: eax = out descriptor {buffer, size}, ecx =
// context, edi = in descriptor {buffer, size}, one cdecl word (the size
// written into the header).
unsigned Pack(unsigned char* out, const unsigned char* in, unsigned size,
              unsigned header) {
    struct Desc { const void* buffer; unsigned size; };
    Desc outDesc = {out, size};
    Desc inDesc = {in, size};
    unsigned answer = reinterpret_cast<unsigned>(&outDesc);
    void* context = g_context;
    __asm__ __volatile__(
        "push %3\n\t"
        "mov $0x0064ff50, %%edx\n\t"
        "call *%%edx\n\t"
        "add $4, %%esp\n\t"
        : "+a"(answer), "+c"(context)
        : "D"(&inDesc), "r"(header)
        : "edx", "memory", "cc");
    return answer;
}

int Original(const unsigned char* source, unsigned char* destination) {
    int answer;
    __asm__ __volatile__(
        "push %2\n\t"
        "mov $0x0064dca0, %%edx\n\t"
        "call *%%edx\n\t"
        "add $4, %%esp\n\t"
        : "=a"(answer)
        : "a"(source), "r"(destination)
        : "ecx", "edx", "memory", "cc");
    return answer;
}

unsigned g_seed = 12345;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

int One(const char* what, const unsigned char* data, unsigned size,
        unsigned header, int patch) {
    const unsigned slack = 64;
    unsigned char* packed =
        static_cast<unsigned char*>(malloc(size * 2 + 4096));
    unsigned char* ours = static_cast<unsigned char*>(malloc(size + slack));
    unsigned char* theirs = static_cast<unsigned char*>(malloc(size + slack));
    memset(packed, 0, size * 2 + 4096);
    const unsigned packedSize = Pack(packed, data, size, header);
    if (patch >= 0) {
        packed[0] = static_cast<unsigned char>(patch);
    }
    memset(ours, 0xcd, size + slack);
    memset(theirs, 0xcd, size + slack);
    const int a = nfs::file::HuffDecodeBody_64dca0(packed, ours);
    const int b = Original(packed, theirs);
    int bad = 0;
    char label[96];
    snprintf(label, sizeof label, "%s size %u packed %u type %02x%02x ret",
             what, size, packedSize, packed[0], packed[1]);
    bad += nfs::diff::CompareWords(label, &a, &b, sizeof a);
    snprintf(label, sizeof label, "%s size %u out", what, size);
    bad += nfs::diff::CompareWords(label, ours, theirs, size + slack);
    if (patch < 0 && memcmp(ours, data, size) != 0) {
        printf("    %s size %u: roundtrip differs\n", what, size);
        ++bad;
    }
    free(packed);
    free(ours);
    free(theirs);
    return bad;
}

int HuffDecodeCase() {
    int bad = 0;
    int cases = 0;
    const unsigned sizes[] = {1, 2, 3, 7, 16, 100, 255, 256, 257, 1000,
                              4097, 20000, 70001};
    for (unsigned s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        const unsigned size = sizes[s];
        unsigned char* data = static_cast<unsigned char*>(malloc(size));
        for (int kind = 0; kind < 7; ++kind) {
            for (unsigned i = 0; i < size; ++i) {
                switch (kind) {
                case 0: data[i] = static_cast<unsigned char>(Next()); break;
                case 1: data[i] = "the quick brown fox "[i % 20]; break;
                case 2: data[i] = 0x41; break;
                case 3: data[i] = (Next() % 7 == 0)
                                      ? static_cast<unsigned char>(Next())
                                      : static_cast<unsigned char>(i >> 5);
                    break;
                case 4: data[i] = static_cast<unsigned char>(i); break;
                case 5: {   // skewed: long codes past eight bits
                    unsigned r = Next() & 0xffff;
                    unsigned char v = 0;
                    while (r & 1) { ++v; r >>= 1; }
                    data[i] = static_cast<unsigned char>(v * 13);
                    break;
                }
                default: data[i] = static_cast<unsigned char>(
                             (Next() & 0x3f) == 0 ? Next() : 0);
                    break;
                }
            }
            char what[32];
            snprintf(what, sizeof what, "kind %d", kind);
            bad += One(what, data, size, size, -1);
            bad += One(what, data, size, size + 3, -1);         // 0x31fb
            bad += One(what, data, size, 0x1000000u + 5, -1);   // 0xb1fb
            bad += One(what, data, size, size, 0x32);           // delta
            bad += One(what, data, size, size, 0x34);           // delta 2
            cases += 5;
        }
        free(data);
    }
    printf("    разборов: %d\n", cases);
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0064dca0, "HuffDecode_64dca0", HuffDecodeCase);

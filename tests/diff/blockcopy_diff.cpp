#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разбор для шести копий и заливок блока из memory/platformblocks2.cpp:
// MMX (0x007F129D, 0x007F1387), MMX с movntq (0x007F143B, 0x007F15D1) и
// SSE с movntps (0x007F1685, 0x007F1791). Состояния игры тела не читают.
//
// Сверяется окно приёмника с запасом по 64 байта с обеих сторон (запас
// заполнен одним и тем же шумом у обеих сторон, так что лишняя или
// недостающая запись видна), ответ (курсор приёмника, как смещение от
// начала окна) и слово тегов сопроцессора после вызова: `emms` у MMX-тел
// оставляет его 0xFFFF, пропущенный `emms` -- нет.
//
// Входы: сдвиг приёмника 0..31 от 64-кратного адреса (все ветви головы, в
// том числе адреса, где старшие биты маски есть, а младших нет), сдвиг
// источника 0..15 выборочно (источник без выравнивания), длины 0..300 и
// большие (1000, 4109, 65543); источник и приёмник не перекрываются. Узоры
// заливки: 0, 0xFFFFFFFF, 0x12345678, 0x80000001, сигнальное не-число
// 0x7F800001, тихое 0xFFC00000 и денормаль 0x00000001 -- у SSE-заливки
// узор проходит `movss`/`shufps`, и все четыре байта обязаны дойти как
// есть.

namespace nfs::memory {
void* CopyMmx_7f129d(void*, const void*, unsigned);
void* FillMmx_7f1387(void*, unsigned, unsigned);
void* CopyStreamMmx_7f143b(void*, const void*, unsigned);
void* FillStreamMmx_7f15d1(void*, unsigned, unsigned);
void* CopySse_7f1685(void*, const void*, unsigned);
void* FillSse_7f1791(void*, unsigned, unsigned);
}  // namespace nfs::memory

namespace {

using CopyFn = void*(void*, const void*, unsigned);
using FillFn = void*(void*, unsigned, unsigned);

const unsigned kGuard = 64;
const unsigned kLargest = 65543;
const unsigned kWindow = kGuard + 32 + kLargest + kGuard;

alignas(64) unsigned char g_source[16 + kLargest + 64];
alignas(64) unsigned char g_ours[kWindow + 64];
alignas(64) unsigned char g_theirs[kWindow + 64];

unsigned g_seed = 1;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

// Слово тегов из fnstenv; окружение возвращается как было, затем `emms`,
// чтобы следующий разбор начинал с пустого стека.
unsigned short TagWord() {
    unsigned char env[28];
    __asm__ volatile("fnstenv %0" : "=m"(env));
    __asm__ volatile("fldenv %0" : : "m"(env));
    unsigned short tags = 0;
    memcpy(&tags, env + 8, sizeof tags);
    __asm__ volatile("emms");
    return tags;
}

void Guard(unsigned bytes) {
    const unsigned seed = g_seed;
    for (unsigned i = 0; i < bytes; ++i) {
        g_ours[i] = static_cast<unsigned char>(Next());
    }
    g_seed = seed;
    for (unsigned i = 0; i < bytes; ++i) {
        g_theirs[i] = static_cast<unsigned char>(Next());
    }
}

int g_shown = 0;

int Compare(const char* what, unsigned bytes, unsigned ours_end,
            unsigned theirs_end, unsigned short ours_tags,
            unsigned short theirs_tags) {
    int bad = 0;
    if (ours_end != theirs_end) {
        if (g_shown < 12) {
            printf("    %s: ответ оригинал +0x%x   наша +0x%x\n", what,
                   theirs_end, ours_end);
        }
        ++bad;
    }
    if (ours_tags != theirs_tags) {
        if (g_shown < 12) {
            printf("    %s: теги оригинал %04x   наша %04x\n", what,
                   theirs_tags, ours_tags);
        }
        ++bad;
    }
    for (unsigned i = 0; i < bytes; ++i) {
        if (g_ours[i] == g_theirs[i]) {
            continue;
        }
        if (g_shown < 12 && bad < 3) {
            printf("    %s: +0x%05x  оригинал %02x   наша %02x\n", what, i,
                   g_theirs[i], g_ours[i]);
        }
        ++bad;
    }
    if (bad != 0) {
        ++g_shown;
    }
    return bad;
}

const unsigned kLarge[] = {1000, 4109, kLargest};

int RunCopy(const char* name, unsigned address, CopyFn* ours) {
    int bad = 0;
    int cases = 0;
    unsigned tags_seen = 0;
    auto one = [&](unsigned target, unsigned source, unsigned count) {
        const unsigned bytes = kGuard + target + count + kGuard;
        Guard(bytes);
        const unsigned char* const from = g_source + source;
        void* const mine = ours(g_ours + kGuard + target, from, count);
        const unsigned short my_tags = TagWord();
        void* const theirs = ::nfs::OriginalAt<CopyFn>(address)(
            g_theirs + kGuard + target, from, count);
        const unsigned short their_tags = TagWord();
        tags_seen |= their_tags;
        char what[96];
        snprintf(what, sizeof what, "%s[приёмник +%u, источник +%u, %u]",
                 name, target, source, count);
        bad += Compare(what, bytes,
                       static_cast<unsigned>(static_cast<unsigned char*>(
                                                 mine) - g_ours),
                       static_cast<unsigned>(static_cast<unsigned char*>(
                                                 theirs) - g_theirs),
                       my_tags, their_tags);
        ++cases;
    };
    static const unsigned sources[] = {0, 1, 2, 3, 5, 7, 8, 13};
    for (unsigned target = 0; target < 32; ++target) {
        for (unsigned source : sources) {
            for (unsigned count = 0; count <= 300; ++count) {
                one(target, source, count);
            }
        }
        for (unsigned count : kLarge) {
            one(target, 0, count);
            one(target, 3, count);
        }
    }
    printf("    %s: разборов: %d, теги оригинала (ИЛИ): %04x\n", name, cases,
           tags_seen);
    return bad;
}

int RunFill(const char* name, unsigned address, FillFn* ours) {
    int bad = 0;
    int cases = 0;
    unsigned tags_seen = 0;
    auto one = [&](unsigned target, unsigned pattern, unsigned count) {
        const unsigned bytes = kGuard + target + count + kGuard;
        Guard(bytes);
        void* const mine = ours(g_ours + kGuard + target, pattern, count);
        const unsigned short my_tags = TagWord();
        void* const theirs = ::nfs::OriginalAt<FillFn>(address)(
            g_theirs + kGuard + target, pattern, count);
        const unsigned short their_tags = TagWord();
        tags_seen |= their_tags;
        char what[96];
        snprintf(what, sizeof what, "%s[приёмник +%u, узор %08x, %u]", name,
                 target, pattern, count);
        bad += Compare(what, bytes,
                       static_cast<unsigned>(static_cast<unsigned char*>(
                                                 mine) - g_ours),
                       static_cast<unsigned>(static_cast<unsigned char*>(
                                                 theirs) - g_theirs),
                       my_tags, their_tags);
        ++cases;
    };
    static const unsigned patterns[] = {0x00000000u, 0xffffffffu,
                                        0x12345678u, 0x80000001u,
                                        0x7f800001u, 0xffc00000u,
                                        0x00000001u};
    for (unsigned target = 0; target < 32; ++target) {
        for (unsigned pattern : patterns) {
            for (unsigned count = 0; count <= 300; ++count) {
                one(target, pattern, count);
            }
            for (unsigned count : kLarge) {
                one(target, pattern, count);
            }
        }
    }
    printf("    %s: разборов: %d, теги оригинала (ИЛИ): %04x\n", name, cases,
           tags_seen);
    return bad;
}

void Source() {
    for (unsigned i = 0; i < sizeof g_source; ++i) {
        g_source[i] = static_cast<unsigned char>(Next());
    }
}

int CopyMmxCase() {
    Source();
    return RunCopy("CopyMmx_7f129d", 0x007f129du,
                   ::nfs::memory::CopyMmx_7f129d);
}

int FillMmxCase() {
    return RunFill("FillMmx_7f1387", 0x007f1387u,
                   ::nfs::memory::FillMmx_7f1387);
}

int CopyStreamMmxCase() {
    Source();
    return RunCopy("CopyStreamMmx_7f143b", 0x007f143bu,
                   ::nfs::memory::CopyStreamMmx_7f143b);
}

int FillStreamMmxCase() {
    return RunFill("FillStreamMmx_7f15d1", 0x007f15d1u,
                   ::nfs::memory::FillStreamMmx_7f15d1);
}

int CopySseCase() {
    Source();
    return RunCopy("CopySse_7f1685", 0x007f1685u,
                   ::nfs::memory::CopySse_7f1685);
}

int FillSseCase() {
    return RunFill("FillSse_7f1791", 0x007f1791u,
                   ::nfs::memory::FillSse_7f1791);
}

}  // namespace

NFS_DIFF_CASE(0x007f129d, "CopyMmx", CopyMmxCase);
NFS_DIFF_CASE(0x007f1387, "FillMmx", FillMmxCase);
NFS_DIFF_CASE(0x007f143b, "CopyStreamMmx", CopyStreamMmxCase);
NFS_DIFF_CASE(0x007f15d1, "FillStreamMmx", FillStreamMmxCase);
NFS_DIFF_CASE(0x007f1685, "CopySse", CopySseCase);
NFS_DIFF_CASE(0x007f1791, "FillSse", FillSseCase);

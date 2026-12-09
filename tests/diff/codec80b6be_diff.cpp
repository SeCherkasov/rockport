#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разбор для MMX-двойника полосового фильтра 0x0080B6BE
// (video/bandfiltermmx.cpp). Тело читает кадр, пишет кадр и прибавляет
// активность к словам [context+0x28]; из состояния игры читает только
// указатель 0x009C67EC на таблицу пределов коррекции -- стенд кладёт туда
// свою таблицу и возвращает прежнее слово после каждого вызова.
//
// Сверяется вся рабочая область: кадр-источник, кадр-приёмник (полоса
// выше, куда пишет вертикальный проход, входит в неё), суммы активности.
// Входы: гладкий кадр с малым шумом (плоская ветвь -- сглаживание), шум во
// всю ширину (коррекция), полосы из 0 и 255 (насыщение `packuswb`,
// `paddusb`), ступени по краю блока; q -- малые, средние, больше 255 и
// отрицательные (насыщение `packuswb` в разводке порога); предел коррекции
// -- малый, большой, 0x8000 и отрицательный (`psubsw`, `psubusw`);
// first/count -- пустой диапазон, один блок (без вертикального прохода) и
// несколько; источник отдельно и на месте.
//
// Тело выходит без `emms`; после каждого вызова стенд делает его сам.

namespace nfs::video {
void FilterBandMmx_80b6be(void*, const unsigned char*, unsigned char*, int,
                          unsigned, unsigned, const int*);
}  // namespace nfs::video

namespace {

const int kStride = 96;
const unsigned kArena = 0x6000;
const unsigned kSource = 0x0100;  // 40 строк по kStride
const unsigned kTarget = 0x1100;  // 40 строк по kStride
const unsigned kContext = 0x2100;
const unsigned kSums = 0x2200;     // 32 слова
const unsigned kThresholds = 0x2300;
const unsigned kLimits = 0x2400;
const unsigned kRows = 40;

unsigned g_seed = 1;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

unsigned char Pixel(int pattern, int x, int y) {
    switch (pattern) {
    case 0:  // гладкий, шум +-2
        return static_cast<unsigned char>(100 + x / 3 + y / 4 +
                                          static_cast<int>(Next() % 5) - 2);
    case 1:  // шум во всю ширину
        return static_cast<unsigned char>(Next());
    case 2:  // полосы 0/255
        return ((x / 3 + y / 2) & 1) ? 0xff : 0x00;
    case 3:  // ступени по краям блоков 8x8, внутри почти ровно
        return static_cast<unsigned char>(40 + ((x / 8 + y / 8) & 3) * 9 +
                                          static_cast<int>(Next() % 3));
    default:  // смесь: ровно у тёмного и у светлого края
        return static_cast<unsigned char>(((x / 8) & 1) ? 250 + Next() % 6
                                                        : Next() % 6);
    }
}

void Fill(unsigned char* arena, int pattern, int q, int limit) {
    memset(arena, 0x5a, kArena);
    for (unsigned y = 0; y < kRows; ++y) {
        for (int x = 0; x < kStride; ++x) {
            arena[kSource + y * kStride + x] =
                Pixel(pattern, x, static_cast<int>(y));
            arena[kTarget + y * kStride + x] =
                Pixel(pattern == 1 ? 0 : pattern, x, static_cast<int>(y));
        }
    }
    int* const sums = reinterpret_cast<int*>(arena + kSums);
    for (int i = 0; i < 32; ++i) {
        sums[i] = static_cast<int>(Next() % 1000);
    }
    int* const thresholds = reinterpret_cast<int*>(arena + kThresholds);
    int* const limits = reinterpret_cast<int*>(arena + kLimits);
    for (int i = 0; i < 64; ++i) {
        thresholds[i] = static_cast<int>(Next());
        limits[i] = static_cast<int>(Next());
    }
    thresholds[5] = q;
    limits[5] = limit;
    unsigned char* const context = arena + kContext;
    const int level = 5;
    memcpy(context + 0xc, &level, sizeof level);
    const unsigned sums_at = reinterpret_cast<unsigned>(sums);
    memcpy(context + 0x28, &sums_at, sizeof sums_at);
}

int Compare(const char* what, const unsigned char* ours,
            const unsigned char* theirs) {
    int bad = 0;
    for (unsigned i = 0; i < kArena; i += 4) {
        if (memcmp(ours + i, theirs + i, 4) == 0) {
            continue;
        }
        if (bad < 4) {
            unsigned a = 0;
            unsigned b = 0;
            memcpy(&a, ours + i, 4);
            memcpy(&b, theirs + i, 4);
            if (bad == 0) {
                printf("    %s:\n", what);
            }
            printf("      +0x%04x  оригинал %08x   наша %08x\n", i, b, a);
        }
        ++bad;
    }
    if (bad > 4) {
        printf("      ... всего слов: %d\n", bad);
    }
    return bad;
}

unsigned g_changed_outer = 0;  // байты строк 1..3 и 6..8 от края
unsigned g_changed_edge = 0;   // байты строк 4 и 5

int Run(int pattern, int q, int limit, unsigned first, unsigned count,
        bool in_place) {
    using Fn = void(void*, const unsigned char*, unsigned char*, int,
                    unsigned, unsigned, const int*);
    alignas(16) static unsigned char ours[kArena];
    alignas(16) static unsigned char theirs[kArena];
    alignas(16) static unsigned char before[kArena];
    const unsigned seed = g_seed;
    Fill(ours, pattern, q, limit);
    g_seed = seed;
    Fill(theirs, pattern, q, limit);
    memcpy(before, theirs, kArena);

    const int** const table = reinterpret_cast<const int**>(0x009c67ecu);
    const int* const saved = *table;
    const int x = 16;
    const int y = 16;
    auto call = [&](unsigned char* a, bool original) {
        *table = reinterpret_cast<const int*>(a + kLimits);
        unsigned char* const target = a + kTarget + y * kStride + x;
        const unsigned char* const source =
            in_place ? target : a + kSource + y * kStride + x;
        (original ? ::nfs::OriginalAt<Fn>(0x0080b6beu)
                  : ::nfs::video::FilterBandMmx_80b6be)(
            a + kContext, source, target, kStride, count, first,
            reinterpret_cast<const int*>(a + kThresholds));
        __asm__ volatile("emms");
        *table = saved;
        // Указатель на суммы у каждой копии свой; тело его не пишет.
        memset(a + kContext + 0x28, 0, 4);
    };
    call(ours, false);
    call(theirs, true);

    for (int row = -8; row < 4; ++row) {
        for (int column = -8; column < 64; ++column) {
            const unsigned at = kTarget + (y + row) * kStride + x + column;
            if (before[at] == theirs[at]) {
                continue;
            }
            const int r = ((row % 8) + 8) % 8;
            const int c = ((column % 8) + 8) % 8;
            if (r == 7 || r == 0 || c == 7 || c == 0) {
                ++g_changed_edge;
            } else {
                ++g_changed_outer;
            }
        }
    }

    char what[128];
    snprintf(what, sizeof what,
             "FilterBandMmx_80b6be[узор %d, q %d, предел %d, first %u, "
             "count %u%s]",
             pattern, q, limit, first, count, in_place ? ", на месте" : "");
    return Compare(what, ours, theirs);
}

int BandCase() {
    static const int qs[] = {4, 24, 60, 200, 300, 0x12345, -7};
    static const int limits[] = {2, 12, 40, 0x7fff, 0x8000, -3, 0x10005};
    struct Range {
        unsigned first;
        unsigned count;
    };
    static const Range ranges[] = {{0, 0}, {3, 1}, {0, 4}, {2, 5}};
    int bad = 0;
    int cases = 0;
    for (int pattern = 0; pattern < 5; ++pattern) {
        for (int q : qs) {
            for (int limit : limits) {
                for (const Range& range : ranges) {
                    for (int place = 0; place < 2; ++place) {
                        bad += Run(pattern, q, limit, range.first,
                                   range.count, place != 0);
                        ++cases;
                    }
                }
            }
        }
    }
    printf("    FilterBandMmx_80b6be: разборов: %d\n", cases);
    printf("    изменено байт у края: %u, внутри (плоская ветвь): %u\n",
           g_changed_edge, g_changed_outer);
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0080b6be, "FilterBandMmx", BandCase);

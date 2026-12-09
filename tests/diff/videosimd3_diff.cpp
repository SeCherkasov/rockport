#include <stdio.h>
#include <string.h>

#include <initializer_list>

#include "case.h"
#include "core/original.h"

// Разборы для третьей партии MMX-ядер: video/edgefiltersimd2.cpp
// (0x008147BD), video/inversetransformmmx.cpp (0x008158F9, 0x008148F7,
// 0x0081523D, 0x0081594E, 0x0081603F, 0x00816449) и video/cpufeatures2.cpp
// (0x008167E3). Сверяется вся рабочая область целиком: кадр, слова
// коэффициентов, множители и выход.
//
// Входы: пилообразный узор кадра, шум и полосы из 0 и 255 (насыщение
// `packuswb`); слова во всю ширину, мелкие со знаком и края 0x7FFF/0x8000
// (насыщение `paddsw`/`psubsw`). Таблицу 0x009C6480, которую читают
// обратные преобразования, стенд ставит сам, общей для обеих сторон, в
// трёх видах: как её заполняет 0x00806637 (маски слов 0..3, строки
// множителей из 0x0090B418, восьмёрки), шум во всех словах и края
// 0x7FFF/0x8000 с масками через одну.
//
// MMX-ядра выходят без `emms`; после каждого вызова стенд делает его сам.
// Файл кладётся в tests/diff/, три исходника -- в DIFF_OURS.

namespace nfs::video {
void FilterRowEdgeTable_8147bd(const void*, unsigned char*, int,
                               const unsigned char*);
void TransformDc_8158f9(const short*, const short*, unsigned*);
void InverseTransformReordered8_8148f7(const short*, const short*, short*);
void InverseTransformReordered4_81523d(const short*, const short*, short*);
void InverseTransform8_81594e(const short*, const short*, short*);
void InverseTransform4_81603f(const short*, const short*, short*);
void InverseTransform2_816449(const short*, short*);
int ProbeSse2Instruction_8167e3();
}  // namespace nfs::video

namespace {

namespace v = ::nfs::video;

const int kPitch = 64;
const unsigned kArena = 0x2000;
const unsigned kFrame = 0x0400;    // 16 строк по kPitch
const unsigned kOut = 0x0c00;      // выход, 0x80 байт и запас
const unsigned kWords = 0x1000;    // 64 слова коэффициентов
const unsigned kWords2 = 0x1100;   // 64 множителя
const unsigned kContext = 0x1200;  // запись контекста (не читается)
const unsigned kTable = 0x1300;    // таблица фильтра краёв

const unsigned kTransformTable = 0x009c6480u;

unsigned g_seed = 1;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

// Узор кадра: 0 -- пила, 1 -- шум, 2 -- полосы из 0 и 255. Слова: 0 --
// во всю ширину, 1 -- мелкие со знаком, 2 -- края.
void Fill(unsigned char* arena, int pattern, int words) {
    memset(arena, 0x5a, kArena);
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < kPitch; ++x) {
            unsigned char value;
            switch (pattern) {
            case 0:
                value = static_cast<unsigned char>(x * 37 + y * 101 +
                                                   (x ^ y) * 13);
                break;
            case 1:
                value = static_cast<unsigned char>(Next());
                break;
            default:
                value = ((x / 3 + y / 2) & 1) ? 0xff : 0x00;
                break;
            }
            arena[kFrame + y * kPitch + x] = value;
        }
    }
    short* const w = reinterpret_cast<short*>(arena + kWords);
    short* const w2 = reinterpret_cast<short*>(arena + kWords2);
    for (int i = 0; i < 0x40; ++i) {
        switch (words) {
        case 0:
            w[i] = static_cast<short>(Next());
            w2[i] = static_cast<short>(Next());
            break;
        case 1:
            w[i] = static_cast<short>(static_cast<int>(Next() % 601) - 300);
            w2[i] = static_cast<short>(static_cast<int>(Next() % 33) - 8);
            break;
        default:
            w[i] = (i & 1) ? 0x7fff : static_cast<short>(0x8000);
            w2[i] = (i & 2) ? -1 : 0x7fff;
            break;
        }
    }
    // Нулевой первый коэффициент -- путь очистки у 0x008158F9.
    if (pattern == 2 && words != 2) {
        w[0] = 0;
    }
}

// Таблица 0x009C6480: 0 -- как 0x00806637, 1 -- шум, 2 -- края.
void SetTable(int set) {
    unsigned short* const t =
        reinterpret_cast<unsigned short*>(kTransformTable);
    const unsigned short* const factors =
        reinterpret_cast<const unsigned short*>(0x0090b418u);
    for (int i = 0; i < 0x30; ++i) {
        t[i] = 0;
    }
    switch (set) {
    case 0:
        t[0x00] = t[0x05] = t[0x0a] = t[0x0f] = 0xffff;
        for (int row = 0; row < 7; ++row) {
            for (int k = 0; k < 4; ++k) {
                t[0x10 + row * 4 + k] = factors[row];
            }
        }
        for (int k = 0; k < 4; ++k) {
            t[0x2c + k] = 8;
        }
        break;
    case 1:
        for (int i = 0; i < 0x30; ++i) {
            t[i] = static_cast<unsigned short>(Next());
        }
        break;
    default:
        for (int i = 0; i < 0x30; ++i) {
            t[i] = (i < 0x10) ? ((i & 1) ? 0xffff : 0)
                              : ((i & 1) ? 0x7fff : 0x8000);
        }
        break;
    }
}

unsigned char* Base(unsigned char* arena) {
    return arena + kFrame + 4 * kPitch + 16;
}

// Прогнать одно тело обеими сторонами на одинаковых копиях области.
template <class Call>
int Run(const char* name, int pattern, int words, int set, Call call) {
    alignas(16) static unsigned char ours[kArena];
    alignas(16) static unsigned char theirs[kArena];
    SetTable(set);
    const unsigned seed = g_seed;
    Fill(ours, pattern, words);
    g_seed = seed;
    Fill(theirs, pattern, words);
    call(ours, false);
    __asm__ volatile("emms");
    call(theirs, true);
    __asm__ volatile("emms");
    char what[128];
    snprintf(what, sizeof(what), "%s[узор %d, слова %d, таблица %d]", name,
             pattern, words, set);
    return ::nfs::diff::CompareWords(what, ours, theirs, kArena);
}

template <class Call>
int RunAll(const char* name, Call call) {
    int bad = 0;
    int cases = 0;
    for (int pattern = 0; pattern < 3; ++pattern) {
        for (int words = 0; words < 3; ++words) {
            for (int set = 0; set < 3; ++set) {
                bad += Run(name, pattern, words, set, call);
                ++cases;
            }
        }
    }
    printf("    %s: разборов: %d\n", name, cases);
    return bad;
}

short* Words(unsigned char* a) {
    return reinterpret_cast<short*>(a + kWords);
}
short* Words2(unsigned char* a) {
    return reinterpret_cast<short*>(a + kWords2);
}

const int kLimits[] = {0, 1, 3, 10, 0x7f, 0x1234, -1, 0x7fff};

int EdgeCase() {
    int bad = 0;
    using Row = void(const void*, unsigned char*, int, const unsigned char*);
    for (int limit : kLimits) {
        for (int stride : {kPitch, -kPitch}) {
            bad += RunAll("FilterRowEdgeTable_8147bd",
                          [&](unsigned char* a, bool o) {
                              // Как 0x0081455F: предел, единицы, четвёрки.
                              unsigned* const t =
                                  reinterpret_cast<unsigned*>(a + kTable);
                              t[0] = t[1] =
                                  static_cast<unsigned>(limit) * 0x10001u;
                              t[2] = t[3] = 0x10001u;
                              t[4] = t[5] = 0x40004u;
                              (o ? ::nfs::OriginalAt<Row>(0x008147bdu)
                                 : v::FilterRowEdgeTable_8147bd)(
                                  a + kContext, Base(a) + kPitch * 4, stride,
                                  a + kTable);
                          });
        }
    }
    return bad;
}

int TransformCase() {
    int bad = 0;
    using Dc = void(const short*, const short*, unsigned*);
    bad += RunAll("TransformDc_8158f9", [&](unsigned char* a, bool o) {
        (o ? ::nfs::OriginalAt<Dc>(0x008158f9u) : v::TransformDc_8158f9)(
            Words(a), Words2(a), reinterpret_cast<unsigned*>(a + kOut));
    });
    using Fn = void(const short*, const short*, short*);
    struct Entry {
        const char* name;
        unsigned address;
        Fn* ours;
    };
    const Entry entries[] = {
        {"InverseTransformReordered8_8148f7", 0x008148f7u,
         v::InverseTransformReordered8_8148f7},
        {"InverseTransformReordered4_81523d", 0x0081523du,
         v::InverseTransformReordered4_81523d},
        {"InverseTransform8_81594e", 0x0081594eu,
         v::InverseTransform8_81594e},
        {"InverseTransform4_81603f", 0x0081603fu,
         v::InverseTransform4_81603f},
    };
    for (const Entry& e : entries) {
        bad += RunAll(e.name, [&](unsigned char* a, bool o) {
            (o ? ::nfs::OriginalAt<Fn>(e.address) : e.ours)(
                Words(a), Words2(a), reinterpret_cast<short*>(a + kOut));
        });
    }
    using Two = void(const short*, short*);
    bad += RunAll("InverseTransform2_816449", [&](unsigned char* a, bool o) {
        (o ? ::nfs::OriginalAt<Two>(0x00816449u)
           : v::InverseTransform2_816449)(Words(a),
                                          reinterpret_cast<short*>(a + kOut));
    });
    return bad;
}

int ProbeCase() {
    using Fn = int();
    const int ours = v::ProbeSse2Instruction_8167e3();
    const int theirs = ::nfs::OriginalAt<Fn>(0x008167e3u)();
    printf("    ProbeSse2Instruction_8167e3: разборов: 1\n");
    return ::nfs::diff::CompareWords("ProbeSse2Instruction_8167e3", &ours,
                                     &theirs, sizeof(ours));
}

}  // namespace

NFS_DIFF_CASE(0x008147bd, "EdgeFilterSimd2", EdgeCase);
NFS_DIFF_CASE(0x008148f7, "InverseTransformMmx", TransformCase);
NFS_DIFF_CASE(0x008167e3, "ProbeSse2Instruction", ProbeCase);

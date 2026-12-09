#include <stdio.h>
#include <string.h>

#include <initializer_list>

#include "case.h"
#include "core/original.h"

// Разборы для второй партии MMX/SSE-ядер: video/colourrows2.cpp,
// video/rowfilter2.cpp, video/columnscalersimd.cpp, video/edgefiltersimd.cpp,
// video/predictsimd2.cpp, video/inversetransformsse2.cpp,
// audio/scaleaccumulatesse.cpp, audio/resamplecubicsse.cpp. Каждое ядро
// считает блок из блока; сверяется вся рабочая область целиком (кадр,
// выход, слова, веса, числа), а у ресэмплера ещё и его рабочие глобали
// 0x0090C820..0x0090C86F: тело после вызова копирует их в область.
//
// Входы: пилообразный узор кадра, шум и полосы из 0 и 255 (насыщение
// `packuswb`/`paddusb`/`paddsw` срабатывает); слова во всю ширину, мелкие
// со знаком и края 0x7FFF/0x8000 (насыщение `paddsw`/`psubsw` в обратном
// преобразовании); числа — неудобные десятичные доли, шум и особые
// значения (-0.0, денормали, большие). Глобали, которые читают ядра
// (0x009BEE08, 0x009BDDE0, 0x009BDDE8, 0x009BEE00, таблицы 0x00908648,
// 0x00908E48, 0x00909648 и указатель 0x009C67EC), стенд ставит сам, общими
// для обеих сторон.
//
// MMX-ядра выходят без `emms`; после каждого вызова стенд делает его сам.
// Файл кладётся в tests/diff/, восемь исходников — в DIFF_OURS.

namespace nfs::video {
void ConvertRow16_7f9227(const unsigned char*, const unsigned char*,
                         const unsigned char*, unsigned char*,
                         const unsigned char*);
void ConvertRowDoubled16_7f92cd(const unsigned char*, const unsigned char*,
                                const unsigned char*, unsigned char*,
                                const unsigned char*);
void EmitRow16_7f939e(const unsigned char*, unsigned char*,
                      const unsigned char*);
void BlendRow16_7f9420(const unsigned char*, const unsigned char*,
                       unsigned char*, const unsigned char*);
void FilterRows_80f601(const unsigned char*, unsigned char*, unsigned, int,
                       int);
void StretchColumns_8134c0(unsigned char*, int, int);
void StretchColumns_813626(unsigned char*, int, int);
void StretchColumns_813746(unsigned char*, int, int);
void StretchColumns_8138b4(unsigned char*, int, int);
void FilterRowEdge_813db1(const void*, unsigned char*, int);
void FilterColumnEdge_814596(const void*, unsigned char*, int,
                             unsigned char*);
void FilterAcross4_81788d(const unsigned char*, unsigned char*, int, int, int,
                          int, const short*);
void FilterDown4_817960(const unsigned char*, unsigned char*, int, int, int,
                        int, const short*);
void FilterAcross4_817a24(const unsigned char*, unsigned char*, int, int, int,
                          int, const short*);
void FilterDown4_817af7(const unsigned char*, unsigned char*, int, int, int,
                        int, const short*);
void InverseTransform8_8188ce(const short*, const short*, short*);
void InverseTransform4_818dc7(const short*, const short*, short*);
}  // namespace nfs::video

namespace nfs::audio {
void ScaleAndAccumulate_825270(int, float, const float*, float*);
void ResampleCubic_8274f0(int, const float*, float*, int*, unsigned*,
                          unsigned, unsigned);
}  // namespace nfs::audio

namespace {

namespace v = ::nfs::video;
namespace au = ::nfs::audio;

const int kPitch = 64;
const unsigned kArena = 0x4000;
// Области рабочей памяти.
const unsigned kFrame = 0x0400;    // 48 строк по kPitch
const unsigned kOut = 0x1800;      // выход, до 0x400 байт
const unsigned kWords = 0x2000;    // 64 слова коэффициентов
const unsigned kWords2 = 0x2100;   // второй блок слов (множители)
const unsigned kContext = 0x2200;  // запись контекста фильтра краёв
const unsigned kWeights = 0x3000;  // строки весов, выровнены на 16
const unsigned kTable = 0x3100;    // таблица 0x0081455F и её черновик
const unsigned kGlobals = 0x3200;  // копия глобалей ресэмплера
const unsigned kFloats = 0x3400;   // 512 чисел
const unsigned kFloatCount = 0x200;

unsigned g_seed = 1;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

float FloatOf(unsigned bits) {
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

// Узор кадра: 0 -- пила, 1 -- шум, 2 -- полосы из 0 и 255.
void Fill(unsigned char* arena, int pattern, int words, int weights) {
    memset(arena, 0x5a, kArena);
    for (int y = 0; y < 48; ++y) {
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
        case 0:  // во всю ширину
            w[i] = static_cast<short>(Next());
            w2[i] = static_cast<short>(Next());
            break;
        case 1:  // мелкие, со знаком
            w[i] = static_cast<short>(static_cast<int>(Next() % 601) - 300);
            w2[i] = static_cast<short>(static_cast<int>(Next() % 33) - 8);
            break;
        default:  // края
            w[i] = (i & 1) ? 0x7fff : static_cast<short>(0x8000);
            w2[i] = (i & 2) ? -1 : 0x7fff;
            break;
        }
    }
    short* const q = reinterpret_cast<short*>(arena + kWeights);
    for (int i = 0; i < 0x40; ++i) {
        switch (weights) {
        case 0:
            q[i] = static_cast<short>(static_cast<int>(Next() % 257) - 64);
            break;
        case 1:
            q[i] = static_cast<short>(Next());
            break;
        default:
            q[i] = static_cast<short>(0x100 + (Next() & 0x3ff));
            break;
        }
    }
    float* const f = reinterpret_cast<float*>(arena + kFloats);
    for (unsigned i = 0; i < kFloatCount; ++i) {
        switch (pattern) {
        case 0:  // неудобные десятичные доли
            f[i] = static_cast<float>(i) * 0.1f - 3.3f;
            break;
        case 1:
            f[i] = static_cast<float>(static_cast<int>(Next() % 20001) -
                                      10000) *
                   0.0007f;
            break;
        default: {  // особые значения
            static const unsigned kSpecial[] = {
                0x80000000u, 0x00000001u, 0x007fffffu, 0x7f000000u,
                0xff000000u, 0x3dcccccdu, 0x00800000u, 0x3f800001u};
            f[i] = (i & 1) ? FloatOf(kSpecial[(i >> 1) & 7])
                           : static_cast<float>(i) * -0.3f;
            break;
        }
        }
    }
}

unsigned char* Base(unsigned char* arena) {
    return arena + kFrame + 16 * kPitch + 16;
}

// Прогнать одно тело обеими сторонами на одинаковых копиях области.
template <class Call>
int Run(const char* name, int pattern, int words, int weights, Call call) {
    alignas(16) static unsigned char ours[kArena];
    alignas(16) static unsigned char theirs[kArena];
    const unsigned seed = g_seed;
    Fill(ours, pattern, words, weights);
    g_seed = seed;
    Fill(theirs, pattern, words, weights);
    call(ours, false);
    __asm__ volatile("emms");
    call(theirs, true);
    __asm__ volatile("emms");
    char what[128];
    snprintf(what, sizeof(what), "%s[узор %d, слова %d, веса %d]", name,
             pattern, words, weights);
    return ::nfs::diff::CompareWords(what, ours, theirs, kArena);
}

template <class Call>
int RunAll(const char* name, Call call) {
    int bad = 0;
    int cases = 0;
    for (int pattern = 0; pattern < 3; ++pattern) {
        for (int words = 0; words < 3; ++words) {
            for (int weights = 0; weights < 3; ++weights) {
                bad += Run(name, pattern, words, weights, call);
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
float* Floats(unsigned char* a) {
    return reinterpret_cast<float*>(a + kFloats);
}

void PutQuad(unsigned address, unsigned low, unsigned high) {
    reinterpret_cast<unsigned*>(address)[0] = low;
    reinterpret_cast<unsigned*>(address)[1] = high;
}

// Рабочий цвет, маски и веса упаковки; три набора: шум, типичная упаковка
// 5-6-5 (маски 0xF8/0xFC по словам) и все единицы.
void SetColour(int set) {
    unsigned local = 0x1234u + static_cast<unsigned>(set) * 77u;
    auto next = [&local]() {
        local = local * 1664525u + 1013904223u;
        return local;
    };
    switch (set) {
    case 0:
        PutQuad(0x009bee08u, next(), next());
        PutQuad(0x009bdde0u, next(), next());
        PutQuad(0x009bdde8u, next(), next());
        PutQuad(0x009bee00u, next(), next());
        break;
    case 1:
        PutQuad(0x009bee08u, 0x04020402u, 0x00040204u);
        PutQuad(0x009bdde0u, 0x00f800f8u, 0x00f800f8u);
        PutQuad(0x009bdde8u, 0x20000004u, 0x20000004u);
        PutQuad(0x009bee00u, 0x0000fc00u, 0x0000fc00u);
        break;
    default:
        PutQuad(0x009bee08u, 0xffffffffu, 0x80808080u);
        PutQuad(0x009bdde0u, 0xffffffffu, 0xffffffffu);
        PutQuad(0x009bdde8u, 0x7fff8000u, 0xffff0001u);
        PutQuad(0x009bee00u, 0xffffffffu, 0xffffffffu);
        break;
    }
    // Таблицы яркости и цветности: 256 строк по четыре слова каждая.
    for (unsigned address : {0x00908648u, 0x00908e48u, 0x00909648u}) {
        unsigned short* const t = reinterpret_cast<unsigned short*>(address);
        for (unsigned i = 0; i < 0x400; ++i) {
            t[i] = static_cast<unsigned short>(
                set == 1 ? (next() % 0x200) - 0x80 : next() >> 7);
        }
    }
}

int ColourCase() {
    int bad = 0;
    using Row = void(const unsigned char*, const unsigned char*,
                     const unsigned char*, unsigned char*,
                     const unsigned char*);
    for (int set = 0; set < 3; ++set) {
        SetColour(set);
        for (int n : {1, 2, 7, 16}) {
            bad += RunAll("ConvertRow16_7f9227",
                          [&](unsigned char* a, bool o) {
                              (o ? ::nfs::OriginalAt<Row>(0x007f9227u)
                                 : v::ConvertRow16_7f9227)(
                                  Base(a), Base(a) + kPitch,
                                  Base(a) + kPitch * 2 + 3, a + kOut,
                                  a + kOut + n * 4);
                          });
            bad += RunAll("ConvertRowDoubled16_7f92cd",
                          [&](unsigned char* a, bool o) {
                              (o ? ::nfs::OriginalAt<Row>(0x007f92cdu)
                                 : v::ConvertRowDoubled16_7f92cd)(
                                  Base(a), Base(a) + kPitch,
                                  Base(a) + kPitch * 2 + 3, a + kOut,
                                  a + kOut + n * 8);
                          });
            using Emit = void(const unsigned char*, unsigned char*,
                              const unsigned char*);
            bad += RunAll("EmitRow16_7f939e",
                          [&](unsigned char* a, bool o) {
                              (o ? ::nfs::OriginalAt<Emit>(0x007f939eu)
                                 : v::EmitRow16_7f939e)(Base(a) + 1, a + kOut,
                                                        a + kOut + n * 4);
                          });
            using Blend = void(const unsigned char*, const unsigned char*,
                               unsigned char*, const unsigned char*);
            bad += RunAll("BlendRow16_7f9420",
                          [&](unsigned char* a, bool o) {
                              (o ? ::nfs::OriginalAt<Blend>(0x007f9420u)
                                 : v::BlendRow16_7f9420)(
                                  Base(a), Base(a) + kPitch + 2, a + kOut,
                                  a + kOut + n * 4);
                          });
        }
    }
    return bad;
}

int RowFilterCase() {
    int bad = 0;
    using Fn = void(const unsigned char*, unsigned char*, unsigned, int, int);
    for (unsigned width : {1u, 8u, 9u, 16u, 21u, 40u}) {
        for (int rows : {1, 2, 3, 6}) {
            bad += RunAll("FilterRows_80f601",
                          [&](unsigned char* a, bool o) {
                              (o ? ::nfs::OriginalAt<Fn>(0x0080f601u)
                                 : v::FilterRows_80f601)(
                                  Base(a) - 3, a + kOut + 1, width, rows,
                                  kPitch);
                          });
        }
    }
    return bad;
}

int ColumnCase() {
    int bad = 0;
    using Fn = void(unsigned char*, int, int);
    struct Entry {
        const char* name;
        unsigned address;
        Fn* ours;
    };
    const Entry entries[] = {
        {"StretchColumns_8134c0", 0x008134c0u, v::StretchColumns_8134c0},
        {"StretchColumns_813626", 0x00813626u, v::StretchColumns_813626},
        {"StretchColumns_813746", 0x00813746u, v::StretchColumns_813746},
        {"StretchColumns_8138b4", 0x008138b4u, v::StretchColumns_8138b4},
    };
    for (const Entry& e : entries) {
        for (int width : {1, 8, 9, 16, 24, 33}) {
            bad += RunAll(e.name, [&](unsigned char* a, bool o) {
                (o ? ::nfs::OriginalAt<Fn>(e.address) : e.ours)(
                    Base(a) + 1, kPitch, width);
            });
        }
    }
    return bad;
}

// Пределы фильтра краёв: ноль, мелкие, крупные, отрицательный.
const int kLimits[] = {0, 1, 3, 10, 0x7f, 0x1234, -1, 0x7fff};

int EdgeCase() {
    int bad = 0;
    const int* const previous = *reinterpret_cast<const int**>(0x009c67ecu);
    *reinterpret_cast<const int**>(0x009c67ecu) = kLimits;
    using Row = void(const void*, unsigned char*, int);
    for (int index = 0; index < 8; ++index) {
        bad += RunAll("FilterRowEdge_813db1",
                      [&](unsigned char* a, bool o) {
                          *reinterpret_cast<int*>(a + kContext + 0xc) = index;
                          (o ? ::nfs::OriginalAt<Row>(0x00813db1u)
                             : v::FilterRowEdge_813db1)(
                              a + kContext, Base(a) + kPitch * 2, kPitch);
                      });
    }
    *reinterpret_cast<const int**>(0x009c67ecu) = previous;
    using Column = void(const void*, unsigned char*, int, unsigned char*);
    for (int limit : kLimits) {
        bad += RunAll("FilterColumnEdge_814596",
                      [&](unsigned char* a, bool o) {
                          // Как 0x0081455F: предел, единицы, четвёрки.
                          unsigned* const t =
                              reinterpret_cast<unsigned*>(a + kTable);
                          t[0] = t[1] = static_cast<unsigned>(limit) * 0x10001u;
                          t[2] = t[3] = 0x10001u;
                          t[4] = t[5] = 0x40004u;
                          (o ? ::nfs::OriginalAt<Column>(0x00814596u)
                             : v::FilterColumnEdge_814596)(
                              a + kContext, Base(a) - 1, kPitch, a + kTable);
                      });
    }
    return bad;
}

int PredictCase() {
    int bad = 0;
    using Fn = void(const unsigned char*, unsigned char*, int, int, int, int,
                    const short*);
    struct Entry {
        const char* name;
        unsigned address;
        Fn* ours;
    };
    const Entry entries[] = {
        {"FilterAcross4_81788d", 0x0081788du, v::FilterAcross4_81788d},
        {"FilterDown4_817960", 0x00817960u, v::FilterDown4_817960},
        {"FilterAcross4_817a24", 0x00817a24u, v::FilterAcross4_817a24},
        {"FilterDown4_817af7", 0x00817af7u, v::FilterDown4_817af7},
    };
    for (const Entry& e : entries) {
        for (int rows : {1, 8}) {
            bad += RunAll(e.name, [&](unsigned char* a, bool o) {
                (o ? ::nfs::OriginalAt<Fn>(e.address) : e.ours)(
                    Base(a), a + kOut, kPitch, 0x5a5a5a5a, rows, 12,
                    reinterpret_cast<const short*>(a + kWeights));
            });
        }
    }
    return bad;
}

int TransformCase() {
    int bad = 0;
    using Fn = void(const short*, const short*, short*);
    struct Entry {
        const char* name;
        unsigned address;
        Fn* ours;
    };
    const Entry entries[] = {
        {"InverseTransform8_8188ce", 0x008188ceu, v::InverseTransform8_8188ce},
        {"InverseTransform4_818dc7", 0x00818dc7u, v::InverseTransform4_818dc7},
    };
    for (const Entry& e : entries) {
        bad += RunAll(e.name, [&](unsigned char* a, bool o) {
            (o ? ::nfs::OriginalAt<Fn>(e.address) : e.ours)(
                Words(a), Words2(a), reinterpret_cast<short*>(a + kOut));
        });
        // На месте: выход поверх коэффициентов.
        bad += RunAll(e.name, [&](unsigned char* a, bool o) {
            (o ? ::nfs::OriginalAt<Fn>(e.address) : e.ours)(Words(a),
                                                            Words2(a),
                                                            Words(a));
        });
    }
    return bad;
}

int ScaleAccumulateCase() {
    int bad = 0;
    using Fn = void(int, float, const float*, float*);
    const float scales[] = {0.7f, -1.3f, 0.0f, 1e30f};
    for (int count : {1, 5, 16, 17, 32, 45, 64}) {
        for (unsigned skew = 0; skew < 3; ++skew) {
            for (float scale : scales) {
                bad += RunAll("ScaleAndAccumulate_825270",
                              [&](unsigned char* a, bool o) {
                                  const float* const source =
                                      Floats(a) + 0x20 + (skew & 1);
                                  float* const destination =
                                      Floats(a) + 0x100 + (skew >> 1) * 2;
                                  (o ? ::nfs::OriginalAt<Fn>(0x00825270u)
                                     : au::ScaleAndAccumulate_825270)(
                                      count, scale, source, destination);
                              });
            }
        }
        // Нуль при выровненных: оригинал делает шестнадцать перед ними.
    }
    bad += RunAll("ScaleAndAccumulate_825270 нуль",
                  [&](unsigned char* a, bool o) {
                      (o ? ::nfs::OriginalAt<Fn>(0x00825270u)
                         : au::ScaleAndAccumulate_825270)(
                          0, 0.5f, Floats(a) + 0x40, Floats(a) + 0x120);
                  });
    return bad;
}

int ResampleCase() {
    int bad = 0;
    using Fn = void(int, const float*, float*, int*, unsigned*, unsigned,
                    unsigned);
    struct Rate {
        unsigned whole;
        unsigned fraction;
        unsigned start;
    };
    const Rate rates[] = {
        {0u, 0x80000000u, 0x00000001u}, {1u, 0x12345679u, 0xfffffffeu},
        {0u, 0x3ffffffdu, 0x7fffffffu}, {2u, 0xfedcba99u, 0x40000001u},
        {1u, 0u, 0u},
    };
    for (int count : {1, 3, 4, 5, 8, 13, 16}) {
        for (const Rate& r : rates) {
            bad += RunAll("ResampleCubic_8274f0",
                          [&](unsigned char* a, bool o) {
                              unsigned char* const g =
                                  reinterpret_cast<unsigned char*>(
                                      0x0090c820u);
                              memset(g, 0xa5, 0x50);
                              int* const index =
                                  reinterpret_cast<int*>(a + kContext);
                              unsigned* const fraction =
                                  reinterpret_cast<unsigned*>(a + kContext +
                                                              4);
                              *index = 3;
                              *fraction = r.start;
                              (o ? ::nfs::OriginalAt<Fn>(0x008274f0u)
                                 : au::ResampleCubic_8274f0)(
                                  count, Floats(a) + 8, Floats(a) + 0x100,
                                  index, fraction, r.whole, r.fraction);
                              memcpy(a + kGlobals, g, 0x50);
                          });
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007f9227, "ColourRows16", ColourCase);
NFS_DIFF_CASE(0x0080f601, "RowFilterMmx", RowFilterCase);
NFS_DIFF_CASE(0x008134c0, "ColumnScalerSimd", ColumnCase);
NFS_DIFF_CASE(0x00813db1, "EdgeFilterSimd", EdgeCase);
NFS_DIFF_CASE(0x0081788d, "PredictSimd2", PredictCase);
NFS_DIFF_CASE(0x008188ce, "InverseTransformSse2", TransformCase);
NFS_DIFF_CASE(0x00825270, "ScaleAccumulateSse", ScaleAccumulateCase);
NFS_DIFF_CASE(0x008274f0, "ResampleCubicSse", ResampleCase);

#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для MMX/SSE2-ядер видеодекодера: video/reconstructsimd.cpp,
// video/predictsimd.cpp, video/planescalersimd.cpp. Каждое ядро считает
// блок из блока и никуда больше не пишет, так что сверяется вся рабочая
// область целиком (кадр, выход, слова коэффициентов, веса) и, где тело
// оставляет в eax значение, которое передаёт дальше вызывающий, — eax.
//
// Входы: пилообразный узор кадра и участки из одних 0 и одних 255 (там
// насыщение `packuswb`/`packsswb`/`paddsw` срабатывает), слова
// коэффициентов во всю ширину и мелкие; веса — готовые таблицы образа
// (0x0090B770, 0x0090B870, 0x0090B440) и произвольные слова, на которых
// насыщающее сложение `paddsw` зависит от порядка слагаемых.
//
// Ядра выходят без `emms`; после каждого вызова стенд делает его сам.
// Файл кладётся в tests/diff/, три исходника — в DIFF_OURS.

namespace nfs::video {
void AddDcThenClamp_81801f(short*, unsigned char*, const short*, int);
void AddPredictorThenClamp_818056(short*, unsigned char*,
                                  const unsigned char*, const short*, int);
void AverageThenClamp_8180a1(short*, unsigned char*, const unsigned char*,
                             const unsigned char*, const short*, int);
void AddPredictorThenClamp_81882a(short*, unsigned char*,
                                  const unsigned char*, const short*, int);
void AverageThenClamp_81886f(short*, unsigned char*, const unsigned char*,
                             const unsigned char*, const short*, int);
void SubtractFromBlock_81693a(const unsigned char*, short*, int);
void AddBlocksThenClamp_81697c(const short*, const short*, unsigned char*,
                               int);
void AverageBlocks_8168b1(const unsigned char*, const unsigned char*, short*,
                          int);
void TransformDc_8191c8(const short*, const short*, short*);
unsigned char* CopyBlock8_816820(unsigned char*, unsigned char*, int);
unsigned FilterAcross_818240(const unsigned char*, unsigned char*, int, int,
                             int, int, const short*);
unsigned FilterDown_8182a6(const unsigned char*, unsigned char*, int, int,
                           int, int, const short*);
unsigned FilterBoth_81830a(const unsigned char*, unsigned char*, int,
                           const short*, const short*);
void FilterBoth_8183ca(const unsigned char*, short*, int, const short*,
                       const short*);
void FilterAcross_818486(const unsigned char*, void*, int, int, int, int,
                         const short*);
void FilterDown_8184e5(const unsigned char*, void*, int, int, int, int,
                       const short*);
void FilterAcross4_81810f(const unsigned char*, unsigned char*, int, int,
                          int, int, const short*);
void FilterDown4_8181ae(const unsigned char*, unsigned char*, int, int, int,
                        int, const short*);
void FilterAcross_817bbd(const unsigned char*, unsigned char*, int, int, int,
                         int, const unsigned char*);
void FilterDown_817c43(const unsigned char*, unsigned char*, int, int, int,
                       int, const unsigned char*);
void FilterBoth_817f21(const unsigned char*, unsigned char*, int,
                       const unsigned char*, const unsigned char*);
void FillMiddleRow_8139d9(unsigned char*, int, int);
void DoubleRow_813a4e(const unsigned char*, int, unsigned char*, int);
void ScaleRow_8133d8(const unsigned char*, int, unsigned char*, int);
void ScaleRow_81330e(const unsigned char*, int, unsigned char*, int);
}  // namespace nfs::video

namespace {

namespace v = ::nfs::video;

const int kPitch = 64;
const unsigned kArena = 0x4000;
// Области рабочей памяти.
const unsigned kFrame = 0x0400;    // 48 строк по kPitch
const unsigned kOut = 0x1800;      // выход, до 0x400 байт
const unsigned kWords = 0x2000;    // 64 слова коэффициентов
const unsigned kWords2 = 0x2100;   // второй блок слов
const unsigned kFactor = 0x2200;   // множители DC
const unsigned kWeights = 0x3000;  // строки весов, выровнены на 16
const unsigned kWeights2 = 0x3080;

unsigned g_seed = 1;
unsigned Next() {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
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
            w2[i] = static_cast<short>(static_cast<int>(Next() % 601) - 300);
            break;
        default:  // края
            w[i] = (i & 1) ? 0x7fff : static_cast<short>(0x8000);
            w2[i] = (i & 2) ? -1 : 0x7fff;
            break;
        }
    }
    short* const f = reinterpret_cast<short*>(arena + kFactor);
    for (int i = 0; i < 8; ++i) {
        f[i] = static_cast<short>(Next());
    }
    short* const q = reinterpret_cast<short*>(arena + kWeights);
    for (int i = 0; i < 0x40; ++i) {
        switch (weights) {
        case 0:
            q[i] = static_cast<short>(Next() % 129);
            break;
        case 1:
            q[i] = static_cast<short>(Next());
            break;
        default:
            q[i] = static_cast<short>(0x100 + (Next() & 0x3ff));
            break;
        }
    }
}

unsigned char* Base(unsigned char* arena) {
    return arena + kFrame + 16 * kPitch + 16;
}

// Ответ-указатель внутри области сводится к смещению.
unsigned Relative(unsigned answer, const unsigned char* arena) {
    const unsigned low = reinterpret_cast<unsigned>(arena);
    return answer - low < kArena ? answer - low : answer;
}

// Прогнать одно тело обеими сторонами на одинаковых копиях области.
template <class Call>
int Run(const char* name, int pattern, int words, int weights,
        bool answer, Call call) {
    alignas(16) static unsigned char ours[kArena];
    alignas(16) static unsigned char theirs[kArena];
    const unsigned seed = g_seed;
    Fill(ours, pattern, words, weights);
    g_seed = seed;
    Fill(theirs, pattern, words, weights);
    const unsigned a = Relative(call(ours, false), ours);
    __asm__ volatile("emms");
    const unsigned b = Relative(call(theirs, true), theirs);
    __asm__ volatile("emms");
    char what[96];
    int bad = 0;
    snprintf(what, sizeof(what), "%s[узор %d, слова %d, веса %d]", name,
             pattern, words, weights);
    bad += ::nfs::diff::CompareWords(what, ours, theirs, kArena);
    if (answer) {
        snprintf(what, sizeof(what), "%s[узор %d, слова %d, веса %d] eax",
                 name, pattern, words, weights);
        bad += ::nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }
    return bad;
}

template <class Call>
int RunAll(const char* name, bool answer, Call call) {
    int bad = 0;
    int cases = 0;
    for (int pattern = 0; pattern < 3; ++pattern) {
        for (int words = 0; words < 3; ++words) {
            for (int weights = 0; weights < 3; ++weights) {
                bad += Run(name, pattern, words, weights, answer, call);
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

int ReconstructCase() {
    int bad = 0;
    bad += RunAll("AddDcThenClamp_81801f", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = void(short*, unsigned char*, const short*,
                                      int);
                      (o ? ::nfs::OriginalAt<Fn>(0x0081801fu)
                         : v::AddDcThenClamp_81801f)(
                          nullptr, a + kOut, Words(a), 24);
                      return 0;
                  });
    using Pred = void(short*, unsigned char*, const unsigned char*,
                      const short*, int);
    bad += RunAll("AddPredictorThenClamp_818056", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      (o ? ::nfs::OriginalAt<Pred>(0x00818056u)
                         : v::AddPredictorThenClamp_818056)(
                          nullptr, a + kOut, Base(a), Words(a), kPitch);
                      return 0;
                  });
    bad += RunAll("AddPredictorThenClamp_81882a", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      (o ? ::nfs::OriginalAt<Pred>(0x0081882au)
                         : v::AddPredictorThenClamp_81882a)(
                          nullptr, a + kOut, Base(a), Words(a), kPitch);
                      return 0;
                  });
    using Avg = void(short*, unsigned char*, const unsigned char*,
                     const unsigned char*, const short*, int);
    bad += RunAll("AverageThenClamp_8180a1", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      (o ? ::nfs::OriginalAt<Avg>(0x008180a1u)
                         : v::AverageThenClamp_8180a1)(
                          nullptr, a + kOut, Base(a), Base(a) + 5,
                          Words(a), kPitch);
                      return 0;
                  });
    bad += RunAll("AverageThenClamp_81886f", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      (o ? ::nfs::OriginalAt<Avg>(0x0081886fu)
                         : v::AverageThenClamp_81886f)(
                          nullptr, a + kOut, Base(a), Base(a) + 5,
                          Words(a), kPitch);
                      return 0;
                  });
    bad += RunAll("SubtractFromBlock_81693a", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = void(const unsigned char*, short*, int);
                      (o ? ::nfs::OriginalAt<Fn>(0x0081693au)
                         : v::SubtractFromBlock_81693a)(Base(a), Words(a),
                                                        kPitch);
                      return 0;
                  });
    bad += RunAll("AddBlocksThenClamp_81697c", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = void(const short*, const short*,
                                      unsigned char*, int);
                      (o ? ::nfs::OriginalAt<Fn>(0x0081697cu)
                         : v::AddBlocksThenClamp_81697c)(
                          Words(a), Words2(a), a + kOut, 20);
                      return 0;
                  });
    bad += RunAll("AverageBlocks_8168b1", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = void(const unsigned char*,
                                      const unsigned char*, short*, int);
                      (o ? ::nfs::OriginalAt<Fn>(0x008168b1u)
                         : v::AverageBlocks_8168b1)(Base(a), Base(a) + 9,
                                                    Words(a), kPitch);
                      return 0;
                  });
    bad += RunAll("TransformDc_8191c8", false,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = void(const short*, const short*, short*);
                      (o ? ::nfs::OriginalAt<Fn>(0x008191c8u)
                         : v::TransformDc_8191c8)(
                          Words(a), reinterpret_cast<short*>(a + kFactor),
                          reinterpret_cast<short*>(a + kOut));
                      return 0;
                  });
    bad += RunAll("CopyBlock8_816820", true,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = unsigned char*(unsigned char*,
                                                unsigned char*, int);
                      return reinterpret_cast<unsigned>(
                          (o ? ::nfs::OriginalAt<Fn>(0x00816820u)
                             : v::CopyBlock8_816820)(Base(a), a + kOut,
                                                     kPitch));
                  });
    // На месте: источник и приёмник перекрываются через строку.
    bad += RunAll("CopyBlock8_816820 на месте", true,
                  [](unsigned char* a, bool o) -> unsigned {
                      using Fn = unsigned char*(unsigned char*,
                                                unsigned char*, int);
                      return reinterpret_cast<unsigned>(
                          (o ? ::nfs::OriginalAt<Fn>(0x00816820u)
                             : v::CopyBlock8_816820)(
                              Base(a), Base(a) + kPitch * 2 + 3, kPitch));
                  });
    return bad;
}

// Веса: 0 -- своя строка в области, 1..3 -- строки таблиц образа.
const short* PickShort(unsigned char* a, int table, unsigned row,
                       unsigned second) {
    if (table == 0) {
        return reinterpret_cast<const short*>(a + second);
    }
    return reinterpret_cast<const short*>(
        (table == 1 ? 0x0090b770u : 0x0090b870u) +
        (table == 1 ? row << 5 : row << 6));
}

int PredictCase() {
    int bad = 0;
    using Edge = unsigned(const unsigned char*, unsigned char*, int, int, int,
                          int, const short*);
    for (int table = 0; table < 2; ++table) {
        for (unsigned row = 0; row < 8; row += 3) {
            const auto w = [=](unsigned char* a) {
                return PickShort(a, table, row, kWeights);
            };
            bad += RunAll("FilterAcross_818240", true,
                          [&](unsigned char* a, bool o) -> unsigned {
                              return (o ? ::nfs::OriginalAt<Edge>(0x00818240u)
                                        : v::FilterAcross_818240)(
                                  Base(a), a + kOut, kPitch, 1, 8, 8, w(a));
                          });
            bad += RunAll("FilterDown_8182a6", true,
                          [&](unsigned char* a, bool o) -> unsigned {
                              return (o ? ::nfs::OriginalAt<Edge>(0x008182a6u)
                                        : v::FilterDown_8182a6)(
                                  Base(a), a + kOut, kPitch, kPitch, 8, 8,
                                  w(a));
                          });
            using Wide = void(const unsigned char*, void*, int, int, int, int,
                              const short*);
            bad += RunAll("FilterAcross_818486", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              (o ? ::nfs::OriginalAt<Wide>(0x00818486u)
                                 : v::FilterAcross_818486)(
                                  Base(a), a + kOut, kPitch, 1, 8, 0x10,
                                  w(a));
                              return 0;
                          });
            bad += RunAll("FilterDown_8184e5", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              (o ? ::nfs::OriginalAt<Wide>(0x008184e5u)
                                 : v::FilterDown_8184e5)(
                                  Base(a), a + kOut, kPitch, kPitch, 8, 0x10,
                                  w(a));
                              return 0;
                          });
            using Both = unsigned(const unsigned char*, unsigned char*, int,
                                  const short*, const short*);
            bad += RunAll("FilterBoth_81830a", true,
                          [&](unsigned char* a, bool o) -> unsigned {
                              const short* const s =
                                  table == 0 ? reinterpret_cast<const short*>(
                                                   a + kWeights2)
                                             : w(a);
                              return (o ? ::nfs::OriginalAt<Both>(0x0081830au)
                                        : v::FilterBoth_81830a)(
                                  Base(a) - 1, a + kOut, kPitch, w(a), s);
                          });
            using BothWide = void(const unsigned char*, short*, int,
                                  const short*, const short*);
            bad += RunAll("FilterBoth_8183ca", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              const short* const s =
                                  table == 0 ? reinterpret_cast<const short*>(
                                                   a + kWeights2)
                                             : w(a);
                              (o ? ::nfs::OriginalAt<BothWide>(0x008183cau)
                                 : v::FilterBoth_8183ca)(
                                  Base(a), reinterpret_cast<short*>(a + kOut),
                                  kPitch, w(a), s);
                              return 0;
                          });
        }
    }
    // Четыре отвода: своя строка (любые слова) или строка 0x0090B870.
    for (int table = 0; table < 3; table += 2) {
        for (unsigned row = 0; row < 8; row += 3) {
            const auto w = [=](unsigned char* a) {
                return PickShort(a, table, row, kWeights);
            };
            using Four = void(const unsigned char*, unsigned char*, int, int,
                              int, int, const short*);
            bad += RunAll("FilterAcross4_81810f", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              (o ? ::nfs::OriginalAt<Four>(0x0081810fu)
                                 : v::FilterAcross4_81810f)(
                                  Base(a), a + kOut, kPitch, 1, 8, 8, w(a));
                              return 0;
                          });
            bad += RunAll("FilterDown4_8181ae", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              (o ? ::nfs::OriginalAt<Four>(0x008181aeu)
                                 : v::FilterDown4_8181ae)(
                                  Base(a), a + kOut, kPitch, kPitch, 8, 8,
                                  w(a));
                              return 0;
                          });
        }
    }
    // MMX второго набора: строки 0x0090B440 или свои.
    for (int table = 0; table < 2; ++table) {
        for (unsigned row = 0; row < 8; row += 3) {
            const auto w = [=](unsigned char* a) {
                return table == 0 ? a + kWeights
                                  : reinterpret_cast<const unsigned char*>(
                                        0x0090b440u + (row << 5));
            };
            using Mmx = void(const unsigned char*, unsigned char*, int, int,
                             int, int, const unsigned char*);
            bad += RunAll("FilterAcross_817bbd", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              (o ? ::nfs::OriginalAt<Mmx>(0x00817bbdu)
                                 : v::FilterAcross_817bbd)(
                                  Base(a), a + kOut, kPitch, 1, 8, 8, w(a));
                              return 0;
                          });
            bad += RunAll("FilterDown_817c43", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              (o ? ::nfs::OriginalAt<Mmx>(0x00817c43u)
                                 : v::FilterDown_817c43)(
                                  Base(a), a + kOut, kPitch, kPitch, 8, 8,
                                  w(a));
                              return 0;
                          });
            using MmxBoth = void(const unsigned char*, unsigned char*, int,
                                 const unsigned char*, const unsigned char*);
            bad += RunAll("FilterBoth_817f21", false,
                          [&](unsigned char* a, bool o) -> unsigned {
                              const unsigned char* const s =
                                  table == 0 ? a + kWeights2 : w(a);
                              (o ? ::nfs::OriginalAt<MmxBoth>(0x00817f21u)
                                 : v::FilterBoth_817f21)(
                                  Base(a), a + kOut, kPitch, w(a), s);
                              return 0;
                          });
        }
    }
    return bad;
}

int ScaleCase() {
    int bad = 0;
    // Ширины: ровно восемь, не кратные восьми и трём, полная строка.
    const int widths[] = {8, 9, 15, 16, 17, 24, 30, 33, 48};
    for (int width : widths) {
        bad += RunAll("FillMiddleRow_8139d9", false,
                      [&](unsigned char* a, bool o) -> unsigned {
                          using Fn = void(unsigned char*, int, int);
                          (o ? ::nfs::OriginalAt<Fn>(0x008139d9u)
                             : v::FillMiddleRow_8139d9)(Base(a), kPitch,
                                                        width);
                          return 0;
                      });
        using Row = void(const unsigned char*, int, unsigned char*, int);
        bad += RunAll("DoubleRow_813a4e", false,
                      [&](unsigned char* a, bool o) -> unsigned {
                          (o ? ::nfs::OriginalAt<Row>(0x00813a4eu)
                             : v::DoubleRow_813a4e)(Base(a), width,
                                                    a + kOut, width * 2);
                          return 0;
                      });
        bad += RunAll("ScaleRow_8133d8", false,
                      [&](unsigned char* a, bool o) -> unsigned {
                          (o ? ::nfs::OriginalAt<Row>(0x008133d8u)
                             : v::ScaleRow_8133d8)(Base(a), width, a + kOut,
                                                   width * 10 / 8);
                          return 0;
                      });
        bad += RunAll("ScaleRow_81330e", false,
                      [&](unsigned char* a, bool o) -> unsigned {
                          (o ? ::nfs::OriginalAt<Row>(0x0081330eu)
                             : v::ScaleRow_81330e)(Base(a), width, a + kOut,
                                                   width * 5 / 3);
                          return 0;
                      });
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0081801f, "ReconstructSimd", ReconstructCase);
NFS_DIFF_CASE(0x00818240, "PredictSimd", PredictCase);
NFS_DIFF_CASE(0x008139d9, "PlaneScalerSimd", ScaleCase);

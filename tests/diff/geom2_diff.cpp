#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для src/game/math/legacy/geom2.cpp — пятнадцать функций полосы 0x91..0x160
// и её соседей: два переноса точки, два обхода статических таблиц, шаг
// интерполяции по таймеру, восьмиотводный фильтр и четыре мелких хранителя
// полей.
//
// Объекты, в которые пишет подмена, заводятся здесь одинаково залитыми и
// сравниваются ЦЕЛИКОМ, а не по полям, которые мы считаем задетыми: лишняя
// запись мимо — ровно тот дефект, которого не видит ни одна механическая
// проверка, и увидеть его можно только так.
//
// Часть функций читает глобали образа. Стенд разложил speed.exe по его
// собственным адресам, поэтому они настоящие и записываемые; разбор кладёт
// туда свои данные и возвращает прежние на место, чтобы соседние разборы
// видели образ таким, каким его застали.

namespace nfs::math {
void NFS_THISCALL CopyAnchorPair(void* self);
float ShapedOffset(float magnitude, float gate, float position, float scale,
                   float extra);
void NFS_THISCALL CrossIntoFrame(void* self, const float* point,
                                 float* result);
void NFS_THISCALL TransformArrayNarrowing(const void* self, unsigned count,
                                          const void* source, void* result);
void RotatePoint(const float* point, const void* matrix, float* result);
bool NFS_THISCALL AdvanceLerpTimer(void* self, float step);
void NFS_THISCALL OpenBoundedRecord(void* self, float first, float ceiling,
                                    float third, float second, float fifth,
                                    float sixth);
void NFS_THISCALL SettleSmallValue(void* self);
void MergeRange2D(float* low, float* high, const float* otherLow,
                  const float* otherHigh);
void LerpFourAndThree(const float* firstFrom, const float* firstTo,
                      const float* secondFrom, const float* secondTo,
                      float fraction, float* firstResult,
                      float* secondResult);
void FilterBlock(void* state, int count, const float* input, float* output);
void NormaliseFourIntoThree(float* result, const float* source);
void FillTransformedPoints(int count, const float* point, const void* matrix,
                           const float* offset, void* result, unsigned stride);
void* FindNodeAroundPoint(const float* point, unsigned list);
void* FindNearbyEntry(const float* point, float distance);
}  // namespace nfs::math

namespace {

float FromBits(unsigned bits) {
    float out;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

const float kNaN = FromBits(0x7fc00000u);
const float kInf = FromBits(0x7f800000u);

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Пара одинаково залитых объектов: всё, что подмена не написала, останется
// заливкой у обеих сторон и сравняется, а лишняя запись разойдётся.
struct Pair {
    explicit Pair(unsigned bytes) : size(bytes) {
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));
    }
    void Seed(unsigned offset, float value) {
        memcpy(ours + offset, &value, sizeof(value));
        memcpy(theirs + offset, &value, sizeof(value));
    }
    void SeedWord(unsigned offset, unsigned value) {
        memcpy(ours + offset, &value, sizeof(value));
        memcpy(theirs + offset, &value, sizeof(value));
    }
    int Compare(const char* what) const {
        return nfs::diff::CompareWords(what, ours, theirs, size);
    }

    unsigned char ours[0x400];
    unsigned char theirs[0x400];
    unsigned size;
};

// ------------------------------------------------------- 0x004FEE70

int CopyAnchorPairCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004fee70);

    auto* const firstSlot = reinterpret_cast<unsigned char**>(0x00919690);
    auto* const secondSlot = reinterpret_cast<unsigned char**>(0x00919700);
    unsigned char* const savedFirst = *firstSlot;
    unsigned char* const savedSecond = *secondSlot;

    unsigned char anchorA[0x80], anchorB[0x80];
    for (unsigned i = 0; i < sizeof(anchorA); ++i) {
        anchorA[i] = static_cast<unsigned char>(0x10 + i);
        anchorB[i] = static_cast<unsigned char>(0x90 + i);
    }

    int bad = 0;
    // Четыре состояния пары указателей: обоих нет, есть только первый,
    // только второй, оба. Пустой указатель — не край, а рабочий случай:
    // оригинал в этой ветке не пишет вовсе.
    for (unsigned mask = 0; mask < 4u; ++mask) {
        *firstSlot = (mask & 1u) ? anchorA : nullptr;
        *secondSlot = (mask & 2u) ? anchorB : nullptr;

        Pair pair(0x400);
        nfs::math::CopyAnchorPair(pair.ours);
        original(pair.theirs);

        char what[64];
        snprintf(what, sizeof(what), "CopyAnchorPair[%u]", mask);
        bad += pair.Compare(what);
    }

    *firstSlot = savedFirst;
    *secondSlot = savedSecond;
    return bad;
}

// ------------------------------------------------------- 0x0068EF10

int ShapedOffsetCase() {
    using Fn = float(float, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068ef10);

    // Ворота и порог — настраиваемые слова образа, поэтому входы строятся от
    // них самих, а не от чисел: разбор не должен знать, чему они равны.
    const float gateLevel = Constant(0x008f8d44);
    const float small = Constant(0x008f8d48) * Constant(0x0089551c);
    const float spanFrom = Constant(0x009377f4);
    const float spanTo = Constant(0x008f8d38);
    const float cap = Constant(0x008f8d3c);

    const float cases[][5] = {
        {small * 0.5f, gateLevel + 1.0f, spanFrom, 1.0f, 0.0f},   // ворота открыты, мало
        {small * 2.0f, gateLevel + 1.0f, spanFrom, 1.0f, 0.0f},   // открыты, не мало
        {small * 0.5f, gateLevel, spanFrom, 1.0f, 0.0f},          // ворота ровно на уровне
        {small * 0.5f, gateLevel - 1.0f, spanTo, 1.0f, -3.0f},    // закрыты
        {1e9f, gateLevel - 1.0f, spanTo, 1e9f, 2.0f},             // упереться в потолок
        {-1.0f, gateLevel - 1.0f, spanFrom, -1.0f, -0.0f},        // знаки
        {0.0f, gateLevel - 1.0f, spanTo * 2.0f, 1.0f, 0.0f},      // за концом отрезка
        {kNaN, gateLevel - 1.0f, spanFrom, 1.0f, 0.0f},           // NaN через все сравнения
        {kInf, gateLevel + 1.0f, spanFrom, 1.0f, kInf},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const float ours = nfs::math::ShapedOffset(cases[i][0], cases[i][1],
                                                   cases[i][2], cases[i][3],
                                                   cases[i][4]);
        const float theirs = original(cases[i][0], cases[i][1], cases[i][2],
                                      cases[i][3], cases[i][4]);
        char what[64];
        snprintf(what, sizeof(what), "ShapedOffset[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

// ------------------------------------------------------- 0x0069A970

int CrossIntoFrameCase() {
    using Fn = void NFS_THISCALL(void*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0069a970);

    float frame[0x10];
    for (unsigned i = 0; i < 0x10; ++i) {
        frame[i] = static_cast<float>(i) * 0.5f - 2.0f;
    }

    const float points[][3] = {
        {1.0f, 2.0f, 3.0f},
        {0.0f, 0.0f, 0.0f},
        {-1.5f, 4.25f, -0.125f},
        {kNaN, 1.0f, 2.0f},
        {kInf, -kInf, 0.0f},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
        // Разыменований два: `mov eax,[ecx+0x18]; mov eax,[eax]`. В +0x18
        // лежит не сам кадр, а ручка на него.
        Pair self(0x40);
        void* framePtr = frame;
        void** const handle = &framePtr;
        memcpy(self.ours + 0x18, &handle, sizeof(handle));
        memcpy(self.theirs + 0x18, &handle, sizeof(handle));

        float ours[4], theirs[4];
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));

        nfs::math::CrossIntoFrame(self.ours, points[i], ours);
        original(self.theirs, points[i], theirs);

        char what[64];
        snprintf(what, sizeof(what), "CrossIntoFrame[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
        bad += self.Compare("CrossIntoFrame объект");
    }
    return bad;
}

// ------------------------------------------------------- 0x00493530

int TransformArrayNarrowingCase() {
    using Fn = void NFS_THISCALL(const void*, unsigned, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493530);

    float matrix[0x10];
    for (unsigned i = 0; i < 0x10; ++i) {
        matrix[i] = static_cast<float>(i) * 0.25f - 1.5f;
    }

    float source[4 * 4];
    for (unsigned i = 0; i < 16; ++i) {
        source[i] = static_cast<float>(i) - 7.0f;
    }
    source[5] = kNaN;
    source[11] = kInf;

    int bad = 0;
    // Ноль итераций — тоже ветка: цикл с проверкой на входе не должен
    // написать ни слова.
    for (unsigned count = 0; count <= 4u; ++count) {
        float ours[4 * 3 + 4], theirs[4 * 3 + 4];
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));

        nfs::math::TransformArrayNarrowing(matrix, count, source, ours);
        original(matrix, count, source, theirs);

        char what[64];
        snprintf(what, sizeof(what), "TransformArrayNarrowing[%u]", count);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------- 0x00466520

int RotatePointCase() {
    using Fn = void(const float*, const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00466520);

    float matrix[0x10];
    for (unsigned i = 0; i < 0x10; ++i) {
        matrix[i] = static_cast<float>(i) * -0.75f + 2.0f;
    }

    // Четвёртая компонента проходит насквозь как слово: она не обязана быть
    // числом, и именно поэтому сравнивается побайтно.
    const unsigned tails[] = {0x00000000u, 0x3f800000u, 0x7fc00000u,
                              0xdeadbeefu};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(tails) / sizeof(tails[0]); ++i) {
        float point[4] = {1.5f, -2.25f, 0.125f, 0.0f};
        memcpy(&point[3], &tails[i], sizeof(unsigned));

        float ours[5], theirs[5];
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));

        nfs::math::RotatePoint(point, matrix, ours);
        original(point, matrix, theirs);

        char what[64];
        snprintf(what, sizeof(what), "RotatePoint[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------- 0x007660A0

int AdvanceLerpTimerCase() {
    using Fn = bool NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x007660a0);

    struct Seed {
        float duration;  // +0x2d0
        float elapsed;   // +0x2d4
        float from;      // +0x2c8
        float to;        // +0x2cc
        float step;
    };
    const Seed seeds[] = {
        {0.0f, 0.0f, 1.0f, 2.0f, 0.5f},     // длительность не положительна
        {-1.0f, 0.0f, 1.0f, 2.0f, 0.5f},
        {4.0f, 0.0f, 1.0f, 2.0f, 1.0f},     // середина
        {4.0f, 3.5f, 1.0f, 2.0f, 1.0f},     // шаг переваливает за конец
        {4.0f, 4.0f, 1.0f, 2.0f, 0.0f},     // ровно конец
        {4.0f, 0.0f, -3.0f, -3.0f, 2.0f},   // одинаковые концы
        {4.0f, 0.0f, 1.0f, 2.0f, kNaN},     // NaN в дроби
        {kInf, 0.0f, 1.0f, 2.0f, 1.0f},     // бесконечная длительность
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        Pair pair(0x300);
        pair.Seed(0x2d0, seeds[i].duration);
        pair.Seed(0x2d4, seeds[i].elapsed);
        pair.Seed(0x2c8, seeds[i].from);
        pair.Seed(0x2cc, seeds[i].to);
        pair.Seed(0x2c4, 0.0f);

        const bool ours = nfs::math::AdvanceLerpTimer(pair.ours, seeds[i].step);
        const bool theirs = original(pair.theirs, seeds[i].step);

        char what[64];
        snprintf(what, sizeof(what), "AdvanceLerpTimer[%u] ответ", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        snprintf(what, sizeof(what), "AdvanceLerpTimer[%u] объект", i);
        bad += pair.Compare(what);
    }
    return bad;
}

// ------------------------------------------------------- 0x0056CE70

int OpenBoundedRecordCase() {
    using Fn = void NFS_THISCALL(void*, float, float, float, float, float,
                                 float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056ce70);

    const float seeds[][6] = {
        // first, ceiling, third, second, fifth, sixth
        {1.0f, 10.0f, 2.0f, 5.0f, 3.0f, 4.0f},    // всё внутри потолка
        {1.0f, 2.0f, 2.0f, 50.0f, 30.0f, 4.0f},   // оба зажаты
        {8.0f, 8.0f, 0.0f, 1.0f, 1.0f, 0.0f},     // равенство потолку
        {-1.0f, 0.0f, 0.0f, -5.0f, -9.0f, 0.0f},  // отрицательные
        {kNaN, 1.0f, 0.0f, 2.0f, 3.0f, 0.0f},     // NaN в сравнениях
        {1.0f, kNaN, 0.0f, 2.0f, 3.0f, 0.0f},
        {-0.0f, 0.0f, -0.0f, 0.0f, -0.0f, -0.0f},  // знаковые нули
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        Pair pair(0x60);
        nfs::math::OpenBoundedRecord(pair.ours, seeds[i][0], seeds[i][1],
                                     seeds[i][2], seeds[i][3], seeds[i][4],
                                     seeds[i][5]);
        original(pair.theirs, seeds[i][0], seeds[i][1], seeds[i][2],
                 seeds[i][3], seeds[i][4], seeds[i][5]);

        char what[64];
        snprintf(what, sizeof(what), "OpenBoundedRecord[%u]", i);
        bad += pair.Compare(what);
    }
    return bad;
}

// ------------------------------------------------------- 0x0068E2E0

int SettleSmallValueCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068e2e0);

    const float high = Constant(0x008aabe0);
    const float low = Constant(0x008ab23c);

    struct Seed { int direction; float value; };
    const Seed seeds[] = {
        {0, -1.0f},        // направление 0 гасит отрицательное
        {0, 1.0f},
        {2, 1.0f},         // направление 2 гасит положительное
        {2, -1.0f},
        {1, 0.0f},         // не гасится вовсе
        {1, high + 1.0f},  // выше верхнего порога
        {1, low - 1.0f},   // ниже нижнего
        {1, high},         // ровно на пороге: сравнение строгое
        {1, low},
        {1, kNaN},         // NaN мимо обоих порогов
        {3, 0.5f},         // направление вне трёх известных
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        Pair pair(0x200);
        pair.SeedWord(0x138, static_cast<unsigned>(seeds[i].direction));
        pair.Seed(0xd0, seeds[i].value);

        nfs::math::SettleSmallValue(pair.ours);
        original(pair.theirs);

        char what[64];
        snprintf(what, sizeof(what), "SettleSmallValue[%u]", i);
        bad += pair.Compare(what);
    }
    return bad;
}

// ------------------------------------------------------- 0x0045F960

int MergeRange2DCase() {
    using Fn = void(float*, float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f960);

    const float seeds[][8] = {
        // low[2], high[2], otherLow[2], otherHigh[2]
        {0.0f, 0.0f, 1.0f, 1.0f, -1.0f, -1.0f, 2.0f, 2.0f},   // чужой шире
        {-5.0f, -5.0f, 5.0f, 5.0f, 0.0f, 0.0f, 1.0f, 1.0f},   // свой шире
        {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},     // всё совпало
        {kNaN, 1.0f, kNaN, 1.0f, 0.0f, 0.0f, 2.0f, 2.0f},     // NaN у нас
        {0.0f, 0.0f, 1.0f, 1.0f, kNaN, 0.0f, kNaN, 2.0f},     // NaN у чужого
        {-0.0f, 0.0f, 0.0f, -0.0f, 0.0f, -0.0f, -0.0f, 0.0f}, // знаковые нули
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        float lowOurs[2] = {seeds[i][0], seeds[i][1]};
        float highOurs[2] = {seeds[i][2], seeds[i][3]};
        float lowTheirs[2] = {seeds[i][0], seeds[i][1]};
        float highTheirs[2] = {seeds[i][2], seeds[i][3]};
        const float otherLow[2] = {seeds[i][4], seeds[i][5]};
        const float otherHigh[2] = {seeds[i][6], seeds[i][7]};

        nfs::math::MergeRange2D(lowOurs, highOurs, otherLow, otherHigh);
        original(lowTheirs, highTheirs, otherLow, otherHigh);

        char what[64];
        snprintf(what, sizeof(what), "MergeRange2D[%u] low", i);
        bad += nfs::diff::CompareWords(what, lowOurs, lowTheirs,
                                       sizeof(lowOurs));
        snprintf(what, sizeof(what), "MergeRange2D[%u] high", i);
        bad += nfs::diff::CompareWords(what, highOurs, highTheirs,
                                       sizeof(highOurs));
    }
    return bad;
}

// ------------------------------------------------------- 0x00767E70

int LerpFourAndThreeCase() {
    using Fn = void(const float*, const float*, const float*, const float*,
                    float, float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767e70);

    const float firstFrom[4] = {1.0f, -2.0f, 3.5f, 0.0f};
    const float firstTo[4] = {-1.0f, 2.0f, 0.5f, 4.0f};
    const float secondFrom[3] = {0.0f, 10.0f, -10.0f};
    const float secondTo[3] = {1.0f, -10.0f, 10.0f};

    const float fractions[] = {0.0f, 1.0f, 0.5f, -1.0f, 2.0f, kNaN, kInf};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(fractions) / sizeof(fractions[0]); ++i) {
        float firstOurs[5], secondOurs[4];
        float firstTheirs[5], secondTheirs[4];
        memset(firstOurs, 0xcd, sizeof(firstOurs));
        memset(secondOurs, 0xcd, sizeof(secondOurs));
        memset(firstTheirs, 0xcd, sizeof(firstTheirs));
        memset(secondTheirs, 0xcd, sizeof(secondTheirs));

        nfs::math::LerpFourAndThree(firstFrom, firstTo, secondFrom, secondTo,
                                    fractions[i], firstOurs, secondOurs);
        original(firstFrom, firstTo, secondFrom, secondTo, fractions[i],
                 firstTheirs, secondTheirs);

        char what[64];
        snprintf(what, sizeof(what), "LerpFourAndThree[%u] первый", i);
        bad += nfs::diff::CompareWords(what, firstOurs, firstTheirs,
                                       sizeof(firstOurs));
        snprintf(what, sizeof(what), "LerpFourAndThree[%u] второй", i);
        bad += nfs::diff::CompareWords(what, secondOurs, secondTheirs,
                                       sizeof(secondOurs));
    }
    return bad;
}

// ------------------------------------------------------- 0x00826476

int FilterBlockCase() {
    using Fn = void(void*, int, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00826476);

    float input[8] = {1.0f, -1.0f, 0.5f, 0.25f, -0.75f, 2.0f, 0.0f, -3.0f};

    int bad = 0;
    // Ноль отсчётов, один и восемь: линия задержки сдвигается на каждом
    // шаге, поэтому длина прогона — это тоже вход.
    const int counts[] = {0, 1, 8};
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        Pair state(0x40);
        for (unsigned i = 0; i < 8; ++i) {
            state.Seed(i * 4u, static_cast<float>(i) * 0.125f - 0.5f);
        }
        for (unsigned i = 0; i < 5; ++i) {
            state.Seed(0x20 + i * 4u, 0.2f + static_cast<float>(i) * 0.1f);
        }

        float ours[9], theirs[9];
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));

        nfs::math::FilterBlock(state.ours, counts[c], input, ours);
        original(state.theirs, counts[c], input, theirs);

        char what[64];
        snprintf(what, sizeof(what), "FilterBlock[%d] выход", counts[c]);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
        snprintf(what, sizeof(what), "FilterBlock[%d] состояние", counts[c]);
        bad += state.Compare(what);
    }
    return bad;
}

// ------------------------------------------------------- 0x0045F590

int NormaliseFourIntoThreeCase() {
    using Fn = void(float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f590);

    const float seeds[][4] = {
        {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 0.0f},        // нулевая длина: ветка с 1,0,0
        {1.0f, 2.0f, 3.0f, 4.0f},
        {-1.0f, -2.0f, -3.0f, -4.0f},
        {0.0f, 0.0f, 0.0f, 5.0f},        // длина только из четвёртой
        {-0.0f, -0.0f, -0.0f, -0.0f},    // минус нули: длина ноль
        {1e20f, 1e20f, 1e20f, 1e20f},    // квадрат в бесконечность
        {kNaN, 0.0f, 0.0f, 0.0f},
        {kInf, 1.0f, 0.0f, 0.0f},
        {FromBits(0x00000001u), 0.0f, 0.0f, 0.0f},  // денормал
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        float ours[4], theirs[4];
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));

        nfs::math::NormaliseFourIntoThree(ours, seeds[i]);
        original(theirs, seeds[i]);

        char what[64];
        snprintf(what, sizeof(what), "NormaliseFourIntoThree[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------- 0x005C63A0

int FillTransformedPointsCase() {
    using Fn = void(int, const float*, const void*, const float*, void*,
                    unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005c63a0);

    float matrix[9];
    for (unsigned i = 0; i < 9; ++i) {
        matrix[i] = static_cast<float>(i) * 0.5f - 2.0f;
    }
    const float point[3] = {1.25f, -0.5f, 3.0f};
    const float offset[3] = {10.0f, -10.0f, 0.5f};

    // Нуля здесь нет и быть не может: оригинал крутит цикл с проверкой в
    // конце (`dec ebx; jne`), поэтому счётчик 0 у него уходит на 2^32
    // итераций, затирая память. Наша подмена проверяет счётчик на входе —
    // это шире области определения оригинала, а не расхождение с ним.
    struct Run { int count; unsigned stride; };
    const Run runs[] = {{1, 12}, {3, 12}, {3, 16}, {2, 32}};

    int bad = 0;
    for (unsigned r = 0; r < sizeof(runs) / sizeof(runs[0]); ++r) {
        unsigned char ours[0x100], theirs[0x100];
        memset(ours, 0xcd, sizeof(ours));
        memset(theirs, 0xcd, sizeof(theirs));

        nfs::math::FillTransformedPoints(runs[r].count, point, matrix, offset,
                                         ours, runs[r].stride);
        original(runs[r].count, point, matrix, offset, theirs, runs[r].stride);

        char what[64];
        snprintf(what, sizeof(what), "FillTransformedPoints[%d,%u]",
                 runs[r].count, runs[r].stride);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------- 0x00729EB0

int FindNodeAroundPointCase() {
    using Fn = void*(const float*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00729eb0);

    // Кольцо стои́т на слове образа: голова — сам адрес слота, и обход
    // кончается, когда указатель вернулся к нему.
    const unsigned list = 0u;
    auto* const head = reinterpret_cast<unsigned char**>(0x009aa380 + list * 8);
    unsigned char* const saved = *head;

    unsigned char nodes[3][0x70];
    memset(nodes, 0, sizeof(nodes));
    // Три сферы: первая мимо, вторая накрывает точку, третья тоже, — ответ
    // обязан быть второй, а не любой подходящей.
    const float centres[3][4] = {
        {100.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 0.0f, 5.0f},
        {0.0f, 0.0f, 0.0f, 50.0f},
    };
    for (unsigned i = 0; i < 3; ++i) {
        for (unsigned c = 0; c < 4; ++c) {
            memcpy(nodes[i] + 0x58 + c * 4, &centres[i][c], sizeof(float));
        }
    }
    unsigned char* const headBytes = reinterpret_cast<unsigned char*>(head);
    unsigned char* const chain[4] = {nodes[0], nodes[1], nodes[2], headBytes};
    for (unsigned i = 0; i < 3; ++i) {
        memcpy(nodes[i], &chain[i + 1], sizeof(void*));
    }

    const float points[][3] = {
        {1.0f, 1.0f, 1.0f},        // внутри второй
        {1000.0f, 0.0f, 0.0f},     // ни в одной
        {0.0f, 0.0f, 0.0f},        // в центре
        {kNaN, 0.0f, 0.0f},        // сравнение с NaN не проходит нигде
    };

    int bad = 0;
    // Пустое кольцо — отдельная ветка: голова указывает на себя.
    for (unsigned pass = 0; pass < 2u; ++pass) {
        *head = pass == 0 ? nodes[0] : headBytes;
        for (unsigned i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
            void* const ours = nfs::math::FindNodeAroundPoint(points[i], list);
            void* const theirs = original(points[i], list);
            char what[64];
            snprintf(what, sizeof(what), "FindNodeAroundPoint[%u,%u]", pass, i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    *head = saved;
    return bad;
}

// ------------------------------------------------------- 0x004B08D0

int FindNearbyEntryCase() {
    using Fn = void*(const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b08d0);

    auto* const countSlot = reinterpret_cast<int*>(0x008ef998);
    auto* const table = reinterpret_cast<float*>(0x00914560);
    auto* const answers = reinterpret_cast<void**>(0x009142d0);

    const int savedCount = *countSlot;
    float savedTable[4 * 4];
    void* savedAnswers[4];
    memcpy(savedTable, table, sizeof(savedTable));
    memcpy(savedAnswers, answers, sizeof(savedAnswers));

    const float entries[4][4] = {
        {10.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 2.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 0.0f},
    };
    memcpy(table, entries, sizeof(entries));
    for (unsigned i = 0; i < 4; ++i) {
        answers[i] = reinterpret_cast<void*>(0x1000u + i);
    }

    const float point[3] = {0.0f, 0.0f, 0.0f};
    const float distances[] = {0.5f, 1.5f, 3.0f, 100.0f, 0.0f, kNaN};

    int bad = 0;
    // Пустая таблица — своя ветка: цикл не выполняется ни разу.
    const int counts[] = {0, 4};
    for (unsigned c = 0; c < 2u; ++c) {
        *countSlot = counts[c];
        for (unsigned i = 0; i < sizeof(distances) / sizeof(distances[0]);
             ++i) {
            void* const ours = nfs::math::FindNearbyEntry(point, distances[i]);
            void* const theirs = original(point, distances[i]);
            char what[64];
            snprintf(what, sizeof(what), "FindNearbyEntry[%d,%u]", counts[c],
                     i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    *countSlot = savedCount;
    memcpy(table, savedTable, sizeof(savedTable));
    memcpy(answers, savedAnswers, sizeof(savedAnswers));
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004fee70, "CopyAnchorPair", CopyAnchorPairCase);
NFS_DIFF_CASE(0x0068ef10, "ShapedOffset", ShapedOffsetCase);
NFS_DIFF_CASE(0x0069a970, "CrossIntoFrame", CrossIntoFrameCase);
NFS_DIFF_CASE(0x00493530, "TransformArrayNarrowing",
              TransformArrayNarrowingCase);
NFS_DIFF_CASE(0x00466520, "RotatePoint", RotatePointCase);
NFS_DIFF_CASE(0x007660a0, "AdvanceLerpTimer", AdvanceLerpTimerCase);
NFS_DIFF_CASE(0x0056ce70, "OpenBoundedRecord", OpenBoundedRecordCase);
NFS_DIFF_CASE(0x0068e2e0, "SettleSmallValue", SettleSmallValueCase);
NFS_DIFF_CASE(0x0045f960, "MergeRange2D", MergeRange2DCase);
NFS_DIFF_CASE(0x00767e70, "LerpFourAndThree", LerpFourAndThreeCase);
NFS_DIFF_CASE(0x00826476, "FilterBlock", FilterBlockCase);
NFS_DIFF_CASE(0x0045f590, "NormaliseFourIntoThree", NormaliseFourIntoThreeCase);
NFS_DIFF_CASE(0x005c63a0, "FillTransformedPoints", FillTransformedPointsCase);
NFS_DIFF_CASE(0x00729eb0, "FindNodeAroundPoint", FindNodeAroundPointCase);
NFS_DIFF_CASE(0x004b08d0, "FindNearbyEntry", FindNearbyEntryCase);

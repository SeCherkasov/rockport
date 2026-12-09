#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom8.cpp — семнадцати подмен полосы 161-400 байт:
// зажимы вектора, повороты, распаковка шестнадцатибитных полей и произведение
// кватернионов.
//
// Полоса просится на стенд сильнее прочих по одной причине: три её функции
// оригинал допускает звать **на месте**, и отвечает он на это не тем, что
// пишет осторожно, а тем, что сравнивает указатели и держит записи. Так
// устроены `MergeRangeWithRange` (оба угла вычитываются целиком до первой
// записи) и `RotateVectorByMatrix` (два тела подряд, выбор по равенству
// указателей). Прочитать это по дизассемблеру можно; проверить, что мы
// повторили именно это, — только прогоном, и каждый такой разбор обязан
// позвать функцию и врозь, и на месте.
//
// Второе, чего иначе не увидеть: `PlanarTurn` делит на произведение двух
// корней. Нулевая длина любого из двух даёт бесконечность и NaN дальше по
// цепочке, и ветка знака при NaN уходит по ложному пути у обеих сторон —
// но только если наш `>` записан той же стороной, что и маска оригинала.

namespace nfs::math {

void BlendTableRow(const void* self, int index, float* first, float* second,
                   float* third, float* fourth);
void NFS_THISCALL PublishClampedTriple(void* self, float value);
void NFS_THISCALL AverageAttachedPoints(void* self);
float* ClampVectorBetween(float* value, const float* low, const float* high);
void ClampVectorInPlace(float* value, const float* low, const float* high);
void PublishPlanarTurn(const float* from, const float* to, float* result);
void NFS_STDCALL PublishPlanarTurnOwned(const float* from, const float* to,
                                        float* result);
void NFS_THISCALL PublishSphereFromPair(void* self, const void* pair);
void MergeRangeWithRange(float* low, float* high, const float* otherLow,
                         const float* otherHigh);
void NFS_THISCALL TransformPointsStridedToFour(const void* matrix, int count,
                                               const void* source,
                                               int sourceStride,
                                               void* destination,
                                               int destinationStride);
void NFS_THISCALL UnpackSixteenBitFields(const void* self, void* result);
void ComposeQuaternions(const float* first, const float* second,
                        float* result);
void NFS_THISCALL UnpackAxisAndBlend(const void* self, const void* table,
                                     void* result);
void NFS_REGPARM3 LerpFourAndNormalise(const float* from, const float* to,
                                       float* result, float fraction);
bool FirstNotFartherThanSecond(const void* first, const void* second);
void NFS_THISCALL RotateVectorByMatrix(const void* matrix, const float* source,
                                       float* destination);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareOne;
using ::nfs::diff::Constant;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

Twin<0x400> g_object;
Twin<0x400> g_blockA;
Twin<0x400> g_blockB;
Twin<0x400> g_blockC;
Twin<0x400> g_blockD;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
    g_blockC.Fill(0x3c);
    g_blockD.Fill(0x63);
}

// Массивы лежат в середине блока: ошибка на единицу в любую сторону видна
// только по байтам вокруг них.
const unsigned kArray = 0x80;

template <unsigned Size>
float* Array(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(
        static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray);
}

template <unsigned Size>
void SeedVector(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kValues[(base + index * 3) % kValueCount]);
    }
}

// То же из набора без сигнального NaN — для тех двух разборов, где не-числа
// складываются между собой; почему, написано в `twin.h`.
template <unsigned Size>
void SeedQuiet(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kQuietValues[(base + index * 3) % kQuietValueCount]);
    }
}

// Обычные числа без особых значений: там, где считается длина или частное,
// один NaN на входе делает ответом NaN всё, и ветка ниже не проверяется
// вовсе. Такие разборы гоняются обоими наборами.
const float kPlain[] = {0.0f,  1.0f,  -1.0f, 0.5f,   -0.25f,
                        3.0f,  -7.5f, 100.0f, 1e-8f, 1e8f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
void SeedPlain(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4, kPlain[(base + index * 3) % kPlainCount]);
    }
}

// ---------------------------------------------------------- 0x006C0DC0

int BlendTableRowCase() {
    using Fn = void(const void*, int, float*, float*, float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c0dc0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned attached = 0; attached < 2; ++attached) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (int index = 0; index < 3; ++index) {
                ResetAll();
                g_blockA.Seed(0x290, kValues[i]);
                if (attached) {
                    g_object.SeedPointer(0x68, g_blockA);
                } else {
                    g_object.SeedNull(0x68);
                }
                // Глобаль-перекрышка одна на обе стороны: она в игре, а не в
                // объекте. Отрицательная её гасит, положительная перебивает
                // поле объекта.
                *reinterpret_cast<float*>(0x008fae40u) =
                    kValues[(i + 4) % kValueCount];

                nfs::math::BlendTableRow(
                    g_object.Ours(), index, Array(g_blockB, true),
                    Array(g_blockB, true) + 4, Array(g_blockC, true),
                    Array(g_blockC, true) + 4);
                original(g_object.Theirs(), index, Array(g_blockB, false),
                         Array(g_blockB, false) + 4, Array(g_blockC, false),
                         Array(g_blockC, false) + 4);

                char name[64];
                snprintf(name, sizeof name, "BlendTableRow[%u]", label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006E83A0

int PublishClampedTripleCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006e83a0);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        nfs::math::PublishClampedTriple(g_object.Ours(), kValues[i]);
        original(g_object.Theirs(), kValues[i]);
        char name[64];
        snprintf(name, sizeof name, "PublishClampedTriple[%u]", i);
        bad += g_object.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00478C40

int AverageAttachedPointsCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00478c40);

    const unsigned char counts[] = {0, 1, 2, 5, 8};
    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            g_object.SeedByte(0x6, counts[c]);
            // Накопитель обнуляется умножением, а не записью: NaN, лежавший
            // там до вызова, оригинал сохраняет. Поэтому он туда и кладётся.
            g_object.Seed(0x10, kQuietValues[i]);
            g_object.Seed(0x14, kQuietValues[(i + 5) % kQuietValueCount]);
            g_object.Seed(0x18, kQuietValues[(i + 9) % kQuietValueCount]);
            for (unsigned p = 0; p < 8; ++p) {
                g_blockA.Seed(kArray + p * 0x10,
                              kQuietValues[(i + p) % kQuietValueCount]);
                g_blockA.Seed(kArray + p * 0x10 + 4,
                              kQuietValues[(i + p * 2) % kQuietValueCount]);
                g_blockA.Seed(kArray + p * 0x10 + 8,
                              kQuietValues[(i + p * 3) % kQuietValueCount]);
            }
            g_object.SeedPointer(0x8, g_blockA, kArray);

            nfs::math::AverageAttachedPoints(g_object.Ours());
            original(g_object.Theirs());
            char name[64];
            snprintf(name, sizeof name, "AverageAttachedPoints[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0046AE40, 0x004693F0

int ClampVectorCase(const char* what, unsigned address, bool returns) {
    using Ret = float* (*)(float*, const float*, const float*);
    using Void = void (*)(float*, const float*, const float*);
    void* const original = reinterpret_cast<void*>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            SeedVector(g_blockA, i);
            SeedVector(g_blockB, j);
            SeedVector(g_blockC, i + j);
            if (returns) {
                float* const mine = nfs::math::ClampVectorBetween(
                    Array(g_blockA, true), Array(g_blockB, true),
                    Array(g_blockC, true));
                float* const theirs = reinterpret_cast<Ret>(original)(
                    Array(g_blockA, false), Array(g_blockB, false),
                    Array(g_blockC, false));
                if (mine != Array(g_blockA, true) ||
                    theirs != Array(g_blockA, false)) {
                    printf("    %s[%u]: ответ не сам вектор\n", what, label);
                    ++bad;
                }
            } else {
                nfs::math::ClampVectorInPlace(Array(g_blockA, true),
                                              Array(g_blockB, true),
                                              Array(g_blockC, true));
                reinterpret_cast<Void>(original)(Array(g_blockA, false),
                                                 Array(g_blockB, false),
                                                 Array(g_blockC, false));
            }
            char name[80];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
        }
    }
    return bad;
}

int ClampVectorBetweenCase() {
    return ClampVectorCase("ClampVectorBetween", 0x0046ae40, true);
}
int ClampVectorInPlaceCase() {
    return ClampVectorCase("ClampVectorInPlace", 0x004693f0, false);
}

// ---------------------------------------------------------- 0x0048E870, 0x0049AAB0, 0x0049C520

// Три адреса, у которых тело байт в байт одно, а соглашение разное: первый
// оставляет аргументы вызывающему, два других снимают их сами. Разобраны все
// три — расхождение соглашения здесь не поймает ни одна проверка, кроме этой.
template <bool Owned>
int PlanarTurnCase(const char* what, unsigned address) {
    using Free = void (*)(const float*, const float*, float*);
    using Owns = void(NFS_STDCALL*)(const float*, const float*, float*);
    void* const original = reinterpret_cast<void*>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        const unsigned count = pass == 0 ? kValueCount : kPlainCount;
        for (unsigned i = 0; i < count; ++i) {
            for (unsigned j = 0; j < count; ++j) {
                ResetAll();
                if (pass == 0) {
                    SeedVector(g_blockA, i);
                    SeedVector(g_blockB, j);
                } else {
                    SeedPlain(g_blockA, i);
                    SeedPlain(g_blockB, j);
                }
                if (Owned) {
                    nfs::math::PublishPlanarTurnOwned(Array(g_blockA, true),
                                                      Array(g_blockB, true),
                                                      Array(g_blockC, true));
                    reinterpret_cast<Owns>(original)(Array(g_blockA, false),
                                                     Array(g_blockB, false),
                                                     Array(g_blockC, false));
                } else {
                    nfs::math::PublishPlanarTurn(Array(g_blockA, true),
                                                 Array(g_blockB, true),
                                                 Array(g_blockC, true));
                    reinterpret_cast<Free>(original)(Array(g_blockA, false),
                                                     Array(g_blockB, false),
                                                     Array(g_blockC, false));
                }
                char name[80];
                snprintf(name, sizeof name, "%s[%u]", what, label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

int PublishPlanarTurnCase() {
    return PlanarTurnCase<false>("PublishPlanarTurn", 0x0048e870);
}
int PublishPlanarTurnOwned49aab0Case() {
    return PlanarTurnCase<true>("PublishPlanarTurnOwned@49aab0", 0x0049aab0);
}
int PublishPlanarTurnOwned49c520Case() {
    return PlanarTurnCase<true>("PublishPlanarTurnOwned@49c520", 0x0049c520);
}

// ---------------------------------------------------------- 0x006C85F0

int PublishSphereFromPairCase() {
    using Fn = void NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c85f0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        const unsigned count = pass == 0 ? kValueCount : kPlainCount;
        for (unsigned i = 0; i < count; ++i) {
            ResetAll();
            for (unsigned index = 0; index < 6; ++index) {
                const float value = pass == 0
                                        ? kValues[(i + index * 2) % kValueCount]
                                        : kPlain[(i + index * 2) % kPlainCount];
                g_blockA.Seed(index * 4, value);
            }
            nfs::math::PublishSphereFromPair(g_object.Ours(), g_blockA.Ours());
            original(g_object.Theirs(), g_blockA.Theirs());
            char name[64];
            snprintf(name, sizeof name, "PublishSphereFromPair[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FD30

int MergeRangeWithRangeCase() {
    using Fn = void(float*, float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045fd30);

    int bad = 0;
    unsigned label = 0;
    // Четыре расстановки: врозь, второй угол на месте первого, оба на месте,
    // и крест-накрест. Оригинал вычитывает оба входящих угла целиком до
    // первой записи именно затем, чтобы вторая и третья работали.
    for (unsigned shape = 0; shape < 4; ++shape) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            SeedVector(g_blockA, i);
            SeedVector(g_blockB, i + 4);
            SeedVector(g_blockC, i + 8);
            SeedVector(g_blockD, i + 12);

            float* const lowOurs = Array(g_blockA, true);
            float* const highOurs = Array(g_blockB, true);
            float* const lowTheirs = Array(g_blockA, false);
            float* const highTheirs = Array(g_blockB, false);

            const float* otherLowOurs = Array(g_blockC, true);
            const float* otherHighOurs = Array(g_blockD, true);
            const float* otherLowTheirs = Array(g_blockC, false);
            const float* otherHighTheirs = Array(g_blockD, false);
            if (shape == 1) {
                otherLowOurs = lowOurs;
                otherLowTheirs = lowTheirs;
            } else if (shape == 2) {
                otherLowOurs = lowOurs;
                otherHighOurs = highOurs;
                otherLowTheirs = lowTheirs;
                otherHighTheirs = highTheirs;
            } else if (shape == 3) {
                otherLowOurs = highOurs;
                otherHighOurs = lowOurs;
                otherLowTheirs = highTheirs;
                otherHighTheirs = lowTheirs;
            }

            nfs::math::MergeRangeWithRange(lowOurs, highOurs, otherLowOurs,
                                           otherHighOurs);
            original(lowTheirs, highTheirs, otherLowTheirs, otherHighTheirs);
            char name[64];
            snprintf(name, sizeof name, "MergeRangeWithRange[%u]", label++);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
            bad += g_blockD.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00493330

int TransformPointsStridedToFourCase() {
    using Fn = void NFS_THISCALL(const void*, int, const void*, int, void*,
                                 int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493330);

    const int counts[] = {0, 1, 2, 4};
    const int sourceStrides[] = {0, 0xc, 0x14};
    const int destStrides[] = {0, 0x10, 0x18};

    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned s = 0; s < 3; ++s) {
            for (unsigned i = 0; i < kPlainCount; ++i) {
                ResetAll();
                for (unsigned index = 0; index < 16; ++index) {
                    g_object.Seed(index * 4,
                                  kPlain[(i + index) % kPlainCount]);
                }
                for (unsigned index = 0; index < 24; ++index) {
                    g_blockA.Seed(kArray + index * 4,
                                  kPlain[(i + index * 3) % kPlainCount]);
                }
                nfs::math::TransformPointsStridedToFour(
                    g_object.Ours(), counts[c], Array(g_blockA, true),
                    sourceStrides[s], Array(g_blockB, true), destStrides[s]);
                original(g_object.Theirs(), counts[c], Array(g_blockA, false),
                         sourceStrides[s], Array(g_blockB, false),
                         destStrides[s]);
                char name[64];
                snprintf(name, sizeof name,
                         "TransformPointsStridedToFour[%u]", label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00494BC0

int UnpackSixteenBitFieldsCase() {
    using Fn = void NFS_THISCALL(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00494bc0);

    if (!MakeWritable(0x009117fcu, 0x10u)) {
        printf("    UnpackSixteenBitFields: глобаль не открылась на запись\n");
        return 1;
    }

    const unsigned short raw[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    const unsigned count = sizeof(raw) / sizeof(raw[0]);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < count; ++i) {
        for (unsigned t = 0; t < kPlainCount; ++t) {
            ResetAll();
            for (unsigned index = 0; index < 6; ++index) {
                g_object.SeedShort(index * 2,
                                   static_cast<short>(raw[(i + index) % count]));
            }
            g_object.SeedByte(0xc, static_cast<unsigned char>(0x80 + i));
            *reinterpret_cast<float*>(0x009117fcu) = kPlain[t];

            nfs::math::UnpackSixteenBitFields(g_object.Ours(),
                                              g_blockA.Ours());
            original(g_object.Theirs(), g_blockA.Theirs());
            char name[64];
            snprintf(name, sizeof name, "UnpackSixteenBitFields[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x004866C0

int ComposeQuaternionsCase() {
    using Fn = void(const float*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004866c0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        const unsigned count = pass == 0 ? kValueCount : kPlainCount;
        for (unsigned i = 0; i < count; ++i) {
            for (unsigned j = 0; j < count; ++j) {
                ResetAll();
                if (pass == 0) {
                    SeedQuiet(g_blockA, i);
                    SeedQuiet(g_blockB, j);
                } else {
                    SeedPlain(g_blockA, i);
                    SeedPlain(g_blockB, j);
                }
                nfs::math::ComposeQuaternions(Array(g_blockA, true),
                                              Array(g_blockB, true),
                                              Array(g_blockC, true));
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false));
                char name[64];
                snprintf(name, sizeof name, "ComposeQuaternions[%u]", label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00494D10

int UnpackAxisAndBlendCase() {
    using Fn = void NFS_THISCALL(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00494d10);

    const char axes[] = {0, 1, 2, -1};
    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < sizeof(axes) / sizeof(axes[0]); ++a) {
        for (unsigned i = 0; i < 16; ++i) {
            for (unsigned t = 0; t < kPlainCount; ++t) {
                ResetAll();
                g_object.SeedByte(0x0,
                                  static_cast<unsigned char>(i * 0x11 + a));
                g_blockA.Seed(0x8, kPlain[t]);
                g_blockA.Seed(0xc, kPlain[(t + 2) % kPlainCount]);
                g_blockA.Seed(0x10, kPlain[(t + 4) % kPlainCount]);
                g_blockA.Seed(0x14, kPlain[(t + 6) % kPlainCount]);
                g_blockA.SeedByte(0x18, static_cast<unsigned char>(axes[a]));

                nfs::math::UnpackAxisAndBlend(g_object.Ours(), g_blockA.Ours(),
                                              g_blockB.Ours());
                original(g_object.Theirs(), g_blockA.Theirs(),
                         g_blockB.Theirs());
                char name[64];
                snprintf(name, sizeof name, "UnpackAxisAndBlend[%u]", label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00496C10

int LerpFourAndNormaliseCase() {
    using Fn = void NFS_REGPARM3(const float*, const float*, float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00496c10);

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        const unsigned count = pass == 0 ? kValueCount : kPlainCount;
        for (unsigned i = 0; i < count; ++i) {
            for (unsigned j = 0; j < count; ++j) {
                ResetAll();
                const float fraction =
                    pass == 0 ? kValues[j] : kPlain[j];
                if (pass == 0) {
                    SeedVector(g_blockA, i);
                    SeedVector(g_blockB, i + 5);
                } else {
                    SeedPlain(g_blockA, i);
                    SeedPlain(g_blockB, i + 5);
                }
                nfs::math::LerpFourAndNormalise(Array(g_blockA, true),
                                                Array(g_blockB, true),
                                                Array(g_blockC, true),
                                                fraction);
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false), fraction);
                char name[64];
                snprintf(name, sizeof name, "LerpFourAndNormalise[%u]",
                         label++);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
                bad += g_blockC.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00729F30

int FirstNotFartherThanSecondCase() {
    using Fn = bool(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00729f30);

    if (!MakeWritable(0x009a3b40u, 0x10u)) {
        printf("    FirstNotFartherThanSecond: точка не открылась на запись\n");
        return 1;
    }

    int bad = 0;
    unsigned label = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        const unsigned count = pass == 0 ? kValueCount : kPlainCount;
        for (unsigned i = 0; i < count; ++i) {
            for (unsigned j = 0; j < count; ++j) {
                ResetAll();
                for (unsigned index = 0; index < 3; ++index) {
                    const float mine =
                        pass == 0 ? kValues[(i + index) % kValueCount]
                                  : kPlain[(i + index) % kPlainCount];
                    const float other =
                        pass == 0 ? kValues[(j + index * 2) % kValueCount]
                                  : kPlain[(j + index * 2) % kPlainCount];
                    g_object.Seed(0x58 + index * 4, mine);
                    g_blockA.Seed(0x58 + index * 4, other);
                    *reinterpret_cast<float*>(0x009a3b40u + index * 4) =
                        pass == 0 ? kValues[(i + j) % kValueCount]
                                  : kPlain[(i + j) % kPlainCount];
                }
                const bool mine = nfs::math::FirstNotFartherThanSecond(
                    g_object.Ours(), g_blockA.Ours());
                const bool theirs =
                    original(g_object.Theirs(), g_blockA.Theirs());
                bad += CompareBool("FirstNotFartherThanSecond", label++, mine,
                                   theirs);
                bad += g_object.Compare("FirstNotFartherThanSecond(первый)");
                bad += g_blockA.Compare("FirstNotFartherThanSecond(второй)");
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x004935C0

int RotateVectorByMatrixCase() {
    using Fn = void NFS_THISCALL(const void*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004935c0);

    int bad = 0;
    unsigned label = 0;
    // Врозь и на месте: у оригинала это два тела подряд, и выбор между ними
    // идёт по равенству указателей, а не по перекрытию.
    for (unsigned inPlace = 0; inPlace < 2; ++inPlace) {
        for (unsigned pass = 0; pass < 2; ++pass) {
            const unsigned count = pass == 0 ? kValueCount : kPlainCount;
            for (unsigned i = 0; i < count; ++i) {
                ResetAll();
                for (unsigned index = 0; index < 16; ++index) {
                    g_object.Seed(index * 4,
                                  pass == 0
                                      ? kValues[(i + index) % kValueCount]
                                      : kPlain[(i + index) % kPlainCount]);
                }
                if (pass == 0) {
                    SeedVector(g_blockA, i, 3);
                } else {
                    SeedPlain(g_blockA, i, 3);
                }
                float* const outOurs =
                    inPlace ? Array(g_blockA, true) : Array(g_blockB, true);
                float* const outTheirs =
                    inPlace ? Array(g_blockA, false) : Array(g_blockB, false);

                nfs::math::RotateVectorByMatrix(g_object.Ours(),
                                                Array(g_blockA, true),
                                                outOurs);
                original(g_object.Theirs(), Array(g_blockA, false), outTheirs);
                char name[64];
                snprintf(name, sizeof name, "RotateVectorByMatrix[%u]",
                         label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006c0dc0, "BlendTableRow", BlendTableRowCase);
NFS_DIFF_CASE(0x006e83a0, "PublishClampedTriple", PublishClampedTripleCase);
NFS_DIFF_CASE(0x00478c40, "AverageAttachedPoints", AverageAttachedPointsCase);
NFS_DIFF_CASE(0x0046ae40, "ClampVectorBetween", ClampVectorBetweenCase);
NFS_DIFF_CASE(0x004693f0, "ClampVectorInPlace", ClampVectorInPlaceCase);
NFS_DIFF_CASE(0x0048e870, "PublishPlanarTurn", PublishPlanarTurnCase);
NFS_DIFF_CASE(0x0049aab0, "PublishPlanarTurnOwned@49aab0",
              PublishPlanarTurnOwned49aab0Case);
NFS_DIFF_CASE(0x0049c520, "PublishPlanarTurnOwned@49c520",
              PublishPlanarTurnOwned49c520Case);
NFS_DIFF_CASE(0x006c85f0, "PublishSphereFromPair", PublishSphereFromPairCase);
NFS_DIFF_CASE(0x0045fd30, "MergeRangeWithRange", MergeRangeWithRangeCase);
NFS_DIFF_CASE(0x00493330, "TransformPointsStridedToFour",
              TransformPointsStridedToFourCase);
NFS_DIFF_CASE(0x00494bc0, "UnpackSixteenBitFields",
              UnpackSixteenBitFieldsCase);
NFS_DIFF_CASE(0x004866c0, "ComposeQuaternions", ComposeQuaternionsCase);
NFS_DIFF_CASE(0x00494d10, "UnpackAxisAndBlend", UnpackAxisAndBlendCase);
NFS_DIFF_CASE(0x00496c10, "LerpFourAndNormalise", LerpFourAndNormaliseCase);
NFS_DIFF_CASE(0x00729f30, "FirstNotFartherThanSecond",
              FirstNotFartherThanSecondCase);
NFS_DIFF_CASE(0x004935c0, "RotateVectorByMatrix", RotateVectorByMatrixCase);

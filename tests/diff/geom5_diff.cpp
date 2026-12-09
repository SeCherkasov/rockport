#include "case.h"
#include "core/original.h"
#include "game/math/vectors/normalisethreeorcopy.h"
#include "game/world/roads/roadspline.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom5.cpp — двенадцати подмен пятой полосы:
// распаковка направления, ряд для корня, два зажима, две нормировки, шаг
// пружины и три сравнения.
//
// Полоса замечательна тем же, что и шестая: наружу не зовёт ни одна из
// двенадцати. Глобалей две — масштаб направления `0x009b3950` (он лежит за
// концом сырых байт `.data` и потому требует `MakeWritable`) и множитель пары
// `0x00905ce4`; обе сеются здесь же, потому что оставленный нулём масштаб
// обнуляет всё выражение и разбор перестаёт спрашивать.
//
// Округлений посреди выражения в полосе четыре, и все четыре живые:
// `0x004b072f` (частное перечитывается под второй зажим и под запись),
// `0x006a033a` (сумма перечитывается под ответ), `0x0045f43d` (длина
// перечитывается и под сравнение, и под деление) и два в `LerpThree` —
// `0x004696e6` (третья разность) и `0x004696ef` (первое произведение).
// Первое из них тем и замечательно, что сравнение идёт по широкому значению,
// а в дело идёт округлённое: разбор обязан пройти границы зажима, иначе
// вопрос не задан.

namespace nfs::math {

float RootOfOnePlus(float value);
void NFS_THISCALL PublishClampedInterpolation(void* self);
float MapBetweenBounds(float low, float high, float first, float second,
                       float value);
int SecondPairNotBelowFirst(const void* first, const void* second);
bool FieldPairWithinTolerance(const void* first, int firstIndex,
                              const void* second, int secondIndex);
float NFS_THISCALL PublishSplitAndHeadroom(void* self, float* out);
bool NFS_THISCALL PointInsideShrunkSphere(const void* self, const float* point,
                                          float margin);
void NormalisePlanarScaled(float* result, const float* source, float scale);
void LerpThree(float* result, const float* from, const float* to,
               float fraction);
void StepSpring(void* self);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareInt;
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

Twin<0x200> g_object;
Twin<0x200> g_blockA;
Twin<0x200> g_blockB;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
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

// Тот же набор без сигнального NaN — там, где в одно выражение приходят два
// не-числа и ответ выбирает x87, а не мы; почему, написано в `twin.h`.
template <unsigned Size>
void SeedQuiet(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4,
                   kQuietValues[(base + index * 3) % kQuietValueCount]);
    }
}

// Обычные числа: там, где считается длина или частное, один NaN на входе
// делает ответом NaN всё, и ветка ниже не проверяется.
const float kPlain[] = {0.0f,  1.0f,   -1.0f,  0.5f,  -0.25f,
                        3.0f,  -7.5f,  100.0f, 1e-8f, 1e8f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

template <unsigned Size>
void SeedPlain(Twin<Size>& block, unsigned base, unsigned count = 4) {
    for (unsigned index = 0; index < count; ++index) {
        block.Seed(kArray + index * 4, kPlain[(base + index * 3) % kPlainCount]);
    }
}

// ---------------------------------------------------------- 0x007647E0

int UnpackScaledDirectionCase() {
    using Fn = void NFS_THISCALL(const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007647e0);

    // Масштаб лежит за концом сырых байт `.data`: без этого он читается нулём
    // у обеих сторон, и произведение перестаёт что-либо спрашивать.
    if (!MakeWritable(0x009b3950u, 0x10u)) {
        printf("    UnpackScaledDirection: не открыть 0x009b3950\n");
        return 1;
    }

    const unsigned char bytes[] = {0x00, 0x01, 0x7f, 0x80, 0xfe, 0xff};
    const unsigned short words[] = {0, 1, 0x7fff, 0x8000, 0xffff};
    const float scales[] = {0.0f, 1.0f, -0.25f, 1e30f, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(scales) / sizeof(scales[0]); ++s) {
        for (unsigned w = 0; w < sizeof(words) / sizeof(words[0]); ++w) {
            for (unsigned b = 0; b < sizeof(bytes) / sizeof(bytes[0]); ++b) {
                ResetAll();
                *reinterpret_cast<float*>(0x009b3950u) = scales[s];
                g_object.SeedWord(0x0c, words[w]);
                g_object.SeedByte(0x10, bytes[b]);
                g_object.SeedByte(0x11, bytes[(b + 2) % sizeof(bytes)]);
                g_object.SeedByte(0x12, bytes[(b + 4) % sizeof(bytes)]);

                nfs::math::UnpackScaledDirection(g_object.Ours(),
                                                 Array(g_blockA, true));
                original(g_object.Theirs(), Array(g_blockA, false));

                char name[64];
                snprintf(name, sizeof name, "UnpackScaledDirection[%u]",
                         label++);
                bad += g_blockA.Compare(name);
            }
        }
    }
    // Writing out[0] here overwrites the packed y/z bytes. Both must have
    // been read already, as in 0x007647EE/0x007647F5 before 0x00764822.
    ResetAll();
    *reinterpret_cast<float*>(0x009b3950u) = 1.0f;
    g_object.SeedWord(0x0c, 1u);
    g_object.SeedByte(0x10, 1u);
    g_object.SeedByte(0x11, 2u);
    g_object.SeedByte(0x12, 3u);
    float* const ours_overlap = reinterpret_cast<float*>(
        static_cast<char*>(g_object.Ours()) + 0x10);
    float* const theirs_overlap = reinterpret_cast<float*>(
        static_cast<char*>(g_object.Theirs()) + 0x10);
    nfs::math::UnpackScaledDirection(g_object.Ours(), ours_overlap);
    original(g_object.Theirs(), theirs_overlap);
    bad += g_object.Compare("UnpackScaledDirection overlapping packed bytes");
    return bad;
}

// ---------------------------------------------------------- 0x008263E1

int RootOfOnePlusCase() {
    using Fn = float(float);
    Fn* const original = nfs::OriginalAt<Fn>(0x008263e1);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        const float ours = nfs::math::RootOfOnePlus(kValues[i]);
        const float theirs = original(kValues[i]);
        bad += CompareOne("RootOfOnePlus", label++, ours, theirs);
    }
    // Ряд имеет смысл на малых значениях: там разница между широким и
    // округлённым была бы видна, если бы она где-то в нём была.
    const float small[] = {1e-7f, -1e-7f, 0.001f, -0.001f, 0.1f, -0.1f,
                           0.9f,  -0.9f,  1.5f,   -1.5f};
    for (unsigned i = 0; i < sizeof(small) / sizeof(small[0]); ++i) {
        const float ours = nfs::math::RootOfOnePlus(small[i]);
        const float theirs = original(small[i]);
        bad += CompareOne("RootOfOnePlus", label++, ours, theirs);
    }
    return bad;
}

// ---------------------------------------------------------- 0x004B0720

int PublishClampedInterpolationCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b0720);

    // Границы зажима надо пройти по обе стороны: сравнение с нулём идёт по
    // широкому частному, а сравнение с единицей и вся дальнейшая работа — по
    // округлённому. Различить их можно только значением, у которого широкое и
    // округлённое лежат по разные стороны границы, — отсюда третья ножка,
    // подобранная так, чтобы частное садилось на единицу почти точно.
    const float lows[] = {0.0f, 1.0f, -3.0f, 10.0f};
    const float highs[] = {1.0f, 1.0f, 5.0f, -10.0f};
    const float points[] = {-1.0f, 0.0f, 0.25f, 0.5f, 1.0f,
                            2.0f,  3.0f, 5.0f,  kNaN, kInf};

    int bad = 0;
    unsigned label = 0;
    for (unsigned e = 0; e < sizeof(lows) / sizeof(lows[0]); ++e) {
        for (unsigned p = 0; p < sizeof(points) / sizeof(points[0]); ++p) {
            for (unsigned i = 0; i < kPlainCount; ++i) {
                ResetAll();
                g_object.Seed(0x00, kPlain[i]);
                g_object.Seed(0x04, kPlain[(i + 4) % kPlainCount]);
                g_object.Seed(0x08, lows[e]);
                g_object.Seed(0x0c, highs[e]);
                g_object.Seed(0x10, points[p]);

                nfs::math::PublishClampedInterpolation(g_object.Ours());
                original(g_object.Theirs());

                char name[64];
                snprintf(name, sizeof name, "PublishClampedInterpolation[%u]",
                         label++);
                bad += g_object.Compare(name);
            }
        }
    }
    // Отдельно — тройки, у которых частное садится ровно на границу: седьмая
    // часть, треть и десятая, посчитанные широко и округлённые, границу
    // проходят по-разному.
    const float thirds[] = {3.0f, 7.0f, 10.0f, 49.0f, 1e-8f};
    for (unsigned t = 0; t < sizeof(thirds) / sizeof(thirds[0]); ++t) {
        ResetAll();
        g_object.Seed(0x00, 2.0f);
        g_object.Seed(0x04, 5.0f);
        g_object.Seed(0x08, 0.0f);
        g_object.Seed(0x0c, thirds[t]);
        g_object.Seed(0x10, thirds[t]);
        nfs::math::PublishClampedInterpolation(g_object.Ours());
        original(g_object.Theirs());
        char name[64];
        snprintf(name, sizeof name, "PublishClampedInterpolation[%u]", label++);
        bad += g_object.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00564FB0

int MapBetweenBoundsCase() {
    using Fn = float(float, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00564fb0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            const float low = kValues[i];
            const float high = kValues[j];
            const float first = kPlain[(i + j) % kPlainCount];
            const float second = kPlain[(i + 3) % kPlainCount];
            for (unsigned v = 0; v < kValueCount; ++v) {
                const float ours = nfs::math::MapBetweenBounds(
                    low, high, first, second, kValues[v]);
                const float theirs =
                    original(low, high, first, second, kValues[v]);
                bad += CompareOne("MapBetweenBounds", label++, ours, theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00764F80

int SecondPairNotBelowFirstCase() {
    using Fn = int(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00764f80);

    if (!MakeWritable(0x00905ce4u, 0x10u)) {
        printf("    SecondPairNotBelowFirst: не открыть 0x00905ce4\n");
        return 1;
    }

    const unsigned short words[] = {0, 1, 2, 0x7fff, 0x8000, 0xffff};
    const float scales[] = {0.25f, 0.0f, -1.0f, 1e30f, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(scales) / sizeof(scales[0]); ++s) {
        for (unsigned a = 0; a < sizeof(words) / sizeof(words[0]); ++a) {
            for (unsigned b = 0; b < sizeof(words) / sizeof(words[0]); ++b) {
                ResetAll();
                *reinterpret_cast<float*>(0x00905ce4u) = scales[s];
                g_object.SeedWord(0x0c, 0);
                g_blockA.SeedWord(0x0c, 0);
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_object.Ours()) + 0x0e) = words[a];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_object.Theirs()) + 0x0e) = words[a];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_object.Ours()) + 0x10) =
                    words[(a + 2) % (sizeof(words) / sizeof(words[0]))];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_object.Theirs()) + 0x10) =
                    words[(a + 2) % (sizeof(words) / sizeof(words[0]))];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_blockA.Ours()) + 0x0e) = words[b];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_blockA.Theirs()) + 0x0e) = words[b];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_blockA.Ours()) + 0x10) =
                    words[(b + 3) % (sizeof(words) / sizeof(words[0]))];
                *reinterpret_cast<unsigned short*>(
                    static_cast<char*>(g_blockA.Theirs()) + 0x10) =
                    words[(b + 3) % (sizeof(words) / sizeof(words[0]))];

                const int ours = nfs::math::SecondPairNotBelowFirst(
                    g_object.Ours(), g_blockA.Ours());
                const int theirs =
                    original(g_object.Theirs(), g_blockA.Theirs());
                bad += CompareInt("SecondPairNotBelowFirst", label++, ours,
                                  theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0046D200

int FieldPairWithinToleranceCase() {
    using Fn = bool(const void*, int, const void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046d200);

    // Ответ решают два сравнения с тысячной, и оба у оригинала записаны так,
    // что не-число проходит их насквозь. Разность подбирается вокруг самой
    // тысячной: чуть меньше, ровно, чуть больше.
    const float around[] = {0.0f,     0.0005f, 0.001f, 0.0010001f,
                            0.002f,   -0.001f, -0.002f, kNaN,
                            kInf,     kNegInf, kNegZero};

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < sizeof(around) / sizeof(around[0]); ++a) {
        for (unsigned b = 0; b < sizeof(around) / sizeof(around[0]); ++b) {
            for (int index = 0; index < 2; ++index) {
                ResetAll();
                g_object.Seed(0x64 + index * 4, around[a]);
                g_object.Seed(0x6c + index * 4, around[b]);
                g_blockA.Seed(0x64, 0.0f);
                g_blockA.Seed(0x68, 0.0f);
                g_blockA.Seed(0x6c, 0.0f);
                g_blockA.Seed(0x70, 0.0f);

                const bool ours = nfs::math::FieldPairWithinTolerance(
                    g_object.Ours(), index, g_blockA.Ours(), 0);
                const bool theirs =
                    original(g_object.Theirs(), index, g_blockA.Theirs(), 0);
                bad += CompareBool("FieldPairWithinTolerance", label++, ours,
                                   theirs);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005C67F0

int NormaliseThreeOrCopyCase() {
    using Fn = nfs::math::NormaliseThreeOrCopyFn;
    Fn* const original = nfs::OriginalAt<Fn>(0x005c67f0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        SeedVector(g_blockA, i, 3);
        nfs::math::NormaliseThreeOrCopy(Array(g_blockA, true),
                                        Array(g_blockB, true));
        original(Array(g_blockA, false), Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "NormaliseThreeOrCopy[%u]", label++);
        bad += g_blockA.Compare(name);
        bad += g_blockB.Compare(name);
    }
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 3);
        nfs::math::NormaliseThreeOrCopy(Array(g_blockA, true),
                                        Array(g_blockB, true));
        original(Array(g_blockA, false), Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "NormaliseThreeOrCopy[%u]", label++);
        bad += g_blockA.Compare(name);
        bad += g_blockB.Compare(name);
    }
    // На месте: оригинал такое допускает — копия идёт словами, а нормировка
    // читает источник заново после каждой записи.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 3);
        nfs::math::NormaliseThreeOrCopy(Array(g_blockA, true),
                                        Array(g_blockA, true));
        original(Array(g_blockA, false), Array(g_blockA, false));
        char name[64];
        snprintf(name, sizeof name, "NormaliseThreeOrCopy[на месте %u]",
                 label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x006A02F0

int PublishSplitAndHeadroomCase() {
    using Fn = float NFS_THISCALL(void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006a02f0);

    const int states[] = {0, 1, 2, 3, -2};
    // Потолок и поднятая сумма сходятся у самой границы: сравнение идёт по
    // широкой сумме, а в ответ уходит округлённая.
    const float ceilings[] = {0.0f, 1000.0f, 500.0f, 1e-8f, kNaN, kInf};
    const float floors[] = {0.0f, -1000.0f, 499.0f, 1.0f, kNaN, kNegInf};
    const float carried[] = {0.0f, 1.0f, -1e9f, 1e9f, kNaN, 3.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(states) / sizeof(states[0]); ++s) {
        for (unsigned c = 0; c < sizeof(ceilings) / sizeof(ceilings[0]); ++c) {
            for (unsigned k = 0; k < sizeof(carried) / sizeof(carried[0]); ++k) {
                ResetAll();
                g_object.SeedWord(0x14, static_cast<unsigned>(states[s]));
                g_object.SeedPointer(0xdc, g_blockA);
                g_object.Seed(0x120, carried[k]);
                g_blockA.Seed(0x58, ceilings[c]);
                g_blockA.Seed(0x5c, floors[c]);

                const float ours = nfs::math::PublishSplitAndHeadroom(
                    g_object.Ours(), Array(g_blockB, true));
                const float theirs = original(g_object.Theirs(),
                                              Array(g_blockB, false));
                char name[64];
                snprintf(name, sizeof name, "PublishSplitAndHeadroom[%u]",
                         label);
                bad += CompareOne("PublishSplitAndHeadroom", label++, ours,
                                  theirs);
                bad += g_blockB.Compare(name);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00763000

int PointInsideShrunkSphereCase() {
    using Fn = bool NFS_THISCALL(const void*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00763000);

    const float margins[] = {0.0f, 1.0f, -1.0f, 100.0f, kNaN, kInf, kNegZero};

    int bad = 0;
    unsigned label = 0;
    for (unsigned m = 0; m < sizeof(margins) / sizeof(margins[0]); ++m) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            g_object.Seed(0x20, kQuietValues[i]);
            g_object.Seed(0x24, kQuietValues[(i + 4) % kQuietValueCount]);
            g_object.Seed(0x28, kQuietValues[(i + 8) % kQuietValueCount]);
            g_object.Seed(0x2c, kPlain[i % kPlainCount]);
            SeedQuiet(g_blockA, i + 1, 3);

            const bool ours = nfs::math::PointInsideShrunkSphere(
                g_object.Ours(), Array(g_blockA, true), margins[m]);
            const bool theirs = original(g_object.Theirs(),
                                         Array(g_blockA, false), margins[m]);
            bad += CompareBool("PointInsideShrunkSphere", label++, ours,
                               theirs);
        }
    }
    // И на обычных числах, где ветка «внутри» действительно достигается.
    for (unsigned m = 0; m < sizeof(margins) / sizeof(margins[0]); ++m) {
        for (unsigned i = 0; i < kPlainCount; ++i) {
            ResetAll();
            g_object.Seed(0x20, 0.0f);
            g_object.Seed(0x24, 0.0f);
            g_object.Seed(0x28, 0.0f);
            g_object.Seed(0x2c, 3.0f);
            SeedPlain(g_blockA, i, 3);

            const bool ours = nfs::math::PointInsideShrunkSphere(
                g_object.Ours(), Array(g_blockA, true), margins[m]);
            const bool theirs = original(g_object.Theirs(),
                                         Array(g_blockA, false), margins[m]);
            bad += CompareBool("PointInsideShrunkSphere", label++, ours,
                               theirs);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045F420

int NormalisePlanarScaledCase() {
    using Fn = void(float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f420);

    // Длина делится на масштаб, округляется и в таком виде идёт и в сравнение
    // с нулём, и в деление. Масштаб бесконечный даёт ровный ноль — это и есть
    // вторая ветка; NaN туда не уходит.
    const float scales[] = {1.0f, 2.0f, -1.0f, 0.0f, kInf, kNegInf, kNaN,
                            1e30f, 1e-30f, 3.0f, 7.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(scales) / sizeof(scales[0]); ++s) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            SeedVector(g_blockA, i, 2);
            nfs::math::NormalisePlanarScaled(Array(g_blockB, true),
                                             Array(g_blockA, true), scales[s]);
            original(Array(g_blockB, false), Array(g_blockA, false), scales[s]);
            char name[64];
            snprintf(name, sizeof name, "NormalisePlanarScaled[%u]", label++);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
        for (unsigned i = 0; i < kPlainCount; ++i) {
            ResetAll();
            SeedPlain(g_blockA, i, 2);
            nfs::math::NormalisePlanarScaled(Array(g_blockB, true),
                                             Array(g_blockA, true), scales[s]);
            original(Array(g_blockB, false), Array(g_blockA, false), scales[s]);
            char name[64];
            snprintf(name, sizeof name, "NormalisePlanarScaled[%u]", label++);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    // На месте: оригинал пишет приёмник, читая источник тем же указателем.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 2);
        nfs::math::NormalisePlanarScaled(Array(g_blockA, true),
                                         Array(g_blockA, true), 2.0f);
        original(Array(g_blockA, false), Array(g_blockA, false), 2.0f);
        char name[64];
        snprintf(name, sizeof name, "NormalisePlanarScaled[на месте %u]",
                 label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x004696C0

int LerpThreeCase() {
    using Fn = void(float*, const float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x004696c0);

    const float fractions[] = {0.0f, 0.5f, 1.0f, -1.0f, 2.0f,
                               kNaN, kInf, 1e-30f, 0.1f, 1.0f / 3.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned f = 0; f < sizeof(fractions) / sizeof(fractions[0]); ++f) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            ResetAll();
            SeedQuiet(g_blockA, i, 3);
            SeedQuiet(g_blockB, i + 5, 3);
            nfs::math::LerpThree(Array(g_object, true), Array(g_blockA, true),
                                 Array(g_blockB, true), fractions[f]);
            original(Array(g_object, false), Array(g_blockA, false),
                     Array(g_blockB, false), fractions[f]);
            char name[64];
            snprintf(name, sizeof name, "LerpThree[%u]", label++);
            bad += g_object.Compare(name);
        }
        // Обычные числа с длинным хвостом мантиссы: округление третьей
        // разности и первого произведения видно только на них.
        for (unsigned i = 0; i < kPlainCount; ++i) {
            ResetAll();
            g_blockA.Seed(kArray + 0, 1.0f / 3.0f);
            g_blockA.Seed(kArray + 4, 1e-8f);
            g_blockA.Seed(kArray + 8, kPlain[i]);
            g_blockB.Seed(kArray + 0, 1.0f / 7.0f);
            g_blockB.Seed(kArray + 4, 1e8f);
            g_blockB.Seed(kArray + 8, kPlain[(i + 3) % kPlainCount]);
            nfs::math::LerpThree(Array(g_object, true), Array(g_blockA, true),
                                 Array(g_blockB, true), fractions[f]);
            original(Array(g_object, false), Array(g_blockA, false),
                     Array(g_blockB, false), fractions[f]);
            char name[64];
            snprintf(name, sizeof name, "LerpThree[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    // На месте: приёмник совпадает с источником, а третья координата взята
    // словом до всякой записи — оригинал это и допускает.
    for (unsigned i = 0; i < kPlainCount; ++i) {
        ResetAll();
        SeedPlain(g_blockA, i, 3);
        SeedPlain(g_blockB, i + 2, 3);
        nfs::math::LerpThree(Array(g_blockA, true), Array(g_blockA, true),
                             Array(g_blockB, true), 0.25f);
        original(Array(g_blockA, false), Array(g_blockA, false),
                 Array(g_blockB, false), 0.25f);
        char name[64];
        snprintf(name, sizeof name, "LerpThree[на месте %u]", label++);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x0046C550

int StepSpringCase() {
    using Fn = void(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046c550);

    const short states[] = {0, 1, 2, 3, -1};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(states) / sizeof(states[0]); ++s) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_object.Seed(0x00, kValues[i]);
            g_object.Seed(0x04, kValues[(i + 3) % kValueCount]);
            g_object.Seed(0x08, kValues[(i + 7) % kValueCount]);
            g_object.SeedWord(0x20, 0x11223344u);
            g_object.Seed(0x24, kValues[(i + 11) % kValueCount]);
            g_object.SeedShort(0x28, states[s]);

            nfs::math::StepSpring(g_object.Ours());
            original(g_object.Theirs());

            char name[64];
            snprintf(name, sizeof name, "StepSpring[%u]", label++);
            bad += g_object.Compare(name);
        }
        // Обычные числа: только на них пружина доходит до порога в миллионную
        // и гасит состояние.
        for (unsigned i = 0; i < kPlainCount; ++i) {
            for (unsigned step = 0; step < 4; ++step) {
                ResetAll();
                g_object.Seed(0x00, kPlain[i]);
                g_object.Seed(0x04, kPlain[(i + 2) % kPlainCount] * 1e-7f);
                g_object.Seed(0x08, kPlain[i] + 1e-7f);
                g_object.SeedWord(0x20, 0x11223344u);
                g_object.Seed(0x24, 0.25f * static_cast<float>(step + 1));
                g_object.SeedShort(0x28, states[s]);

                nfs::math::StepSpring(g_object.Ours());
                original(g_object.Theirs());

                char name[64];
                snprintf(name, sizeof name, "StepSpring[%u]", label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007647e0, "UnpackScaledDirection", UnpackScaledDirectionCase);
NFS_DIFF_CASE(0x008263e1, "RootOfOnePlus", RootOfOnePlusCase);
NFS_DIFF_CASE(0x004b0720, "PublishClampedInterpolation",
              PublishClampedInterpolationCase);
NFS_DIFF_CASE(0x00564fb0, "MapBetweenBounds", MapBetweenBoundsCase);
NFS_DIFF_CASE(0x00764f80, "SecondPairNotBelowFirst",
              SecondPairNotBelowFirstCase);
NFS_DIFF_CASE(0x0046d200, "FieldPairWithinTolerance",
              FieldPairWithinToleranceCase);
NFS_DIFF_CASE(0x005c67f0, "NormaliseThreeOrCopy", NormaliseThreeOrCopyCase);
NFS_DIFF_CASE(0x006a02f0, "PublishSplitAndHeadroom",
              PublishSplitAndHeadroomCase);
NFS_DIFF_CASE(0x00763000, "PointInsideShrunkSphere",
              PointInsideShrunkSphereCase);
NFS_DIFF_CASE(0x0045f420, "NormalisePlanarScaled", NormalisePlanarScaledCase);
NFS_DIFF_CASE(0x004696c0, "LerpThree", LerpThreeCase);
NFS_DIFF_CASE(0x0046c550, "StepSpring", StepSpringCase);

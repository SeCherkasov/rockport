#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom4.cpp — двадцати двух подмен полосы, где
// начинается геометрия: два предиката пересечения, две нормализации, три
// матрицы поворота и десяток мелких переносчиков полей.
//
// Полоса стоит стенда по двум причинам, и обе видны только прогоном.
//
// Первая — тригонометрия. Три матрицы поворота берут косинус от значения,
// которое ни разу не округлялось до float, и синус от того же значения уже
// округлённым: оригинал кладёт произведение в память (`fst`, не `fstp`),
// снимает косинус с того, что осталось на стеке, и перезагружает для синуса.
// Разница между широким и округлённым видна в последних битах ответа, а
// побайтное сравнение только такие и ловит. Ни одна механическая проверка её
// не видит: операнд `ret` сходится, адреса сходятся, регистры сходятся.
//
// Вторая — граница. `ConvertShortsToFloats` при нулевом счёте прогоняет
// развёрнутое тело по словам ПЕРЕД массивами, и оригинал делает ровно то же.
// Проверить это можно, только дав обеим сторонам одинаковый мусор до начала
// массива, — потому и здесь массивы лежат в середине блока, а сравнивается
// блок целиком.

namespace nfs::math {

void NFS_THISCALL UnpackPointAndScaledBytes(const void* self, void* point,
                                           float* scaled);
void NormaliseQuaternionInPlace(float* quaternion);
void NFS_THISCALL StoreBoundedInputs(void* self, float first, float second);
void ConvertShortsToFloats(int count, const short* source, float* destination);
bool NFS_STDCALL SphereOverlapsColumn(const float* point, float radius,
                                      const void* body);
bool NFS_STDCALL ExtentsOverlapColumn(const float* point, float radius,
                                      float above, float below,
                                      const void* body);
void NFS_THISCALL ScaleFieldsByComplement(void* self, float amount);
void RestoreQuaternionScalar(int negative, float* quaternion);
void GuardedDifferenceAndInverseSquare(const float* from, const float* to,
                                       float* inverse, float* difference);
void GuardedPlanarDifferenceAndInverseSquare(const float* from,
                                             const float* to, float* inverse,
                                             float* difference);
void AccumulateScaledPlanarRows(float* destination, const float* source,
                                float scale);
int PointWithinReferenceSlab(const float* point);
void NFS_THISCALL PublishViewportMetrics(void* self, void* target);
void MakeTurnAboutFirstAxis(float* matrix, float turns);
void MakeTurnAboutSecondAxis(float* matrix, float turns);
void MakeTurnAboutThirdAxis(float* matrix, float turns);
void NFS_THISCALL AdvanceBothPointsAlongDelta(void* self, float step);
void NFS_THISCALL ArmTimedEvent(void* self, float duration, char selector,
                                char second, char third);
int BoxContainsBox(const float* low, const float* high, const float* innerLow,
                   const float* innerHigh);
int BoxesOverlap(const float* low, const float* high, const float* otherLow,
                 const float* otherHigh);
float RatioFromField(const void* self);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareInt;
using ::nfs::diff::CompareOne;
using ::nfs::diff::CompareWideOne;
using ::nfs::diff::Constant;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kSignallingNaN;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

// Объект и четыре блока, на которые он ссылается. Первый блок шире прочих:
// `PublishViewportMetrics` читает у него слово по +0x284.
Twin<0x400> g_object;
Twin<0x400> g_blockA;
Twin<0x200> g_blockB;
Twin<0x200> g_blockC;
Twin<0x200> g_blockD;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
    g_blockC.Fill(0x3c);
    g_blockD.Fill(0x63);
}

// Массивы кладутся не в начало блока нарочно: у половины здешних функций
// ошибка на единицу выходит за край, и увидеть её можно только по байтам
// перед массивом и за ним.
const unsigned kArray = 0x80;

template <unsigned Size>
float* Array(Twin<Size>& block, bool ours) {
    return reinterpret_cast<float*>(
        static_cast<char*>(ours ? block.Ours() : block.Theirs()) + kArray);
}

template <unsigned Size>
void SeedVector(Twin<Size>& block, unsigned base) {
    for (unsigned index = 0; index < 4; ++index) {
        block.Seed(kArray + index * 4, kValues[(base + index * 3) % kValueCount]);
    }
}

// ---------------------------------------------------------- 0x00722030

int UnpackPointAndScaledBytesCase() {
    using Fn = void NFS_THISCALL(const void*, void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00722030);

    int bad = 0;
    unsigned label = 0;
    for (unsigned skipped = 0; skipped < 2; ++skipped) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_object.SeedWord(0x00, 0xdeadbeefu);
            g_object.Seed(0x04, kValues[i]);
            g_object.Seed(0x08, kValues[(i + 7) % kValueCount]);
            // Все три байта берутся крайними: -128 и 127 сдвинуты знаком, а
            // 0 и -1 различают знаковое чтение от беззнакового.
            g_object.SeedByte(0x0c, 0x80);
            g_object.SeedByte(0x0d, 0x7f);
            g_object.SeedByte(0x0e, static_cast<unsigned char>(i * 17));

            nfs::math::UnpackPointAndScaledBytes(
                g_object.Ours(), g_blockA.Ours(),
                skipped ? nullptr : Array(g_blockB, true));
            original(g_object.Theirs(), g_blockA.Theirs(),
                     skipped ? nullptr : Array(g_blockB, false));

            char name[64];
            snprintf(name, sizeof name, "UnpackPointAndScaledBytes[%u]",
                     label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005B3A70

int NormaliseQuaternionInPlaceCase() {
    using Fn = void(float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b3a70);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        SeedVector(g_blockB, i);
        SeedVector(g_blockC, i);
        nfs::math::NormaliseQuaternionInPlace(Array(g_blockB, true));
        original(Array(g_blockB, false));
        char name[64];
        snprintf(name, sizeof name, "NormaliseQuaternionInPlace[%u]", i);
        bad += g_blockB.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x006AE150

int StoreBoundedInputsCase() {
    using Fn = void NFS_THISCALL(void*, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006ae150);

    int bad = 0;
    unsigned label = 0;
    for (unsigned limit = 0; limit < kValueCount; ++limit) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_object.Seed(0x58, kValues[limit]);
            nfs::math::StoreBoundedInputs(g_object.Ours(), kValues[i],
                                          kValues[(i + 5) % kValueCount]);
            original(g_object.Theirs(), kValues[i],
                     kValues[(i + 5) % kValueCount]);
            char name[64];
            snprintf(name, sizeof name, "StoreBoundedInputs[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00825310

int ConvertShortsToFloatsCase() {
    using Fn = void(int, const short*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00825310);

    // Счёт нулевой берётся первым: он и есть та ветка, ради которой массивы
    // лежат в середине блока. Дальше идут все остатки по модулю восьми и
    // ровные восьмёрки.
    const int counts[] = {0, 1, 2, 7, 8, 9, 15, 16, 17, 24};

    int bad = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        ResetAll();
        for (unsigned index = 0; index < 0x40; ++index) {
            const short value =
                static_cast<short>(index * 0x1234u + (index & 1 ? 0x8000 : 0));
            g_blockB.SeedShort(0x40 + index * 2, value);
        }
        nfs::math::ConvertShortsToFloats(
            counts[c],
            reinterpret_cast<const short*>(
                static_cast<char*>(g_blockB.Ours()) + 0x40),
            Array(g_blockC, true));
        original(counts[c],
                 reinterpret_cast<const short*>(
                     static_cast<char*>(g_blockB.Theirs()) + 0x40),
                 Array(g_blockC, false));
        char name[64];
        snprintf(name, sizeof name, "ConvertShortsToFloats[%d]", counts[c]);
        bad += g_blockB.Compare(name);
        bad += g_blockC.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00766FD0

int SphereOverlapsColumnCase() {
    using Fn = bool NFS_STDCALL(const float*, float, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00766fd0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            SeedVector(g_blockB, i);
            g_blockA.Seed(0x30, kValues[j]);
            g_blockA.Seed(0x34, kValues[(j + 4) % kValueCount]);
            g_blockA.Seed(0x38, kValues[(j + 8) % kValueCount]);
            g_blockA.Seed(0x14, kValues[(i + j) % kValueCount]);
            const bool mine = nfs::math::SphereOverlapsColumn(
                Array(g_blockB, true), kValues[(i + 2) % kValueCount],
                g_blockA.Ours());
            const bool theirs = original(Array(g_blockB, false),
                                         kValues[(i + 2) % kValueCount],
                                         g_blockA.Theirs());
            bad += CompareBool("SphereOverlapsColumn", label++, mine, theirs);
            bad += g_blockA.Compare("SphereOverlapsColumn(тело)");
            bad += g_blockB.Compare("SphereOverlapsColumn(точка)");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00767050

int ExtentsOverlapColumnCase() {
    using Fn = bool NFS_STDCALL(const float*, float, float, float,
                                const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00767050);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            SeedVector(g_blockB, j);
            g_blockA.Seed(0x30, kValues[i]);
            g_blockA.Seed(0x34, kValues[(i + 6) % kValueCount]);
            g_blockA.Seed(0x38, kValues[(i + 11) % kValueCount]);
            g_blockA.Seed(0x14, kValues[(i + j) % kValueCount]);
            const float radius = kValues[(j + 3) % kValueCount];
            const float above = kValues[(j + 7) % kValueCount];
            const float below = kValues[(j + 9) % kValueCount];
            const bool mine = nfs::math::ExtentsOverlapColumn(
                Array(g_blockB, true), radius, above, below, g_blockA.Ours());
            const bool theirs = original(Array(g_blockB, false), radius, above,
                                         below, g_blockA.Theirs());
            bad += CompareBool("ExtentsOverlapColumn", label++, mine, theirs);
            bad += g_blockA.Compare("ExtentsOverlapColumn(тело)");
            bad += g_blockB.Compare("ExtentsOverlapColumn(точка)");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00699FB0

int ScaleFieldsByComplementCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00699fb0);

    // Блок лежит за двумя разыменованиями: в +0x28 объекта адрес слота, а уже
    // в слоте сам блок.
    const unsigned kOffsets[] = {0x20, 0x24, 0x28, 0x30, 0x34, 0x38,
                                 0x50, 0x54, 0x58, 0x60, 0x64, 0x68};

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        for (unsigned index = 0; index < 12; ++index) {
            g_blockB.Seed(kOffsets[index],
                          kValues[(i + index) % kValueCount]);
        }
        g_blockA.SeedPointer(0x00, g_blockB);
        g_object.SeedPointer(0x28, g_blockA);
        nfs::math::ScaleFieldsByComplement(g_object.Ours(), kValues[i]);
        original(g_object.Theirs(), kValues[i]);
        char name[64];
        snprintf(name, sizeof name, "ScaleFieldsByComplement[%u]", i);
        bad += g_object.Compare(name);
        bad += g_blockA.Compare(name);
        bad += g_blockB.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x004948C0

int RestoreQuaternionScalarCase() {
    using Fn = void(int, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004948c0);

    const int flags[] = {-1, 0, 1, 2};
    int bad = 0;
    unsigned label = 0;
    for (unsigned f = 0; f < sizeof(flags) / sizeof(flags[0]); ++f) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            SeedVector(g_blockB, i);
            nfs::math::RestoreQuaternionScalar(flags[f], Array(g_blockB, true));
            original(flags[f], Array(g_blockB, false));
            char name[64];
            snprintf(name, sizeof name, "RestoreQuaternionScalar[%u]",
                     label++);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006E9390, 0x00763F10

int DifferenceCase(const char* what, unsigned address, bool planar) {
    using Fn = void(const float*, const float*, float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            SeedVector(g_blockB, i);
            SeedVector(g_blockC, j);
            if (planar) {
                nfs::math::GuardedPlanarDifferenceAndInverseSquare(
                    Array(g_blockB, true), Array(g_blockC, true),
                    Array(g_blockD, true), Array(g_blockA, true));
            } else {
                nfs::math::GuardedDifferenceAndInverseSquare(
                    Array(g_blockB, true), Array(g_blockC, true),
                    Array(g_blockD, true), Array(g_blockA, true));
            }
            original(Array(g_blockB, false), Array(g_blockC, false),
                     Array(g_blockD, false), Array(g_blockA, false));
            char name[80];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
            bad += g_blockD.Compare(name);
        }
    }
    return bad;
}

int GuardedDifferenceCase() {
    return DifferenceCase("GuardedDifferenceAndInverseSquare", 0x006e9390,
                          false);
}
int GuardedPlanarDifferenceCase() {
    return DifferenceCase("GuardedPlanarDifferenceAndInverseSquare",
                          0x00763f10, true);
}

// ---------------------------------------------------------- 0x0073DFE0

int AccumulateScaledPlanarRowsCase() {
    using Fn = void(float*, const float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073dfe0);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        for (unsigned index = 0; index < 16; ++index) {
            g_blockB.Seed(kArray + index * 4,
                          kValues[(i + index) % kValueCount]);
            g_blockC.Seed(kArray + index * 4,
                          kValues[(i + index * 5) % kValueCount]);
        }
        nfs::math::AccumulateScaledPlanarRows(Array(g_blockB, true),
                                              Array(g_blockC, true),
                                              kValues[i]);
        original(Array(g_blockB, false), Array(g_blockC, false), kValues[i]);
        char name[64];
        snprintf(name, sizeof name, "AccumulateScaledPlanarRows[%u]", i);
        bad += g_blockB.Compare(name);
        bad += g_blockC.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00743390

int PointWithinReferenceSlabCase() {
    using Fn = int(const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00743390);

    if (!MakeWritable(0x009b0c60u, 0x40u)) {
        printf("    PointWithinReferenceSlab: глобали не открылись на запись\n");
        return 1;
    }

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            SeedVector(g_blockB, i);
            // Плоскость обе стороны читают одну и ту же — она в игре, а не в
            // объекте, — поэтому её достаточно положить один раз.
            *reinterpret_cast<float*>(0x009b0c60u) = kValues[j];
            *reinterpret_cast<float*>(0x009b0c64u) =
                kValues[(j + 4) % kValueCount];
            *reinterpret_cast<float*>(0x009b0c68u) =
                kValues[(j + 8) % kValueCount];
            *reinterpret_cast<float*>(0x009b0c70u) =
                kValues[(i + 1) % kValueCount];
            *reinterpret_cast<float*>(0x009b0c74u) =
                kValues[(i + 6) % kValueCount];
            *reinterpret_cast<float*>(0x009b0c78u) =
                kValues[(i + 10) % kValueCount];

            const int mine =
                nfs::math::PointWithinReferenceSlab(Array(g_blockB, true));
            const int theirs = original(Array(g_blockB, false));
            bad += CompareInt("PointWithinReferenceSlab", label++, mine,
                              theirs);
            bad += g_blockB.Compare("PointWithinReferenceSlab(точка)");
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00468BE0, 0x0046DCA0

int PublishViewportMetricsCase(const char* what, unsigned address) {
    using Fn = void NFS_THISCALL(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    const unsigned short sizes[] = {0, 1, 0x7fff, 0x8000, 0xffff, 640, 480};

    int bad = 0;
    unsigned label = 0;
    for (unsigned w = 0; w < sizeof(sizes) / sizeof(sizes[0]); ++w) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_blockA.SeedShort(0x284, static_cast<short>(sizes[w]));
            g_blockA.SeedShort(0x0c4,
                               static_cast<short>(sizes[(w + 3) %
                                   (sizeof(sizes) / sizeof(sizes[0]))]));
            g_object.SeedPointer(0x1c, g_blockA);
            g_blockB.Seed(0x24, kValues[i]);
            // Прежние значения кладутся и совпадающими, и разными: слово по
            // +0x28 ставится в двойку ровно тогда, когда они разошлись, а на
            // NaN равенство ложно всегда.
            g_blockB.Seed(0x08, kValues[(i + 2) % kValueCount]);
            g_blockB.Seed(0x0c, kValues[(i + 5) % kValueCount]);
            g_blockB.SeedShort(0x28, 0);

            nfs::math::PublishViewportMetrics(g_object.Ours(), g_blockB.Ours());
            original(g_object.Theirs(), g_blockB.Theirs());
            char name[80];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

int PublishViewportMetrics468be0Case() {
    return PublishViewportMetricsCase("PublishViewportMetrics@468be0",
                                      0x00468be0);
}
int PublishViewportMetrics46dca0Case() {
    return PublishViewportMetricsCase("PublishViewportMetrics@46dca0",
                                      0x0046dca0);
}

// ---------------------------------------------------------- 0x005CB3B0, 0x005CB420, 0x005CB490

int MakeTurnCase(const char* what, unsigned address,
                 void (*ours)(float*, float)) {
    using Fn = void(float*, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    // Обороты берутся не из общего набора: тут важна не особость значения, а
    // последние биты произведения на константу и то, что косинус снимается с
    // неокруглённого, а синус с округлённого.
    const float turns[] = {0.0f,      kNegZero,  0.25f,     0.5f,
                           1.0f,      -1.0f,     0.125f,    1.0f / 3.0f,
                           0.1f,      1e-8f,     1e8f,      123.456f,
                           kInf,      kNegInf,   kNaN,      kSignallingNaN};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(turns) / sizeof(turns[0]); ++i) {
        ResetAll();
        ours(Array(g_blockB, true), turns[i]);
        original(Array(g_blockB, false), turns[i]);
        char name[80];
        snprintf(name, sizeof name, "%s[%u]", what, i);
        bad += g_blockB.Compare(name);
    }
    return bad;
}

int MakeTurnAboutFirstAxisCase() {
    return MakeTurnCase("MakeTurnAboutFirstAxis", 0x005cb3b0,
                        nfs::math::MakeTurnAboutFirstAxis);
}
int MakeTurnAboutSecondAxisCase() {
    return MakeTurnCase("MakeTurnAboutSecondAxis", 0x005cb420,
                        nfs::math::MakeTurnAboutSecondAxis);
}
int MakeTurnAboutThirdAxisCase() {
    return MakeTurnCase("MakeTurnAboutThirdAxis", 0x005cb490,
                        nfs::math::MakeTurnAboutThirdAxis);
}

// ---------------------------------------------------------- 0x0073B790

int AdvanceBothPointsAlongDeltaCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073b790);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            SeedVector(g_blockB, i);
            SeedVector(g_blockC, i + 4);
            SeedVector(g_blockD, j);
            g_object.SeedPointer(0x00, g_blockB, kArray);
            g_object.SeedPointer(0x04, g_blockC, kArray);
            g_object.SeedPointer(0x08, g_blockD, kArray);
            nfs::math::AdvanceBothPointsAlongDelta(g_object.Ours(),
                                                   kValues[j]);
            original(g_object.Theirs(), kValues[j]);
            char name[64];
            snprintf(name, sizeof name, "AdvanceBothPointsAlongDelta[%u]",
                     label++);
            bad += g_object.Compare(name);
            bad += g_blockB.Compare(name);
            bad += g_blockC.Compare(name);
            bad += g_blockD.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0073DB40

int ArmTimedEventCase() {
    using Fn = void NFS_THISCALL(void*, float, char, char, char);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073db40);

    if (!MakeWritable(0x00925ae8u, 0x40u)) {
        printf("    ArmTimedEvent: счётчики не открылись на запись\n");
        return 1;
    }

    const char selectors[] = {0, 1, -1};
    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(selectors) / sizeof(selectors[0]); ++s) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            // Нулевая длительность уводит в поле владельца, а нулевая и там —
            // в возврат, не тронув объект вовсе. Обе ветки нужны.
            g_blockA.Seed(0x44, i % 3 == 0 ? 0.0f
                                           : kValues[(i + 3) % kValueCount]);
            g_blockB.SeedPointer(0x08, g_blockA);
            g_object.SeedPointer(0x00, g_blockB);
            *reinterpret_cast<int*>(0x00925ae8u) = static_cast<int>(i * 7 + 1);
            *reinterpret_cast<int*>(0x00925b14u) = static_cast<int>(i * 13 + 2);

            const float duration = i % 2 == 0 ? 0.0f : kValues[i];
            nfs::math::ArmTimedEvent(g_object.Ours(), duration, selectors[s],
                                     static_cast<char>(i), 0x7f);
            original(g_object.Theirs(), duration, selectors[s],
                     static_cast<char>(i), 0x7f);
            char name[64];
            snprintf(name, sizeof name, "ArmTimedEvent[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0045FE60, 0x0045FED0

int BoxCase(const char* what, unsigned address, bool contains) {
    using Fn = int(const float*, const float*, const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            SeedVector(g_blockA, i);
            SeedVector(g_blockB, i + 5);
            SeedVector(g_blockC, j);
            SeedVector(g_blockD, j + 5);
            const int mine =
                contains ? nfs::math::BoxContainsBox(
                               Array(g_blockA, true), Array(g_blockB, true),
                               Array(g_blockC, true), Array(g_blockD, true))
                         : nfs::math::BoxesOverlap(
                               Array(g_blockA, true), Array(g_blockB, true),
                               Array(g_blockC, true), Array(g_blockD, true));
            const int theirs =
                original(Array(g_blockA, false), Array(g_blockB, false),
                         Array(g_blockC, false), Array(g_blockD, false));
            bad += CompareInt(what, label++, mine, theirs);
            bad += g_blockA.Compare(what);
            bad += g_blockB.Compare(what);
            bad += g_blockC.Compare(what);
            bad += g_blockD.Compare(what);
        }
    }
    return bad;
}

int BoxContainsBoxCase() {
    return BoxCase("BoxContainsBox", 0x0045fe60, true);
}
int BoxesOverlapCase() {
    return BoxCase("BoxesOverlap", 0x0045fed0, false);
}

// ---------------------------------------------------------- 0x0046EBF0

// Ответ снимается во всю ширину регистра, а не как `float`. До 6 сентября
// 2026 разбор сравнивал четыре байта и брал одни точные двоичные значения,
// и оба ограничения гасили ровно то, что здесь есть: `fst DWORD PTR [esp+0x4]`
// на 0x0046EC23 оставляет долю на регистровом стеке и кладёт рядом округлённую
// копию, так что сторож по нулю читает широкую, а зажим и ответ — узкую.
// Проверено контрастом: верните телу одну переменную вместо двух — разбор
// печатает четыре расхождения, а в прежнем виде он их не видел вовсе.
int RatioFromFieldCase() {
    using Fn = long double(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046ebf0);
    Fn* const ours = reinterpret_cast<Fn*>(
        reinterpret_cast<void*>(&nfs::math::RatioFromField));

    // Особые значения проверяют ветвление, десятичные доли — округление
    // посреди выражения; нужны оба набора.
    const float odd[] = {0.1f, 0.3f, 0.7f, 0.35f, 3.3f, -7.7f,
                         1.0f / 3.0f, 123.456f, 9.9f, 10.1f, 33.3f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            g_object.Seed(0x70, kValues[i]);
            g_object.Seed(0x74, kValues[j]);
            const long double mine = ours(g_object.Ours());
            const long double theirs = original(g_object.Theirs());
            bad += CompareWideOne("RatioFromField", label++, mine, theirs);
            bad += g_object.Compare("RatioFromField(объект)");
        }
    }
    for (unsigned i = 0; i < sizeof(odd) / sizeof(odd[0]); ++i) {
        for (unsigned j = 0; j < sizeof(odd) / sizeof(odd[0]); ++j) {
            ResetAll();
            g_object.Seed(0x70, odd[i]);
            g_object.Seed(0x74, odd[j]);
            const long double mine = ours(g_object.Ours());
            const long double theirs = original(g_object.Theirs());
            bad += CompareWideOne("RatioFromField(доли)", label++, mine,
                                  theirs);
            bad += g_object.Compare("RatioFromField(доли, объект)");
        }
    }
    // И ещё раз с числами по обе стороны от порога в десять, которого в общем
    // наборе нет вовсе.
    const float around[] = {9.0f, 10.0f, 10.0001f, 11.0f, 1000.0f};
    for (unsigned i = 0; i < sizeof(around) / sizeof(around[0]); ++i) {
        ResetAll();
        g_object.Seed(0x70, around[i]);
        g_object.Seed(0x74, around[(i + 2) % 5]);
        const long double mine = ours(g_object.Ours());
        const long double theirs = original(g_object.Theirs());
        bad += CompareWideOne("RatioFromField(порог)", i, mine, theirs);
        bad += g_object.Compare("RatioFromField(порог, объект)");
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00722030, "UnpackPointAndScaledBytes",
              UnpackPointAndScaledBytesCase);
NFS_DIFF_CASE(0x005b3a70, "NormaliseQuaternionInPlace",
              NormaliseQuaternionInPlaceCase);
NFS_DIFF_CASE(0x006ae150, "StoreBoundedInputs", StoreBoundedInputsCase);
NFS_DIFF_CASE(0x00825310, "ConvertShortsToFloats", ConvertShortsToFloatsCase);
NFS_DIFF_CASE(0x00766fd0, "SphereOverlapsColumn", SphereOverlapsColumnCase);
NFS_DIFF_CASE(0x00767050, "ExtentsOverlapColumn", ExtentsOverlapColumnCase);
NFS_DIFF_CASE(0x00699fb0, "ScaleFieldsByComplement",
              ScaleFieldsByComplementCase);
NFS_DIFF_CASE(0x004948c0, "RestoreQuaternionScalar",
              RestoreQuaternionScalarCase);
NFS_DIFF_CASE(0x006e9390, "GuardedDifferenceAndInverseSquare",
              GuardedDifferenceCase);
NFS_DIFF_CASE(0x00763f10, "GuardedPlanarDifferenceAndInverseSquare",
              GuardedPlanarDifferenceCase);
NFS_DIFF_CASE(0x0073dfe0, "AccumulateScaledPlanarRows",
              AccumulateScaledPlanarRowsCase);
NFS_DIFF_CASE(0x00743390, "PointWithinReferenceSlab",
              PointWithinReferenceSlabCase);
NFS_DIFF_CASE(0x00468be0, "PublishViewportMetrics@468be0",
              PublishViewportMetrics468be0Case);
NFS_DIFF_CASE(0x0046dca0, "PublishViewportMetrics@46dca0",
              PublishViewportMetrics46dca0Case);
NFS_DIFF_CASE(0x005cb3b0, "MakeTurnAboutFirstAxis", MakeTurnAboutFirstAxisCase);
NFS_DIFF_CASE(0x005cb420, "MakeTurnAboutSecondAxis",
              MakeTurnAboutSecondAxisCase);
NFS_DIFF_CASE(0x005cb490, "MakeTurnAboutThirdAxis", MakeTurnAboutThirdAxisCase);
NFS_DIFF_CASE(0x0073b790, "AdvanceBothPointsAlongDelta",
              AdvanceBothPointsAlongDeltaCase);
NFS_DIFF_CASE(0x0073db40, "ArmTimedEvent", ArmTimedEventCase);
NFS_DIFF_CASE(0x0045fe60, "BoxContainsBox", BoxContainsBoxCase);
NFS_DIFF_CASE(0x0045fed0, "BoxesOverlap", BoxesOverlapCase);
NFS_DIFF_CASE(0x0046ebf0, "RatioFromField", RatioFromFieldCase);

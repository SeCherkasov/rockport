#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для тех шаблонов src/game/math/scalar/scalar.cpp, которым нужен объект.
//
// Объект стенд подбирает сам: буфер набивается значениями, среди которых есть
// оба нуля, обе бесконечности и то, чего нет, а флаговые байты выставляются в
// обе стороны. Сравнивается весь буфер целиком, а не то поле, в которое мы
// думаем, что пишем: запись мимо поля — ровно та ошибка, которую чтение
// пропускает, а побайтное сравнение буфера ловит.
//
// Двух вещей здесь ждут особо. Первая — ветвление по сравнению: у предикатов
// вида «поле против константы» оригинал читает флаги x87 маской, и `>` с
// `!(<=)` расходятся на том, чего нет. Вторая — ширина: там, где оригинал
// кладёт промежуточное в поле инструкцией `fst` и продолжает считать с
// оставшегося на стеке, наша локальная `float` округляет лишний раз.

namespace nfs::math {

template <unsigned Left, unsigned Right>
float NFS_THISCALL LargerOfFields(void* self);
template <unsigned Left, unsigned Right>
float NFS_THISCALL SmallerOfFields(void* self);
template <unsigned Left, unsigned Right>
float NFS_THISCALL AbsoluteDifferenceOfFields(void* self);
template <unsigned Offset, unsigned Constant_>
bool NFS_THISCALL FieldGreaterByte(void* self);
template <unsigned Offset, unsigned Constant_>
int NFS_THISCALL FieldGreaterWord(void* self);
template <unsigned Offset, unsigned Constant_>
int NFS_THISCALL FieldLessWord(void* self);
template <unsigned Offset, unsigned Constant_>
int NFS_THISCALL FieldDiffersWord(void* self);
template <unsigned Offset, unsigned Constant_>
bool NFS_THISCALL FieldDiffersByte(void* self);
template <unsigned Left, unsigned Right>
int NFS_THISCALL FieldAtLeastField(void* self);
template <unsigned Offset, unsigned Threshold, unsigned Replacement>
void NFS_THISCALL ClampFieldUpward(void* self);
template <unsigned Offset>
void NFS_THISCALL StoreFieldIfPositive(void* self, float value);
template <unsigned Global, unsigned Flag>
void NFS_THISCALL StoreGlobalIfPositive(void* self, float value);
template <unsigned Flag, unsigned Offset>
void NFS_THISCALL AddToFieldUnlessFlagged(void* self, float value);
template <unsigned Offset, unsigned Scale>
void NFS_THISCALL StoreScaledField(void* self, float value);
template <unsigned Raw, unsigned Reciprocal>
void NFS_THISCALL StoreValueAndReciprocal(void* self, float value);
template <unsigned Difference, unsigned Sum>
void NFS_THISCALL StoreDifferenceAndSum(void* self, float left, float right);
template <unsigned First, unsigned Second, unsigned Accumulator, unsigned Copy>
void NFS_THISCALL AccumulateThreeFields(void* self);
template <unsigned Source, unsigned Argument, unsigned Kept, unsigned Scale>
long double NFS_THISCALL ScaleFieldByArgument(void* self, void* other);
template <unsigned Offset>
float NFS_THISCALL ReciprocalOfFieldOrZero(void* self);
template <unsigned Upper, unsigned Lower>
bool NFS_THISCALL BetweenPointedBounds(void* self, float value);
template <unsigned Lower, unsigned Upper>
bool NFS_THISCALL BelowPointedBounds(void* self, float value);
template <unsigned Pointer>
bool NFS_THISCALL BracketsPointedValue(void* self, float value);
template <unsigned A, unsigned B, unsigned C, unsigned D>
float NFS_THISCALL LargestOfFourFields(void* self);
template <unsigned A, unsigned B, unsigned C>
float NFS_THISCALL SmallestOfThreeFields(void* self);
template <unsigned Table, unsigned Count, unsigned Stride>
int NFS_THISCALL OutsideTableRange(void* self, float key);
template <unsigned Table, unsigned Count, unsigned Stride>
float NFS_THISCALL SegmentSlope(void* self, int index);
template <unsigned Flag, unsigned Mask, unsigned Offset, unsigned Scale>
int NFS_THISCALL FieldExhausted(void* self, float amount);
template <unsigned Offset, unsigned Stamp, unsigned Clock>
void NFS_THISCALL StoreChangedWithStamp(void* self, float value);
template <unsigned Flag>
void NFS_THISCALL StoreDiffersFromZero(void* self, float value);
template <unsigned Slope, unsigned Intercept, unsigned Threshold>
float NFS_THISCALL InverseOfLine(void* self, float value);
template <unsigned Pointer, unsigned First, unsigned Second>
int NFS_THISCALL BothFieldsPositive(void* self);
template <unsigned Pointer, unsigned Offset, unsigned Own, unsigned Fallback>
float NFS_THISCALL ProductOrFallback(void* self);
template <unsigned Offset, unsigned Scale>
float ConstantWhenFieldNegative(void* self);
template <unsigned Left, unsigned Right, unsigned Threshold>
int NFS_THISCALL GapExceeds(void* self);
void ClearIfBetween(float* value, float low, float high);

}  // namespace nfs::math

namespace {

const float kSeeds[] = {
    0.0f,   -0.0f,  1.0f,   -1.0f,      0.5f,
    -0.5f,  3.25f,  -7.75f, 1e30f,      1e-30f,
    1234.5f, -1234.5f, 0.001f, __builtin_nanf(""), __builtin_inff(),
    -__builtin_inff(),
};
constexpr unsigned kCount = sizeof kSeeds / sizeof kSeeds[0];
constexpr unsigned kSize = 0x400;

// Буфер под объект. Набивается целиком, чтобы запись мимо поля попала в
// сравнение.
struct Object {
    alignas(8) unsigned char bytes[kSize];
};

void Build(Object& out, unsigned seed) {
    for (unsigned offset = 0; offset < kSize; offset += 4) {
        const float value = kSeeds[(seed + offset / 4) % kCount];
        memcpy(out.bytes + offset, &value, sizeof value);
    }
}

int SameObject(const char* what, unsigned address, const Object& ours,
               const Object& theirs) {
    if (memcmp(ours.bytes, theirs.bytes, kSize) == 0) { return 0; }
    for (unsigned offset = 0; offset < kSize; offset += 4) {
        unsigned a;
        unsigned b;
        memcpy(&a, ours.bytes + offset, 4);
        memcpy(&b, theirs.bytes + offset, 4);
        if (a != b) {
            printf("    0x%08x %s: поле +0x%x — оригинал %08x, наша %08x\n",
                   address, what, offset, b, a);
        }
    }
    return 1;
}

int SameFloat(const char* what, unsigned address, float ours, float theirs) {
    if (memcmp(&ours, &theirs, sizeof ours) == 0) { return 0; }
    printf("    0x%08x %s: оригинал %08x, наша %08x\n", address, what,
           __builtin_bit_cast(unsigned, theirs),
           __builtin_bit_cast(unsigned, ours));
    return 1;
}

// Ответ, который оригинал оставляет в st(0) неокруглённым, снимается во всю
// ширину регистра: значащих байт у `long double` на i386 десять.
int SameWide(const char* what, unsigned address, long double ours,
             long double theirs) {
    if (memcmp(&ours, &theirs, 10) == 0) { return 0; }
    printf("    0x%08x %s: ширина ответа разошлась\n", address, what);
    return 1;
}

int SameInt(const char* what, unsigned address, int ours, int theirs) {
    if (ours == theirs) { return 0; }
    printf("    0x%08x %s: оригинал %d, наша %d\n", address, what, theirs,
           ours);
    return 1;
}

// --- выбор и разность двух полей -------------------------------------------

int PairOfFieldsCase() {
    using Fn = float NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Object object;
        Build(object, seed);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += SameFloat(
            what, 0x00762750,
            nfs::math::LargerOfFields<0x4u, 0x14u>(&object),
            nfs::OriginalAt<Fn>(0x00762750)(&object));
        bad += SameFloat(
            what, 0x00762770,
            nfs::math::SmallerOfFields<0x4u, 0x14u>(&object),
            nfs::OriginalAt<Fn>(0x00762770)(&object));
        bad += SameFloat(
            what, 0x00762950,
            nfs::math::AbsoluteDifferenceOfFields<0x4u, 0x14u>(&object),
            nfs::OriginalAt<Fn>(0x00762950)(&object));
    }
    return bad;
}

// --- предикаты «поле против константы» -------------------------------------

int PredicateCase() {
    using Byte = bool NFS_THISCALL(void*);
    using Word = int NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Object object;
        Build(object, seed);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);

        bad += SameInt(what, 0x006a05a0,
                       nfs::math::FieldGreaterByte<0x3cu, 0x890968u>(&object),
                       nfs::OriginalAt<Byte>(0x006a05a0)(&object));
        bad += SameInt(what, 0x006a1270,
                       nfs::math::FieldGreaterByte<0x24u, 0x890968u>(&object),
                       nfs::OriginalAt<Byte>(0x006a1270)(&object));
        bad += SameInt(what, 0x006a2cb0,
                       nfs::math::FieldGreaterByte<0x1cu, 0x890968u>(&object),
                       nfs::OriginalAt<Byte>(0x006a2cb0)(&object));
        bad += SameInt(what, 0x00668fb0,
                       nfs::math::FieldGreaterWord<0x00u, 0x890968u>(&object),
                       nfs::OriginalAt<Word>(0x00668fb0)(&object));
        bad += SameInt(what, 0x00468190,
                       nfs::math::FieldLessWord<0x78u, 0x890968u>(&object),
                       nfs::OriginalAt<Word>(0x00468190)(&object));
        bad += SameInt(what, 0x0068dd70,
                       nfs::math::FieldLessWord<0x110u, 0x89096cu>(&object),
                       nfs::OriginalAt<Word>(0x0068dd70)(&object));
        bad += SameInt(what, 0x0073dbc0,
                       nfs::math::FieldDiffersWord<0x4u, 0x890968u>(&object),
                       nfs::OriginalAt<Word>(0x0073dbc0)(&object));
        bad += SameInt(what, 0x0069cbd0,
                       nfs::math::FieldDiffersByte<0x24u, 0x890968u>(&object),
                       nfs::OriginalAt<Byte>(0x0069cbd0)(&object));
        bad += SameInt(what, 0x006ea290,
                       nfs::math::FieldAtLeastField<0xcu, 0x10u>(&object),
                       nfs::OriginalAt<Word>(0x006ea290)(&object));
    }
    return bad;
}

// --- записи в поля ---------------------------------------------------------

int ClampCase() {
    using Fn = void NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);

        Object ours;
        Object theirs;
        Build(ours, seed);
        Build(theirs, seed);
        nfs::math::ClampFieldUpward<0x2b8u, 0x89096cu, 0xbf800000u>(&ours);
        nfs::OriginalAt<Fn>(0x00469ea0)(&theirs);
        bad += SameObject(what, 0x00469ea0, ours, theirs);

        Build(ours, seed);
        Build(theirs, seed);
        nfs::math::ClampFieldUpward<0x2b4u, 0x890d3cu, 0xbf800000u>(&ours);
        nfs::OriginalAt<Fn>(0x00469fa0)(&theirs);
        bad += SameObject(what, 0x00469fa0, ours, theirs);
    }
    return bad;
}

int StoreCase() {
    using Fn = void NFS_THISCALL(void*, float);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        const float value = kSeeds[seed];
        char what[48];
        snprintf(what, sizeof what, "набор %u, значение %08x", seed,
                 __builtin_bit_cast(unsigned, value));

        Object ours;
        Object theirs;

        Build(ours, seed);
        Build(theirs, seed);
        nfs::math::StoreFieldIfPositive<0x20u>(&ours, value);
        nfs::OriginalAt<Fn>(0x006e8ad0)(&theirs, value);
        bad += SameObject(what, 0x006e8ad0, ours, theirs);

        Build(ours, seed);
        Build(theirs, seed);
        nfs::math::StoreScaledField<0x2b8u, 0x894b18u>(&ours, value);
        nfs::OriginalAt<Fn>(0x00469e80)(&theirs, value);
        bad += SameObject(what, 0x00469e80, ours, theirs);

        Build(ours, seed);
        Build(theirs, seed);
        nfs::math::StoreValueAndReciprocal<0xd0u, 0xd4u>(&ours, value);
        nfs::OriginalAt<Fn>(0x00487310)(&theirs, value);
        bad += SameObject(what, 0x00487310, ours, theirs);

        // Флаг в обе стороны: ветка «занято» и ветка «свободно».
        for (unsigned flag = 0; flag < 2; ++flag) {
            char flagged[64];
            snprintf(flagged, sizeof flagged, "%s, флаг %u", what, flag);

            Build(ours, seed);
            Build(theirs, seed);
            ours.bytes[0x134] = static_cast<unsigned char>(flag);
            theirs.bytes[0x134] = static_cast<unsigned char>(flag);
            nfs::math::AddToFieldUnlessFlagged<0x134u, 0xe0u>(&ours, value);
            nfs::OriginalAt<Fn>(0x0068dca0)(&theirs, value);
            bad += SameObject(flagged, 0x0068dca0, ours, theirs);

            Build(ours, seed);
            Build(theirs, seed);
            ours.bytes[0x134] = static_cast<unsigned char>(flag);
            theirs.bytes[0x134] = static_cast<unsigned char>(flag);
            nfs::math::AddToFieldUnlessFlagged<0x134u, 0xe4u>(&ours, value);
            nfs::OriginalAt<Fn>(0x0068dcc0)(&theirs, value);
            bad += SameObject(flagged, 0x0068dcc0, ours, theirs);

            Build(ours, seed);
            Build(theirs, seed);
            ours.bytes[0x10c] = static_cast<unsigned char>(flag);
            theirs.bytes[0x10c] = static_cast<unsigned char>(flag);
            nfs::math::AddToFieldUnlessFlagged<0x10cu, 0xe0u>(&ours, value);
            nfs::OriginalAt<Fn>(0x0068fdf0)(&theirs, value);
            bad += SameObject(flagged, 0x0068fdf0, ours, theirs);
        }
    }
    return bad;
}

// Пишет в глобальную переменную образа, одну на обе стороны: снимок берётся
// сразу после каждого вызова, и перед вторым старое значение возвращается на
// место.
int GlobalStoreCase() {
    using Fn = void NFS_THISCALL(void*, float);
    auto* const global = reinterpret_cast<unsigned*>(0x008ed454);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        const float value = kSeeds[seed];
        char what[48];
        snprintf(what, sizeof what, "значение %08x",
                 __builtin_bit_cast(unsigned, value));

        Object ours;
        Object theirs;
        Build(ours, seed);
        Build(theirs, seed);

        const unsigned before = *global;
        nfs::math::StoreGlobalIfPositive<0x8ed454u, 0x70u>(&ours, value);
        const unsigned oursGlobal = *global;
        *global = before;
        nfs::OriginalAt<Fn>(0x00481200)(&theirs, value);
        const unsigned theirsGlobal = *global;
        *global = before;

        bad += SameObject(what, 0x00481200, ours, theirs);
        bad += SameInt(what, 0x00481200, static_cast<int>(oursGlobal),
                       static_cast<int>(theirsGlobal));
    }
    return bad;
}

int TwoArgumentStoreCase() {
    using Fn = void NFS_THISCALL(void*, float, float);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        for (unsigned b = 0; b < kCount; ++b) {
            Object ours;
            Object theirs;
            Build(ours, a);
            Build(theirs, a);
            const float left = kSeeds[a];
            const float right = kSeeds[b];
            char what[64];
            snprintf(what, sizeof what, "%08x и %08x",
                     __builtin_bit_cast(unsigned, left),
                     __builtin_bit_cast(unsigned, right));
            nfs::math::StoreDifferenceAndSum<0x8u, 0x20u>(&ours, left, right);
            nfs::OriginalAt<Fn>(0x006a56e0)(&theirs, left, right);
            bad += SameObject(what, 0x006a56e0, ours, theirs);
        }
    }
    return bad;
}

int AccumulateCase() {
    using Fn = void NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Object ours;
        Object theirs;
        Build(ours, seed);
        Build(theirs, seed);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        nfs::math::AccumulateThreeFields<0x100u, 0xe0u, 0xd8u, 0xf8u>(&ours);
        nfs::OriginalAt<Fn>(0x00573e70)(&theirs);
        bad += SameObject(what, 0x00573e70, ours, theirs);
    }
    return bad;
}

// Здесь ждут потери ширины: значение кладётся в поле и тут же участвует в
// ответе. Если оригинал кладёт его инструкцией `fst`, ответ считается от
// неокруглённого.
int ScaleByArgumentCase() {
    // Ответ снимается во всю ширину: 0x0068fce0 кончается на `fmul` сразу
    // за `fst`, то есть в st(0) остаётся неокруглённое произведение.
    using Fn = long double NFS_THISCALL(void*, void*);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        for (unsigned b = 0; b < kCount; ++b) {
            Object ours;
            Object theirs;
            Object other;
            Build(ours, a);
            Build(theirs, a);
            Build(other, b);
            char what[48];
            snprintf(what, sizeof what, "наборы %u и %u", a, b);
            const long double oursBack =
                nfs::math::ScaleFieldByArgument<0xf8u, 0x8cu, 0xf0u,
                                                0x89095cu>(&ours, &other);
            const long double theirsBack =
                nfs::OriginalAt<Fn>(0x0068fce0)(&theirs, &other);
            bad += SameObject(what, 0x0068fce0, ours, theirs);
            bad += SameWide(what, 0x0068fce0, oursBack, theirsBack);
        }
    }
    return bad;
}

int ReciprocalCase() {
    using Fn = float NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Object object;
        Build(object, seed);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += SameFloat(what, 0x006e8a90,
                         nfs::math::ReciprocalOfFieldOrZero<0x1cu>(&object),
                         nfs::OriginalAt<Fn>(0x006e8a90)(&object));
        bad += SameFloat(what, 0x0068a540,
                         nfs::math::ReciprocalOfFieldOrZero<0xd0u>(&object),
                         nfs::OriginalAt<Fn>(0x0068a540)(&object));
    }
    return bad;
}

// --- то, что смотрит наружу через указатель --------------------------------

// Указуемое кладётся в общий для двух сторон буфер: тогда в объектах лежит
// один и тот же указатель, и побайтное сравнение объектов остаётся честным.
Object& Shared() {
    static Object shared;
    return shared;
}

void PlantPointer(Object& out, unsigned offset, unsigned target) {
    unsigned char* const at = Shared().bytes + target;
    memcpy(out.bytes + offset, &at, sizeof at);
}

int PointedBoundsCase() {
    using Fn = bool NFS_THISCALL(void*, float);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Build(Shared(), seed + 3);
        for (unsigned which = 0; which < kCount; ++which) {
            Object object;
            Build(object, seed);
            PlantPointer(object, 0x8, 0x10);
            PlantPointer(object, 0xc, 0x20);
            const float value = kSeeds[which];
            char what[64];
            snprintf(what, sizeof what, "набор %u, значение %08x", seed,
                     __builtin_bit_cast(unsigned, value));

            bad += SameInt(
                what, 0x00626ff0,
                nfs::math::BetweenPointedBounds<0xcu, 0x8u>(&object, value),
                nfs::OriginalAt<Fn>(0x00626ff0)(&object, value));
            bad += SameInt(
                what, 0x00627020,
                nfs::math::BelowPointedBounds<0xcu, 0x8u>(&object, value),
                nfs::OriginalAt<Fn>(0x00627020)(&object, value));
            bad += SameInt(
                what, 0x00627090,
                nfs::math::BracketsPointedValue<0xcu>(&object, value),
                nfs::OriginalAt<Fn>(0x00627090)(&object, value));
        }
    }
    return bad;
}

int FoldCase() {
    using Fn = float NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Object object;
        Build(object, seed);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += SameFloat(
            what, 0x007630c0,
            nfs::math::LargestOfFourFields<0x3cu, 0x2cu, 0x14u, 0xcu>(&object),
            nfs::OriginalAt<Fn>(0x007630c0)(&object));
        bad += SameFloat(
            what, 0x007624f0,
            nfs::math::SmallestOfThreeFields<0x4u, 0x14u, 0x24u>(&object),
            nfs::OriginalAt<Fn>(0x007624f0)(&object));
    }
    return bad;
}

int TableCase() {
    using Outside = int NFS_THISCALL(void*, float);
    using Slope = float NFS_THISCALL(void*, int);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Build(Shared(), seed + 5);
        for (unsigned count = 1; count <= 4; ++count) {
            Object object;
            Build(object, seed);
            PlantPointer(object, 0x0, 0x40);
            unsigned countWord = count;
            memcpy(object.bytes + 4, &countWord, sizeof countWord);

            for (unsigned which = 0; which < kCount; ++which) {
                const float key = kSeeds[which];
                char what[80];
                snprintf(what, sizeof what, "%u пар, ключ %08x", count,
                         __builtin_bit_cast(unsigned, key));
                bad += SameInt(
                    what, 0x0064bd10,
                    nfs::math::OutsideTableRange<0x0u, 0x4u, 0x8u>(&object,
                                                                   key),
                    nfs::OriginalAt<Outside>(0x0064bd10)(&object, key));
            }
            for (int index = -1; index <= static_cast<int>(count); ++index) {
                char what[64];
                snprintf(what, sizeof what, "%u пар, отрезок %d", count,
                         index);
                bad += SameFloat(
                    what, 0x0064bd40,
                    nfs::math::SegmentSlope<0x0u, 0x4u, 0x8u>(&object, index),
                    nfs::OriginalAt<Slope>(0x0064bd40)(&object, index));
            }
        }
    }
    return bad;
}

int PointedFieldsCase() {
    using Both = int NFS_THISCALL(void*);
    using Fallback = float NFS_THISCALL(void*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Build(Shared(), seed + 7);
        Object object;
        Build(object, seed);
        PlantPointer(object, 0xd0, 0x30);
        PlantPointer(object, 0xc, 0x30);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);

        bad += SameInt(
            what, 0x006a0430,
            nfs::math::BothFieldsPositive<0xd0u, 0x10u, 0x4u>(&object),
            nfs::OriginalAt<Both>(0x006a0430)(&object));
        bad += SameFloat(
            what, 0x00627610,
            nfs::math::ProductOrFallback<0xcu, 0xcu, 0x10u, 0x8f5964u>(
                &object),
            nfs::OriginalAt<Fallback>(0x00627610)(&object));

        // И тот же вопрос без объекта за указателем.
        Object empty;
        Build(empty, seed);
        memset(empty.bytes + 0xc, 0, 4);
        bad += SameFloat(
            "без объекта", 0x00627610,
            nfs::math::ProductOrFallback<0xcu, 0xcu, 0x10u, 0x8f5964u>(&empty),
            nfs::OriginalAt<Fallback>(0x00627610)(&empty));
    }
    return bad;
}

int ExhaustedCase() {
    using Fn = int NFS_THISCALL(void*, float);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        for (unsigned flag = 0; flag < 2; ++flag) {
            Object object;
            Build(object, seed);
            object.bytes[0x9] = static_cast<unsigned char>(flag);
            const float amount = kSeeds[seed];
            char what[64];
            snprintf(what, sizeof what, "набор %u, флаг %u", seed, flag);
            bad += SameInt(
                what, 0x005de480,
                nfs::math::FieldExhausted<0x9u, 0x1u, 0xcu, 0x890da8u>(
                    &object, amount),
                nfs::OriginalAt<Fn>(0x005de480)(&object, amount));
        }
    }
    return bad;
}

int ChangedCase() {
    using Fn = void NFS_THISCALL(void*, float);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        for (unsigned which = 0; which < kCount; ++which) {
            Object ours;
            Object theirs;
            Build(ours, seed);
            Build(theirs, seed);
            const float value = kSeeds[which];
            char what[64];
            snprintf(what, sizeof what, "набор %u, значение %08x", seed,
                     __builtin_bit_cast(unsigned, value));

            nfs::math::StoreChangedWithStamp<0xcu, 0x4u, 0x8f8308u>(&ours,
                                                                    value);
            nfs::OriginalAt<Fn>(0x0073dd40)(&theirs, value);
            bad += SameObject(what, 0x0073dd40, ours, theirs);

            Build(ours, seed);
            Build(theirs, seed);
            nfs::math::StoreDiffersFromZero<0x68u>(&ours, value);
            nfs::OriginalAt<Fn>(0x004ad460)(&theirs, value);
            bad += SameObject(what, 0x004ad460, ours, theirs);
        }
    }
    return bad;
}

int MiscCase() {
    using Line = float NFS_THISCALL(void*, float);
    using Gap = int NFS_THISCALL(void*);
    using Negative = float(void*);
    using Clear = void(float*, float, float);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        Object object;
        Build(object, seed);
        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);

        bad += SameInt(
            what, 0x00620030,
            nfs::math::GapExceeds<0x18u, 0x14u, 0x8a53bcu>(&object),
            nfs::OriginalAt<Gap>(0x00620030)(&object));
        bad += SameFloat(
            what, 0x0046ebb0,
            nfs::math::ConstantWhenFieldNegative<0x38u, 0x894820u>(&object),
            nfs::OriginalAt<Negative>(0x0046ebb0)(&object));

        for (unsigned which = 0; which < kCount; ++which) {
            const float value = kSeeds[which];
            char pair[80];
            snprintf(pair, sizeof pair, "%s, значение %08x", what,
                     __builtin_bit_cast(unsigned, value));
            bad += SameFloat(
                pair, 0x00653f30,
                nfs::math::InverseOfLine<0x0u, 0x4u, 0x890d60u>(&object,
                                                                value),
                nfs::OriginalAt<Line>(0x00653f30)(&object, value));

            float ours = value;
            float theirs = value;
            const float low = kSeeds[(seed + 2) % kCount];
            const float high = kSeeds[(which + 5) % kCount];
            nfs::math::ClearIfBetween(&ours, low, high);
            nfs::OriginalAt<Clear>(0x00627250)(&theirs, low, high);
            bad += SameFloat(pair, 0x00627250, ours, theirs);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00762750, "math::Larger/Smaller/DiffOfFields", PairOfFieldsCase);
NFS_DIFF_CASE(0x006a05a0, "math::Field-предикаты", PredicateCase);
NFS_DIFF_CASE(0x00469ea0, "math::ClampFieldUpward", ClampCase);
NFS_DIFF_CASE(0x006e8ad0, "math::Store*Field", StoreCase);
NFS_DIFF_CASE(0x00481200, "math::StoreGlobalIfPositive", GlobalStoreCase);
NFS_DIFF_CASE(0x006a56e0, "math::StoreDifferenceAndSum", TwoArgumentStoreCase);
NFS_DIFF_CASE(0x00573e70, "math::AccumulateThreeFields", AccumulateCase);
NFS_DIFF_CASE(0x0068fce0, "math::ScaleFieldByArgument", ScaleByArgumentCase);
NFS_DIFF_CASE(0x006e8a90, "math::ReciprocalOfFieldOrZero", ReciprocalCase);
NFS_DIFF_CASE(0x00626ff0, "math::PointedBounds", PointedBoundsCase);
NFS_DIFF_CASE(0x007630c0, "math::Largest/SmallestOfFields", FoldCase);
NFS_DIFF_CASE(0x0064bd10, "math::OutsideTableRange/SegmentSlope", TableCase);
NFS_DIFF_CASE(0x006a0430, "math::поля за указателем", PointedFieldsCase);
NFS_DIFF_CASE(0x005de480, "math::FieldExhausted", ExhaustedCase);
NFS_DIFF_CASE(0x0073dd40, "math::StoreChanged/DiffersFromZero", ChangedCase);
NFS_DIFF_CASE(0x00653f30, "math::InverseOfLine/GapExceeds/ClearIfBetween", MiscCase);

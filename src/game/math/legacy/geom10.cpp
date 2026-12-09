#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "game/math/response_tuning_storage.h"
#include "game/math/sampling/sample_table.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/table.h"
#include "game/car/physics/rigidbody.h"
#include "game/camera/legacy/tcubic1d.h"
#include "game/car/suspension/suspensionracer_tire.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The tenth slice of the band, read backwards from where the ninth stopped.
//
// Two of these keep a value at its full width where the plain reading would
// round it, and the difference is visible: the keyed table below divides by an
// unrounded span, and the slab test compares an unrounded far end against a
// rounded near one. Both are written with the widths the original uses, and
// two of them hand the answer back at that width as well — a body whose last
// arithmetic instruction is followed by `ret` leaves eighty bits in `st(0)`,
// and calling it `float` would ask the compiler to round what the original
// never rounded.
//
// The comparisons are transcribed from the flag masks, not from what the
// arithmetic looks like it means, and each mask is read on its own: the same
// `fcom` reaches five different pairs of mask and jump here, and they send an
// unordered pair three different ways. The sorted table walks past a NaN key
// rather than stopping at it; the slab test calls a NaN pair a miss rather
// than an entry and an exit, and picks each of its two ends by its own
// comparison rather than by one and its negation; the response curve leaves a
// NaN pivot unrepaired and sends a NaN value down the second curve.

namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Absolute(long double value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// The centre of the object's children weighted by the box each one carries,
// eight times its three sides. Children without the second flag bit are passed
// over. The three sums are laid down before the walk and stay laid down when
// the total does not come out positive, so a failed call leaves the sums
// unscaled rather than untouched.
bool NFS_THISCALL AverageWeightedPoints(void* self) {
    // `this` is +0x50 into the full object (the base whose table
    // the constructor lays there); the fields are counted from the start.
    auto* const rigidBody = reinterpret_cast<::nfs::car::RigidBody*>(
        static_cast<char*>(self) - 0x50);
    long double total = Constant(NFS_AT_INT(sharedFloatZero));
    ::nfs::StoreWord(self, 0xa0, 0u);
    ::nfs::StoreWord(self, 0xa4, 0u);
    ::nfs::StoreWord(self, 0xa8, 0u);

    const void* const sentinel = reinterpret_cast<char*>(self) + 0xc0;
    const void* node = At<const void*>(sentinel, 0);
    if (node == sentinel) {
        return false;
    }

    do {
        if (At<unsigned char>(node, 0x44) & 2) {
            const long double weight = Wide(At<float>(node, 0x20)) *
                                       At<float>(node, 0x1c) *
                                       At<float>(node, 0x18) *
                                       Constant(NFS_AT_INT(sharedFloat8));
            At<float>(self, 0xa0) =
                weight * At<float>(node, 0x28) + At<float>(self, 0xa0);
            rigidBody->field_f4 =
                weight * At<float>(node, 0x2c) + rigidBody->field_f4;
            rigidBody->field_f8 =
                weight * At<float>(node, 0x30) + rigidBody->field_f8;
            total += weight;
        }
        node = At<const void*>(node, 0);
    } while (node != sentinel);

    if (!(total > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return false;
    }

    const long double scale = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / total;
    At<float>(self, 0xa0) = scale * At<float>(self, 0xa0);
    rigidBody->field_f4 = scale * rigidBody->field_f4;
    rigidBody->field_f8 = scale * rigidBody->field_f8;
    return true;
}

// A quadratic read at both ends of its own span, each end held to the limit,
// and the two coefficients written back from what survives. The leading end is
// worked out with a nought where the trailing end has the span, so the first
// term drops out of it — the original spells the multiplication by nought out
// rather than folding it, and so does this. When neither end had to be held
// nothing is written at all.


// Where a ray enters and leaves the slab a plane makes when it is thickened by
// the fourth component of the origin. A ray parallel to the plane either lies
// inside it — nought to the game's own stand-in for far away, written as its
// own word — or misses, and an offset that cannot be compared at all counts as
// a miss. The two ends come back sorted, and a pair that went unordered puts
// the second of the two at both ends.


// The product of two quaternions with the scalar part first and the vector
// part built from the cross product and the two scaled copies. Three of the
// intermediate terms are put down as floats and picked back up; the other
// three stay at their full width, and which is which is not symmetric.


// A value read off a table of key and value pairs held in ascending order.
// Outside the table the nearest end's value; inside, the pair the key falls
// between, walked across. A span narrower than a millionth is not divided by:
// the answer there is the midpoint of the two values. The walk gives up and
// answers the first value if it runs off the end, which it can only do when
// the table is not in order.


// 0x006533B0. EA calls it Table::GetValue, and data/symbols.txt records the
// object it reads: {count, min, _, scale, data}. The key is turned into a
// position along evenly spaced samples, and the two samples it falls between
// are walked across. Off either end the nearest sample stands.
//
// The position lives at two widths at once, and both are the original's. The
// wide one -- built by `fld`, `fsub`, `fmul` and never taken off the stack --
// is what 0x007C4B80 (_ftol) truncates to the index. The narrow one is the
// `fst DWORD PTR [esp+0x10]` at 0x006533C1, written into the slot the argument
// arrived in, and it is what every later `fld`, `fcom` and `fsubr` reads. Two
// representations coexist in the original argument slot and x87 stack.
//
// The restored CRT call consumes the wide ST0 and returns the truncated
// int64 in EDX:EAX under the caller control word. The table uses signed low
// EAX as its index; an int32 cast loses that wrap and changes FP exceptions.
//
// Both comparisons are read off their masks. The nought test is mask 0x5 with
// `jnp` at 0x006533E3 -- one strict "less", and an unordered position walks on
// rather than falling to the first sample. The index test is mask 0x41 with
// `jne` at 0x00653406, which is a test for zero and not for parity: the whole
// part is stepped back only when it came out strictly above the position, so
// an unordered pair leaves it alone.
//
// The answer is wide on the path that interpolates and narrow on the two
// that read a sample straight out of the table. `long double` is right for
// both: a sample loaded from four bytes is exact at either width, and naming
// the return `float` would round the one path the original leaves at eighty
// bits.
long double NFS_THISCALL TableGetValue_6533b0(const void* table, float key) {
    return static_cast<const SampleTable*>(table)->Sample(key);
}

// Whether what the object has built up this step clears what it has spent, and
// whether it clears one whole unit besides. The carried amount is negated when
// it is below nought, which is a magnitude taken the long way round — and a
// NaN is left alone, because the mask keeps only the strict side. Falling
// short leaves the carried
// amount alone; clearing it always zeroes it, whichever way the second test
// went.
void NFS_THISCALL RaiseFlagWhenRateExceeds(void* self, float step) {
    auto* const obj = static_cast<::nfs::car::SuspensionRacer_Tire*>(self);
    const void* const table =
        At<const void*>(obj->field_104, 0x08);
    const unsigned index = obj->field_10c;

    const long double rate =
        (Wide(At<float>(table, index * 4 + 8)) * Constant(NFS_AT_INT(sharedFootPoundsToNewtonMetres)) *
             At<float>(table, index * 4) * NFS_OBJ(data_008F8A90) *
             obj->field_c8 +
         Wide(At<float>(table, 0x10)) * Constant(NFS_AT_INT(sharedFootPoundsToNewtonMetres)) *
             NFS_OBJ(data_008F8A94, .field_00) * obj->field_cc) *
        NFS_OBJ(data_008F8FE4, .field_00);

    long double carried = At<float>(self, 0xd0);
    // 0x0068E279: маска 0x5 с `jp` — знак меняется одному строгому «меньше»,
    // и не-число сквозь смену не идёт.
    if (carried < Constant(NFS_AT_INT(sharedFloatZero))) {
        carried = -carried;
    }

    const long double spent =
        NFS_OBJ(data_008F8FE0) * carried +
        Wide(obj->field_c4) * step;

    if (!(rate > spent)) {
        obj->field_134 = 0;
        return;
    }

    obj->field_134 = rate > Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) ? 1 : 0;
    At<unsigned>(self, 0xd0) = 0;
}

// A response curve with a pivot the game keeps in a word of its own and
// repairs in passing when it has fallen below a tenth. Below nought the answer
// is nought, above one it is one, and between them two rational pieces meet at
// the pivot. Equal to one is not the flat case: it goes through the curve.
// Neither the repair nor the choice between the pieces takes a NaN — both
// masks keep the strict side alone — and the answer of either piece comes
// back at the width the divide left it.
long double EaseWithPivot(float value, float strength) {
    if (value <= Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (value > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }

    // 0x006C347F: маска 0x5 с `jp` — на своей ветке остаётся одно строгое
    // «меньше», и ось, оказавшаяся не-числом, НЕ чинится.
    if (NFS_OBJ(easingResponsePivot) < Constant(NFS_AT_INT(earlySharedFloat0p1))) {
        ::nfs::StoreWordAt(NFS_AT_INT(easingResponsePivot), 0x3dcccccd);
    }

    // 0x006C34B8 кладёт изгиб в слот и обе кривые ниже читают его оттуда.
    // Выражение справа целиком из `float`, поэтому `const float` его не
    // сузит: нужен слот.
    volatile float bentSlot =
        (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) -
         Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / NFS_OBJ(easingResponsePivot) * value) *
        (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / strength - Constant(NFS_AT_INT(earlySharedFloatTwo)));
    const float bent = bentSlot;

    // 0x006C34C7: та же маска и тот же переход — первая кривая достаётся
    // одному строгому «меньше», а не-число идёт по второй.
    if (value < NFS_OBJ(easingResponsePivot)) {
        return value / (bent + Constant(NFS_AT_INT(sharedUnitAndBaseInterface)));
    }
    return (bent - value) / (bent - Constant(NFS_AT_INT(sharedUnitAndBaseInterface)));
}

// Sixteen offsets a half and one and a half of a texel out in each direction,
// laid out one to a sixteen byte slot. The two extents are read as unsigned,
// which is why the conversion carries the correction the original carries.


}  // namespace nfs::math

NFS_BIND_CODE(0x00696e50, nfs::math::AverageWeightedPoints);
NFS_DIAGNOSTIC_CODE(0x00696e50, nfs::math::AverageWeightedPoints);
NFS_BIND_CODE(0x006512f0, nfs::math::tCubic1D_ClampSecondDerivative);
NFS_DIAGNOSTIC_CODE(0x006512f0, nfs::math::tCubic1D_ClampSecondDerivative);
NFS_BIND_CODE(0x006c9440, nfs::math::ClipRayAgainstSlab);
NFS_DIAGNOSTIC_CODE(0x006c9440, nfs::math::ClipRayAgainstSlab);
NFS_BIND_CODE(0x00653790, nfs::math::InterpolateKeyedTable);
NFS_DIAGNOSTIC_CODE(0x00653790, nfs::math::InterpolateKeyedTable);
NFS_BIND_CODE(0x0068e220, nfs::math::RaiseFlagWhenRateExceeds);
NFS_DIAGNOSTIC_CODE(0x0068e220, nfs::math::RaiseFlagWhenRateExceeds);
NFS_BIND_CODE(0x006c3440, nfs::math::EaseWithPivot);
NFS_DIAGNOSTIC_CODE(0x006c3440, nfs::math::EaseWithPivot);
NFS_BIND_CODE(0x006c3a60, nfs::math::FillSixteenTapOffsets);
NFS_DIAGNOSTIC_CODE(0x006c3a60, nfs::math::FillSixteenTapOffsets);
NFS_BIND_CODE(0x006533b0, nfs::math::TableGetValue_6533b0);
NFS_DIAGNOSTIC_CODE(0x006533b0, nfs::math::TableGetValue_6533b0);

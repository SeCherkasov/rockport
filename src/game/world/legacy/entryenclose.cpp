#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/object_index_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float AbsoluteValue(float value);
void RotatePoint(const float* point, const void* matrix, float* result);
void Transpose4x4_4665b0(const void* source, void* destination);
void* MakePoint_4011c0(void* out, const void* v, unsigned w);
}  // namespace nfs::math
namespace nfs::sweep25 {
float LengthOfFour(const float* value);
}  // namespace nfs::sweep25



// Is the observer inside any of the listed volumes, one function at
// 0x004741F0.
//
// `mov ebx,ecx` at 0x00474209 with ecx not written before it, and a bare `ret`
// at both exits, so it is thiscall with no stack arguments and answers a byte
// in al -- 1 at 0x0047442D, 0 at 0x00474422.
//
// It walks the global list at 0x0092D07C, whose length is the word at
// 0x0092D084, and asks four questions of each entry before it asks the
// geometric one. Both the base and the length are read again at every turn
// (0x00474405 and 0x0047440A) while the cursor is carried across in esi, so a
// list that grows or moves under the walk is walked as the original walks it:
// the cursor is not re-derived, only the end is.
//
// The geometry is a box test in the volume's own frame. The entry names a
// point (slot 0x0C, widened to four floats with a trailing one by 0x004011C0),
// the observer's own place is the object at this+0x80 -- its first three
// floats scaled by 0.05 and added to the three at +0x20 -- and the difference
// between the two is measured, turned into the volume's frame by the
// transpose of its matrix, and compared against its half-extents on x and z.
// The length of the difference must first come out under the volume's radius
// (slot 0x14).
//
// The difference is built with a permutation and one negation, and it is the
// original's: 0x0047435B and 0x0047436E are both `fxch st(1)`, so the second
// component of the observer goes to the first slot with its sign turned, the
// third to the second and the first to the third. Written straight it would
// read as a plain subtraction, which it is not.
//
// Before that there is an alignment gate at 0x00474321: the volume's own
// direction (slot 0x34) dotted with the three floats at [this+0x1C]+0x50 --
// with the same permutation and sign -- must come out under 0.707 in
// magnitude, which is the cosine of forty-five degrees.
//
// Every comparison is read from its mask. Mask 0x5 with `jp` at 0x0047432C
// and 0x004743E7 sends "above", "equal" and "unordered" together down the
// rejecting branch, so what is left is a strict, ordered "below"; the same
// mask with `jnp` at 0x004743FF is that test with the branches the other way
// round. Mask 0x41 with `jne` at 0x004743B8 is a test for zero and keeps only
// "above", so an unordered length rejects the entry.
//
// 0x004011C0 (MakePoint_4011c0), 0x004665B0 (Transpose4x4_4665b0), 0x0046FEE0
// (LengthOfFour), 0x00466520 (RotatePoint) and 0x00401D10 (AbsoluteValue) are
// all addresses we have replaced, and the original reaches every one of them
// with `call rel32`, so all five go through `CodeAt`: a call by name would
// reach our copy even on an address the module has yielded to a neighbouring
// plugin.
//
// The value 0x004011C0 answers is the destination it was given, and the
// original reads the four words back through it (0x004742A0) rather than
// through the pointer it pushed. That is what is written here.
//
// The list at 0x0092D07C it walks is a world one -- volumes an observer can
// stand inside -- and nothing else in the body speaks for another subsystem.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<const T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// One wide operand is what makes an operation wide; see geom10.cpp.
inline long double Wide(float value) { return value; }

// `fabs` on the register stack, which is where the dot product still is.
inline long double AbsoluteWide(long double value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

using AskFn = bool(NFS_THISCALL*)(void*);
using FetchFn = void*(NFS_THISCALL*)(void*);
using PointFn = const void*(NFS_THISCALL*)(void*);
using TokenFn = const void*(NFS_THISCALL*)(void*);
using FillFn = void(NFS_THISCALL*)(void*, float*);
// The radius stays in st(0); naming it `float` would ask GCC to round it
// before the comparison the original makes against the four bytes it stored.
using RadiusFn = long double(NFS_THISCALL*)(void*);

using MakePointFn = void*(void* out, const void* source, unsigned trailing);
using TransposeFn = void(const void* source, void* destination);
using LengthFn = float(const float* value);
using RotateFn = void(const float* point, const void* matrix, float* result);
using AbsoluteFn = float(float value);

template <class Slot>
inline Slot SlotOf(void* object, unsigned offset) {
    return At<Slot>(At<void*>(object, 0x0), offset);
}

}  // namespace

// 0x004741F0.
bool NFS_THISCALL AnyEntryEncloses_4741f0(void* self) {
    const unsigned initialCount = Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(9u)));
    const void* const* cursor = Global<const void* const*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(9u)));
    if (cursor == cursor + initialCount) {
        return false;  // 0x00474215
    }

    for (;;) {
        do {
            void* const entry = const_cast<void*>(*cursor);

            // 0x00474226 and 0x00474238.
            if (!SlotOf<AskFn>(entry, 0x88)(entry)) {
                break;
            }
            if (SlotOf<AskFn>(entry, 0x5c)(entry)) {
                break;
            }

            // 0x00474247.
            void* volume = SlotOf<FetchFn>(entry, 0x4)(entry);
            if (volume == nullptr) {
                break;
            }

            // 0x0047425A. The volume must not be the one the observer is
            // already standing in.
            void* const observer = At<void*>(self, 0x80);
            const void* const held = At<const void*>(observer, 0x94);
            if (SlotOf<TokenFn>(volume, 0x70)(volume) == held) {
                break;
            }

            // 0x00474279.
            volume = SlotOf<FetchFn>(volume, 0x54)(volume);
            if (volume == nullptr) {
                break;
            }

            // 0x0047428F. The entry's place, widened with a trailing one.
            float staged[4];
            const void* const source = SlotOf<PointFn>(entry, 0xc)(entry);
            const unsigned* const made =
                static_cast<const unsigned*>(::nfs::Named<MakePointFn>(&::nfs::math::MakePoint_4011c0)(staged, source, 0x3f800000u));
            float place[4];
            At<unsigned>(place, 0x0) = made[0];
            At<unsigned>(place, 0x4) = made[1];
            At<unsigned>(place, 0x8) = made[2];
            At<unsigned>(place, 0xc) = made[3];

            // 0x004742C7, 0x004742D6 and 0x004742E9.
            float extent[3];
            SlotOf<FillFn>(volume, 0x48)(volume, extent);

            float matrix[16];
            SlotOf<FillFn>(volume, 0x40)(volume, matrix);

            float transposed[16];
            ::nfs::Named<TransposeFn>(&::nfs::math::Transpose4x4_4665b0)(matrix, transposed);

            // 0x004742FA.
            float direction[3];
            SlotOf<FillFn>(volume, 0x34)(volume, direction);

            // 0x004742FD..0x00474321. The dot is carried on the register
            // stack, so it is wide all the way to the `fabs`.
            const float* const axis = reinterpret_cast<const float*>(
                reinterpret_cast<char*>(At<void*>(self, 0x1c)) + 0x50);
            const long double alignment =
                (Wide(direction[1]) * axis[2] +
                 -Wide(direction[0]) * axis[1]) +
                Wide(direction[2]) * axis[0];
            if (!(AbsoluteWide(alignment) < Constant(NFS_AT_INT(sharedFloat0p707)))) {
                break;  // 0x0047432C
            }

            // 0x00474332..0x00474398. The observer's place, and the
            // difference from the entry's -- permuted, and with the first
            // component's sign turned.
            const void* const position = At<void*>(self, 0x80);
            volatile float firstSlot =
                Wide(At<float>(position, 0x0)) * Constant(NFS_AT_INT(earlySharedFloat0p05)) +
                At<float>(position, 0x20);
            const float first = firstSlot;
            const long double second =
                Wide(At<float>(position, 0x4)) * Constant(NFS_AT_INT(earlySharedFloat0p05)) +
                At<float>(position, 0x24);
            volatile float thirdSlot =
                Wide(At<float>(position, 0x8)) * Constant(NFS_AT_INT(earlySharedFloat0p05));
            const long double third =
                Wide(thirdSlot) + At<float>(position, 0x28);

            float difference[4];
            difference[0] = -second - place[0];
            difference[1] = third - place[1];
            difference[2] = first - place[2];
            difference[3] = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - place[3];

            // 0x0047439C. The length is stored as four bytes before it is
            // compared, so the comparison is against the rounded copy.
            const float length =
                ::nfs::Named<LengthFn>(&::nfs::sweep25::LengthOfFour)(difference);
            if (!(SlotOf<RadiusFn>(volume, 0x14)(volume) > length)) {
                break;  // 0x004743B8
            }

            // 0x004743CC. Into the volume's own frame, and a box test on x
            // and z. The second component is never looked at.
            float rotated[4];
            ::nfs::Named<RotateFn>(&::nfs::math::RotatePoint)(difference, transposed,
                                                 rotated);

            if (!(::nfs::Named<AbsoluteFn>(&::nfs::math::AbsoluteValue)(rotated[0]) <
                  extent[0])) {
                break;  // 0x004743E7
            }
            if (::nfs::Named<AbsoluteFn>(&::nfs::math::AbsoluteValue)(rotated[2]) <
                extent[2]) {
                return true;  // 0x004743FF
            }
        } while (false);

        // 0x00474405. The end is worked out again from the globals as they
        // stand now; the cursor is not.
        cursor += 1;
        const void* const* const base = Global<const void* const*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(9u)));
        if (cursor == base + Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(9u)))) {
            return false;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x004741f0, nfs::world::AnyEntryEncloses_4741f0);
NFS_DIAGNOSTIC_CODE(0x004741f0, nfs::world::AnyEntryEncloses_4741f0);

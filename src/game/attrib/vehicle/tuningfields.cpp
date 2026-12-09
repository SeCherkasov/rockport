// 0x007AD7D0 -- refresh three clamped float fields of an owner from the
// junkman tuning of up to two records.
//
// The body reads two triples of floats and hands them to three field objects
// of the owner. The first triple, A, comes from the record the owner names at
// +0x34; the second, B, from the record it names at +0x68, and that one is
// only looked up while the bit 1 at +0x12C of the object behind 0x0091CF90 is
// set. Both start as three zeroes (0x007AD7F1 through 0x007AD819) and stay so
// when their lookup does not answer.
//
// Where both triples end up is decided at 0x007AD942: when the byte at +0xB0
// of the object behind 0x0091CF90 +0x10 is above fifteen, B is overwritten by
// A, so the two clamps below both see the same numbers. Otherwise B keeps
// whatever its own lookup produced.
//
// Each field object then gets two clamps, not one. A's component goes through
// 0x0056CD20, which is our ClampIntoField<0x20,0x1C,0x28,0x24> -- it stores
// into +0x28 and keeps the previous value at +0x24. B's component is clamped
// between the same two bounds right here, spelled out by MSVC rather than
// called, and stored into +0x40. The virtual slot at +0x24 is then told.
//
// The order the components are handed out is the original's own and is not
// the order they were produced in: the field at +0xD8 gets component 2, the
// one at +0x11C component 0, and the one at +0x160 component 1 (0x007AD949,
// 0x007AD9A9, 0x007AD9F3).
//
// Both clamps take the low bound inclusively from below and the high bound
// inclusively from above, and both send an unordered value to the high bound:
// `test ah,0x41` with `jne` at 0x007AD97C keeps the low bound for everything
// that is not strictly above it, and `test ah,0x5` with `jnp` at 0x007AD994
// keeps the value only when it is strictly below the high one. Written with
// the comparisons in that direction, C++ agrees on a NaN without any
// negation.
//
// Convention: `this` arrives in ecx (`mov ebp,ecx` at 0x007AD7E9) and the
// body ends on a bare `ret` at 0x007ADA4D -- thiscall with no stack argument
// at all, so nothing is cleaned by either side.
//
// The SEH frame (0x007AD7D0..0x007AD7E4, the state byte at 0x007AD87E,
// 0x007AD8B2, 0x007AD8F7 and 0x007AD92B, the unregistration at 0x007ADA43)
// releases whichever of the two handles is live when a throw crosses it. It
// has no source form -- the module is built -fno-exceptions -- and both
// ordinary routes release their handle themselves.

#include "game/attrib/vehicle/junkman_tuning_readback.h"
#include "game/frontend/widgets/slider_control.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib
namespace nfs::frontend {
bool NFS_THISCALL Test_56f210(void* self, void* key);
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
}  // namespace nfs::frontend



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// The two records the owner names, and the table they are looked up in.
constexpr unsigned kFirstRecordAt = 0x34u;
constexpr unsigned kSecondRecordAt = 0x68u;
constexpr unsigned kOwnerSelectorAt = 0x1a8u;

// The three field objects, 0x44 apart.
constexpr unsigned kFieldOneAt = 0xd8u;
constexpr unsigned kFieldTwoAt = 0x11cu;
constexpr unsigned kFieldThreeAt = 0x160u;

// Inside a field object: the bounds ClampIntoField<0x20,0x1C,...> uses, and
// the slot this body fills beside it.
constexpr unsigned kLowAt = 0x20u;
constexpr unsigned kHighAt = 0x1cu;
constexpr unsigned kSecondValueAt = 0x40u;
constexpr unsigned kNotifySlot = 0x24u;

// The registry the owner is found in. Two slots of it at +0x10 are indexed by
// the owner's own selector; the first of the two is also asked for the byte
// that decides whether the second triple is thrown away.
constexpr auto kRegistry = NFS_DATA_LOCATION(bss_0091CF90);
constexpr unsigned kTableOffset = 0x414u;
constexpr unsigned kSecondEnabledAt = 0x12cu;
constexpr unsigned char kSecondEnabledBit = 0x1;
constexpr unsigned kShareLimitAt = 0xb0u;
constexpr unsigned char kShareLimit = 0xf;

// A record with no attribute of its own is marked by 0xFF at +0x10.
constexpr unsigned char kNoAttribute = 0xff;

using FindRecordFn = void* NFS_THISCALL(void*, unsigned);
using RecordAtFn = void* NFS_THISCALL(void*, unsigned char);
using TestFn = bool NFS_THISCALL(void*, void*);
using BlendFn = bool(CollectionHandle*, float*);
using ReleaseFn = void NFS_THISCALL(CollectionHandle*);
using NotifyFn = void NFS_THISCALL(void*);

}  // namespace

void NFS_THISCALL RefreshTuningFields_7ad7d0(void* self) {
    float first[3] = {0.0f, 0.0f, 0.0f};
    float second[3] = {0.0f, 0.0f, 0.0f};

    void* const owned = At<void*>(self, kFirstRecordAt);
    const int selector = At<int>(self, kOwnerSelectorAt);
    if (owned != nullptr && selector >= 0 && selector < 2) {
        // 0x007AD83E. The zero test is on the sum, not on the slot -- MSVC
        // takes the flags straight off the `add` at 0x007AD849 -- so it is
        // written on the arithmetic here as well.
        void* const entry =
            reinterpret_cast<void**>(Global<unsigned char*>(NFS_LOCATION_ADDRESS(kRegistry)) +
                                     0x10u)[selector];
        const unsigned table =
            reinterpret_cast<unsigned>(entry) + kTableOffset;
        if (table != 0) {
            void* const owner = reinterpret_cast<void*>(table);

            // 0x007AD855. The record the owner holds, found by the key it
            // keeps at +0x08.
            void* record = ::nfs::CodeAt<FindRecordFn>(0x0056ecc0u)(
                owner, At<unsigned>(owned, 0x8));
            if (record != nullptr) {
                CollectionHandle handle;
                CollectionHandle::BindPhysicsVehicle(&handle, At<unsigned>(record, 0x8));

                // 0x007AD877. The attribute index is a byte, and 0xFF means
                // the record carries none.
                const unsigned char index = At<unsigned char>(record, 0x10);
                if (index != kNoAttribute) {
                    // Both arguments are on the stack before either call: the
                    // handle belongs to the outer one, the index to the
                    // inner. 0x007AD888.
                    ::nfs::Named<TestFn>(&::nfs::frontend::Test_56f210)(
                        ::nfs::Named<RecordAtFn>(&::nfs::frontend::RecordAt_56f100)(owner, index),
                        &handle);
                }

                JunkmanTuningReadback::Blend(&handle, first);
                ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
            }

            // 0x007AD8BF. The second record is only looked up when the bit is
            // set; when it is clear the previous record is used again, and
            // when that one was null the whole block is skipped.
            if ((At<unsigned char>(Global<unsigned char*>(NFS_LOCATION_ADDRESS(kRegistry)),
                                   kSecondEnabledAt) &
                 kSecondEnabledBit) != 0) {
                record = ::nfs::CodeAt<FindRecordFn>(0x0056ecc0u)(
                    owner, At<unsigned>(self, kSecondRecordAt));
            }
            if (record != nullptr) {
                CollectionHandle handle;
                CollectionHandle::BindPhysicsVehicle(&handle, At<unsigned>(record, 0x8));

                const unsigned char index = At<unsigned char>(record, 0x10);
                if (index != kNoAttribute) {
                    ::nfs::Named<TestFn>(&::nfs::frontend::Test_56f210)(
                        ::nfs::Named<RecordAtFn>(&::nfs::frontend::RecordAt_56f100)(owner, index),
                        &handle);
                }

                JunkmanTuningReadback::Blend(&handle, second);
                ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
            }
        }
    }

    // 0x007AD939. Above the limit the second triple is not its own any more.
    void* const anchor =
        reinterpret_cast<void**>(Global<unsigned char*>(NFS_LOCATION_ADDRESS(kRegistry)) + 0x10u)[0];
    if (At<unsigned char>(anchor, kShareLimitAt) > kShareLimit) {
        second[0] = first[0];
        second[1] = first[1];
        second[2] = first[2];
    }

    // 0x007AD963, 0x007AD9AD and 0x007AD9F7. The same six instructions three
    // times over, written out because the original writes them out.
    {
        void* const field = static_cast<unsigned char*>(self) + kFieldOneAt;
        static_cast<::nfs::frontend::SliderControl*>(field)->SetValue(
            __builtin_bit_cast(unsigned, first[2]));
        const float low = At<float>(field, kLowAt);
        float held = second[2] > low ? second[2] : low;
        const float high = At<float>(field, kHighAt);
        held = held < high ? held : high;
        At<float>(field, kSecondValueAt) = held;
        reinterpret_cast<NotifyFn*>(VtableOf(field)[kNotifySlot / 4])(field);
    }
    {
        void* const field = static_cast<unsigned char*>(self) + kFieldTwoAt;
        static_cast<::nfs::frontend::SliderControl*>(field)->SetValue(
            __builtin_bit_cast(unsigned, first[0]));
        const float low = At<float>(field, kLowAt);
        float held = second[0] > low ? second[0] : low;
        const float high = At<float>(field, kHighAt);
        held = held < high ? held : high;
        At<float>(field, kSecondValueAt) = held;
        reinterpret_cast<NotifyFn*>(VtableOf(field)[kNotifySlot / 4])(field);
    }
    {
        void* const field = static_cast<unsigned char*>(self) + kFieldThreeAt;
        static_cast<::nfs::frontend::SliderControl*>(field)->SetValue(
            __builtin_bit_cast(unsigned, first[1]));
        const float low = At<float>(field, kLowAt);
        float held = second[1] > low ? second[1] : low;
        const float high = At<float>(field, kHighAt);
        held = held < high ? held : high;
        At<float>(field, kSecondValueAt) = held;
        reinterpret_cast<NotifyFn*>(VtableOf(field)[kNotifySlot / 4])(field);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007ad7d0, nfs::attrib::RefreshTuningFields_7ad7d0);
NFS_DIAGNOSTIC_CODE(0x007ad7d0, nfs::attrib::RefreshTuningFields_7ad7d0);

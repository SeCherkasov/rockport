#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/state/collection_key_pin.h"
#include <cstddef>

#include "game/sim/object_index_storage.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "core/original_data/location.h"
#include "game/audio/effects/sfx_object.h"
#include "game/audio/curves/interpolation_line.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/class_00898bc4.h"
#include "game/audio/mixer/nfsmixmapstate.h"

#include "game/audio/legacy/audiomem.h"
#include "game/audio/legacy/class_00898740.h"
#include "game/audio/legacy/class_0089983c.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.




// The 0x004E3AB0..0x004E7BC0 block, forty-five addresses.
//
// There is no single subsystem here. Two thirds of the batch are the small
// shapes that repeat all over this range -- a member released under the CRT
// lock and its slot cleared, a constructor that zeroes a fixed list of fields
// and writes a vtable, an accessor that turns an index into an address -- and
// the rest are self-contained pieces of arithmetic: a cents-to-ratio curve
// built out of a doubling loop and two tables, two table lookups that also
// publish their intermediate results into globals, and a clamp chain.
//
// What is skipped and why: 0x004E6150 and 0x004E6480 open an SEH frame
// (`push 0xffffffff / push <scope> / mov eax,fs:0x0`) and this module is built
// without unwinding. 0x004E4270, 0x004E5540 and 0x004E7470 are reached through
// OriginalAt from src/game/audio/legacy/momentleaves.cpp, from audio/factories.cpp and from msvc/relay.cpp;
// replacing any of them would send those calls back into us instead of into the
// game, which is exactly what `make abi` looks for.
//
// Seven of the callees are ours already and are called by name rather than by
// address, because our own jump stands at the first byte of each: going through
// OriginalAt would come straight back here.

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float* result, const float* base,
                             const float* direction, float amount);
}  // namespace nfs::math

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x004E3E10. Record 0x60 bytes wide, base at +0x5C.
void* NFS_THISCALL SlotAt_4e3e10(void* self, int index) {
    return At<unsigned char*>(self, 0x5c) +
           static_cast<unsigned>(index) * 0x60u;
}

// 0x004E45B0. Record 0x14 bytes wide, base at +0x04.
void* NFS_THISCALL SlotAt_4e45b0(void* self, int index) {
    return At<unsigned char*>(self, 0x4) +
           static_cast<unsigned>(index) * 0x14u;
}

// 0x004E3EB0. Constructor: vtable, two words at +0x28, six at +0x08, a byte
// at +0x34 and thirteen more from +0x38 to +0x68, all zero.
void* NFS_THISCALL Construct_4e3eb0(void* self) {
    auto* const obj = static_cast<Class_00898BC4*>(self);
    obj->field_0 = NFS_AT(rdata_00898BBC, 0x8);
    At<unsigned>(self, 0x28) = 0;
    obj->field_2c = 0;
    obj->field_8 = 0;
    obj->field_c = 0;
    obj->field_10 = 0;
    obj->field_14 = 0;
    obj->field_18 = 0;
    obj->field_1c = 0;
    obj->field_34 = 0;
    obj->field_38 = 0;
    obj->field_3c = 0;
    obj->field_40 = 0;
    obj->field_44 = 0;
    obj->field_48 = 0;
    obj->field_4c = 0;
    obj->field_50 = 0;
    obj->field_54 = 0;
    obj->field_58 = 0;
    obj->field_5c = 0;
    obj->field_60 = 0;
    obj->field_64 = 0;
    obj->field_68 = 0;
    return self;
}

// 0x004E4000. Five arguments into five consecutive globals, nothing else.
void StoreFive_4e4000(unsigned first, unsigned second, unsigned third,
                      unsigned fourth, unsigned fifth) {
    MixMapCallbacks::InstallRaw(first, second, third, fourth, fifth);
}

// 0x004E4040. Forward both arguments to the third slot of the object at +0x28,
// but only while the flag at +0x34 is set.
//
// The original does it with a tail jump through the vtable, which is what fixes
// the convention on the other side: the callee has to take the two words off
// the stack itself, or the `ret 0x8` this function promises its own caller
// would not balance.
void NFS_THISCALL NFSMixMaster_ProcessMixMap(void* self, unsigned first, unsigned second) {
    if (At<unsigned char>(self, 0x34) == 0) {
        return;
    }
    void* const target = At<void*>(self, 0x28);
    using SlotFn = void* NFS_THISCALL(void*, unsigned, unsigned);
    SlotFn* const slot = reinterpret_cast<SlotFn*>(
        (*reinterpret_cast<unsigned**>(target))[2]);
    slot(target, first, second);
}

// 0x004E4060. A whole number of steps turned into a multiplier.
//
// 0x4B0 steps double the answer and 0x64 of them are one entry of the coarse
// table, so the argument is first folded into the range the two tables cover:
// the doubling loop runs once per whole 0x4B0 in either direction, and what is
// left goes to the tables as a quotient and a remainder of 0x64.
//
// Both halves of the fold double rather than halve -- the sign is not consumed
// there but held aside from the first instruction, and it is the tail that
// decides. The positive tail multiplies by both table entries; the negative one
// divides by all three of them, doubling included, which is the same curve
// mirrored about one.
//
// The intermediate never leaves the x87 stack in the original, so it must not
// leave the extended format here either: everything below is long double, and
// the two tables are read as the floats they are.
long double Curve_4e4060(int steps) {
    const bool below = steps < 0;
    long double value = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));

    if (steps >= 0x4b0) {
        unsigned whole = static_cast<unsigned>(steps) / 0x4b0u;
        steps += static_cast<int>(whole) * -0x4b0;
        do {
            value = value + value;
        } while (--whole != 0);
    }
    if (steps <= -0x4b0) {
        unsigned whole =
            static_cast<unsigned>(-0x4b0 - steps) / 0x4b0u + 1u;
        steps += static_cast<int>(whole) * 0x4b0;
        do {
            value = value + value;
        } while (--whole != 0);
    }

    const int magnitude = below ? -steps : steps;
    const int coarse = magnitude / 0x64;
    const int fine = magnitude % 0x64;
    const auto& coarse_table = gainCurveStorage.tables.semitoneRatio;
    const auto& fine_table = gainCurveStorage.tables.centRatio;

    if (!below) {
        return value * (static_cast<long double>(fine_table[fine]) *
                        coarse_table[coarse]);
    }
    const long double one = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    return ((one / coarse_table[coarse]) / value) * (one / fine_table[fine]);
}

namespace {

int GainWord(int remainder) {
    constexpr int kForwardLast = 602;
    constexpr int kInverseSize = 512;
    // Stock IDIV leaves a signed remainder in [-601, 601].
    if (remainder <= 0) {
        return gainCurveStorage.tables.forwardGain[kForwardLast + remainder];
    }
    if (remainder <= kInverseSize) {
        return gainCurveStorage.tables.inverseGain[remainder - 1];
    }
    return gainCurveStorage.tables.shape[remainder - kInverseSize - 1];
}

} // namespace

// 0x004E4120. Divide by 0x25A, publish the quotient and the remainder negated
// into two globals, and use the signed remainder to pick a gain word. The
// quotient is then how far that word is shifted down.
//
// The original computes the quotient twice -- once by the reciprocal
// multiplication that gives it negated, once by the divide that also gives the
// remainder -- and both are what the globals get.
int Lookup_4e4120(int value) {
    if (value == 0) {
        return 0x7fff;
    }
    const int whole = value / 0x25a;
    const int part = value % 0x25a;
    Global<int>(NFS_AT(bss_00914420)) = -whole;
    Global<int>(NFS_AT(bss_00914424)) = -part;

    int found = GainWord(part);
    found >>= static_cast<unsigned>(-whole) & 31u;
    Global<int>(NFS_AT(bss_0091441C)) = found;
    if (found < 0x32) {
        found = 0;
        Global<int>(NFS_AT(bss_0091441C)) = found;
    }
    return found;
}

// 0x004E4290. The low byte filled in with ones.
unsigned Pack_4e4290(unsigned value) {
    return (value << 8) | 0xffu;
}

// 0x004E44C0. Two curve lookups mixed by a weight that runs from zero to
// 0x3FFF, doubled here so that it meets 0x7FFF at the top.
//
// The second lookup is skipped when the weight is zero -- its half of the sum
// would be zero anyway -- and the 0x7FFF left in its place is never read.
// The second argument is not touched by the original at all.
//
// The curve lookup at 0x004E42A0 is ours now (AngleTable_4e42a0), so the call
// goes through CodeAt: OriginalAt on a replaced address reaches our own body
// through the jump, not the game's.
int Blend_4e44c0(int first, int, const int* pair, int weight) {
    using CurveFn = int(int, int, int);
    const int low = ::nfs::CodeAt<CurveFn>(0x004e42a0u)(first, pair[0], 0);
    int high = 0x7fff;
    if (weight != 0) {
        high = ::nfs::CodeAt<CurveFn>(0x004e42a0u)(first, pair[1], 0);
    }
    const int scaled = weight * 2;
    return (((0x7fff - scaled) * low) >> 15) + ((scaled * high) >> 15);
}

// 0x004E4B30. Linear search over an array of two-word records for the one that
// equals the record at `key`, comparing the second word first. Returns `end`
// when nothing matches, and `begin` unexamined when the range is empty.
void* Find_4e4b30(void* begin, void* end, const void* key) {
    unsigned* probe = static_cast<unsigned*>(begin);
    unsigned* const last = static_cast<unsigned*>(end);
    if (probe == last) {
        return begin;
    }
    const unsigned* const want = static_cast<const unsigned*>(key);
    const unsigned second = want[1];
    for (;;) {
        if (probe[1] == second && probe[0] == want[0]) {
            break;
        }
        probe += 2;
        if (probe == last) {
            break;
        }
    }
    return probe;
}

// 0x004E4E30. Run the three-component multiply-add into a scratch vector on
// the frame and copy it out. The scratch is what makes the call safe to write
// with the destination aliasing either source.
void Store3_4e4e30(void* out, const float* base, const float* direction,
                   float amount) {
    float scratch[4];
    ::nfs::math::MultiplyAdd3IntoFirst(scratch, base, direction, amount);
    At<float>(out, 0x0) = scratch[0];
    At<float>(out, 0x4) = scratch[1];
    At<float>(out, 0x8) = scratch[2];
}

// 0x004E5360. Allocate a 0x44-byte record out of the audio pool, clear the
// twelve fields the constructor owns and write the vtable. A pool that cannot
// serve the request gives a null back unchanged.
void* Create_4e5360() {
    void* const record = ::nfs::audio::Alloc(
        0x44, Global<const char*>(NFS_AT(data_008EF9B8)), 0);
    if (record == nullptr) {
        return nullptr;
    }
    At<unsigned>(record, 0x04) = 0;
    At<unsigned>(record, 0x08) = 0;
    At<unsigned>(record, 0x0c) = 0;
    At<unsigned>(record, 0x10) = 0;
    At<unsigned>(record, 0x14) = 0;
    At<unsigned>(record, 0x20) = 0;
    At<unsigned>(record, 0x24) = 0;
    At<unsigned>(record, 0x2c) = 0;
    At<unsigned>(record, 0x30) = 0;
    At<unsigned>(record, 0x34) = 0;
    At<unsigned>(record, 0x3c) = 0;
    At<unsigned>(record, 0x40) = 0;
    At<unsigned>(record, 0x00) = NFS_AT(rdata_008985D0, 0x44);
    return record;
}

// The constructor that goes with Create_4e5360's record: the same twelve
// fields, one more at +0x44, and a vtable of the derived class. Three of them
// differ in nothing but that pointer.
template <auto Vtable>
void* NFS_THISCALL ClearThenTag(void* self) {
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x44) = 0;
    return self;
}

// The other constructor of the block: six words and a byte cleared, a vtable, a
// small integer at +0x1C and a float at +0x20, and a global byte flag raised on
// the way. Three of them, differing only in those three numbers.
template <auto Vtable, unsigned Kind, unsigned Limit>
void* NFS_THISCALL ClearThenLimit(void* self) {
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned char>(self, 0x18) = 0;
    At<unsigned>(self, 0x10) = 0;
    Global<unsigned char>(CollectionKeyPinAddress()) = 1;
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x1c) = Kind;
    At<unsigned>(self, 0x20) = Limit;
    return self;
}

// 0x004E5C80. Add this frame's cost to the running total at 0x00911ED4.
//
// The cost is three things added up: one for a bit that is clear in the world's
// word at +0x12C, and the two counters at 0x0092CE44 and 0x0092CFC4. A frame
// with nothing active at all, and a frame that costs more than four, both pay
// the flat four instead. Two or less also raises the byte at 0x009142E7 and
// bumps a second counter -- that byte is cleared on entry, so it stands for
// this frame only.
void CSTATEMGR_AICar_QueueSlots() {
    void* const world = NFS_OBJ(bss_0091CF90, .field_00);
    Global<unsigned char>(NFS_AT(bss_009142E7)) = 0;
    const unsigned quiet = (At<unsigned>(world, 0x12c) >> 2) & 1u;

    void* const primary = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    unsigned active;
    if (primary != nullptr) {
        active = At<unsigned>(primary, 0x1968);
    } else {
        active = reinterpret_cast<unsigned>(::nfs::race::RaceDatabase::ReadStartupRace(
            static_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))));
    }
    if (active == 0) {
        Global<int>(NFS_AT(bss_00911ED4)) += 4;
        return;
    }

    const int cost = ((quiet == 0) ? 1 : 0) + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(7u))) +
                     Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(3u)));
    if (cost > 4) {
        Global<int>(NFS_AT(bss_00911ED4)) += 4;
        return;
    }
    if (cost <= 2) {
        Global<int>(NFS_AT(bss_00911ED4, 0x4)) += 1;
        Global<unsigned char>(NFS_AT(bss_009142E7)) = 1;
    }
    Global<int>(NFS_AT(bss_00911ED4)) += cost;
}

// 0x004E6530. Rebuild the list at +0x10 through 0x004E6330 and then count how
// many of its nodes carry the flag at +0x38, leaving the count at +0x24.
void NFS_THISCALL Recount_4e6530(void* self, unsigned first) {
    auto* const obj = static_cast<::nfs::audio::Class_00898740*>(self);
    ::nfs::CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x004e6330u)(self, first);

    int live = 0;
    void* node = obj->field_10;
    if (node != nullptr) {
        do {
            if (At<unsigned char>(node, 0x38) != 0) {
                ++live;
            }
            node = At<void*>(node, 0x4);
        } while (node != nullptr);
    }
    obj->field_24 = live;
}


// 0x004E6640. Two members, each with a global census that goes down with it.



// 0x004E68B0. One member at +0x28, and the byte at +0x08 lowered afterwards.


// 0x004E68E0. Turn the four signed offsets the object at +0x28 carries into the
// three numbers the record at +0x0C is steered by.
//
// Each pair -- 0x40 against 0x34, then 0x44 against 0x38 -- contributes the
// larger of its two magnitudes, scaled by 32 and clamped into 0..0x7FFF. The
// first goes to two fields of the record outright. The second is admitted to
// +0x04 only within 0x1F4 of what is there, and then, taken together with the
// first as whichever is larger, to +0x0C within 0xBB8 of what is there.


// 0x004E6CD0. Raise the retire flag on the record at +0x10, forget the object
// at +0x28, copy one byte out of the descriptor two hops behind +0x14, and let
// the base class finish. The original ends in a tail jump, so whatever the base
// leaves in eax is this function's answer too.
unsigned NFS_THISCALL Reset_4e6cd0(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_0089983C*>(self);
    void* const record = At<void*>(self, 0x10);
    if (record != nullptr) {
        At<unsigned>(record, 0x3c) = 1;
    }
    void* const owner = At<void*>(self, 0x14);
    At<unsigned>(self, 0x28) = 0;
    void* const state = At<void*>(owner, 0x34);
    void* const descriptor = At<void*>(state, 0x208);
    obj->field_34 = At<unsigned char>(descriptor, 0x4d);
    return SFXObj::InitializeControlVoice(static_cast<SFXObj*>(self));
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3e10, nfs::audio::SlotAt_4e3e10);
NFS_DIAGNOSTIC_CODE(0x004e3e10, nfs::audio::SlotAt_4e3e10);
NFS_BIND_CODE(0x004e3eb0, nfs::audio::Construct_4e3eb0);
NFS_DIAGNOSTIC_CODE(0x004e3eb0, nfs::audio::Construct_4e3eb0);
NFS_BIND_CODE(0x004e4000, nfs::audio::StoreFive_4e4000);
NFS_DIAGNOSTIC_CODE(0x004e4000, nfs::audio::StoreFive_4e4000);
NFS_BIND_CODE(0x004e4040, nfs::audio::NFSMixMaster_ProcessMixMap);
NFS_DIAGNOSTIC_CODE(0x004e4040, nfs::audio::NFSMixMaster_ProcessMixMap);
NFS_BIND_CODE(0x004e4060, nfs::audio::Curve_4e4060);
NFS_DIAGNOSTIC_CODE(0x004e4060, nfs::audio::Curve_4e4060);
NFS_BIND_CODE(0x004e4120, nfs::audio::Lookup_4e4120);
NFS_DIAGNOSTIC_CODE(0x004e4120, nfs::audio::Lookup_4e4120);
NFS_BIND_CODE(0x004e4290, nfs::audio::Pack_4e4290);
NFS_DIAGNOSTIC_CODE(0x004e4290, nfs::audio::Pack_4e4290);
NFS_BIND_CODE(0x004e44c0, nfs::audio::Blend_4e44c0);
NFS_DIAGNOSTIC_CODE(0x004e44c0, nfs::audio::Blend_4e44c0);
NFS_BIND_CODE(0x004e45b0, nfs::audio::SlotAt_4e45b0);
NFS_DIAGNOSTIC_CODE(0x004e45b0, nfs::audio::SlotAt_4e45b0);
NFS_BIND_CODE(0x004e4b30, nfs::audio::Find_4e4b30);
NFS_DIAGNOSTIC_CODE(0x004e4b30, nfs::audio::Find_4e4b30);
NFS_BIND_CODE(0x004e4e30, nfs::audio::Store3_4e4e30);
NFS_DIAGNOSTIC_CODE(0x004e4e30, nfs::audio::Store3_4e4e30);
NFS_BIND_CODE(0x004e5360, nfs::audio::Create_4e5360);
NFS_DIAGNOSTIC_CODE(0x004e5360, nfs::audio::Create_4e5360);
NFS_BIND_CODE(0x004e5400, nfs::audio::ClearThenTag<NFS_COPY_LOCATION(rdata_00898BBC, 0x6c)>);
NFS_DIAGNOSTIC_CODE(0x004e5400, nfs::audio::ClearThenTag<NFS_COPY_LOCATION(rdata_00898BBC, 0x6c)>);
NFS_BIND_CODE(0x004e56c0, nfs::audio::ClearThenTag<NFS_COPY_LOCATION(rdata_00898BBC, 0x11c)>);
NFS_DIAGNOSTIC_CODE(0x004e56c0, nfs::audio::ClearThenTag<NFS_COPY_LOCATION(rdata_00898BBC, 0x11c)>);
NFS_BIND_CODE(0x004e6110, nfs::audio::ClearThenTag<NFS_COPY_LOCATION(rdata_00898BBC, 0x188)>);
NFS_DIAGNOSTIC_CODE(0x004e6110, nfs::audio::ClearThenTag<NFS_COPY_LOCATION(rdata_00898BBC, 0x188)>);
NFS_BIND_CODE(0x004e5bb0, nfs::audio::ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x148), 3, 0x42820000u>);
NFS_DIAGNOSTIC_CODE(0x004e5bb0, nfs::audio::ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x148), 3, 0x42820000u>);
NFS_BIND_CODE(0x004e5c30, nfs::audio::ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x168), 1, 0x43070000u>);
NFS_DIAGNOSTIC_CODE(0x004e5c30, nfs::audio::ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x168), 1, 0x43070000u>);
NFS_BIND_CODE(0x004e6280, nfs::audio::ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x1b4), 5, 0x43070000u>);
NFS_DIAGNOSTIC_CODE(0x004e6280, nfs::audio::ClearThenLimit<NFS_COPY_LOCATION(rdata_00898BBC, 0x1b4), 5, 0x43070000u>);
NFS_BIND_CODE(0x004e5c80, nfs::audio::CSTATEMGR_AICar_QueueSlots);
NFS_DIAGNOSTIC_CODE(0x004e5c80, nfs::audio::CSTATEMGR_AICar_QueueSlots);
NFS_BIND_CODE(0x004e6530, nfs::audio::Recount_4e6530);
NFS_DIAGNOSTIC_CODE(0x004e6530, nfs::audio::Recount_4e6530);
NFS_BIND_CODE(0x004e6cd0, nfs::audio::Reset_4e6cd0);
NFS_DIAGNOSTIC_CODE(0x004e6cd0, nfs::audio::Reset_4e6cd0);

#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/scenes/scene_car_slots.h"
#include "game/anim/channels/door_fade_storage.h"
#include "game/world/spatial/spacenode.h"
#include "game/anim/resources/animation_runtime.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/cbasiccharacteranimentity.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Leaves of the animation player, 0x00445ba0 through 0x00448180.
//
// They belong together because they all speak the same two dialects. One is
// plain field traffic on an object whose flag word sits at +0x34 and whose
// clock lives at +0x5c..+0x70: set a bit, drop a value next to it, read one
// back. The other is frame arithmetic against the two constants at 0x0089309c
// (30.0) and 0x008934e0 (1/30): a value held in seconds is handed out in
// frames by dividing, and a value handed in as frames is stored in seconds by
// multiplying. Nothing here allocates, nothing here loops over data, and every
// one of them is a leaf apart from the three that hand off to code we already
// own.
//
// 0x004466b0 and 0x00446d50 are byte-for-byte twins that MSVC 7.1 never merged;
// This remaining twin is written once and hooked twice.

namespace nfs::str {
unsigned HashSeeded(const char* text, unsigned seed);
}  // namespace nfs::str

namespace nfs::anim {
namespace {

template <class T>
T& Global(::nfs::Address address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// or [ecx+0x34],<flag> / mov eax,[esp+4] / mov [ecx+<offset>],eax / ret 4.
// The value in eax on the way out is the argument the store has just consumed;
// none of the three call sites this shape has looks at it.
template <unsigned Flag, unsigned Offset>
void NFS_THISCALL SetFlagThenStore(void* self, unsigned value) {
    At<unsigned>(self, 0x34) |= Flag;
    At<unsigned>(self, Offset) = value;
}

// A word and four separate bytes, in that order, and `this` handed back in
// eax the way MSVC returns it from a constructor.
void* NFS_THISCALL Construct_446150(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned char>(self, 0x04) = 0;
    At<unsigned char>(self, 0x05) = 0;
    At<unsigned char>(self, 0x06) = 0;
    At<unsigned char>(self, 0x07) = 0;
    return self;
}

// An address inside the object: sixty-four-byte records starting at +0x808.
void* NFS_THISCALL ElementAt_446170(void* self, unsigned index) {
    return static_cast<unsigned char*>(self) + 0x808 + index * 0x40;
}

// Eight-byte records starting at +0x04; both words go to the caller's buffer.
void NFS_THISCALL LoadPair_4461a0(void* self, unsigned index, unsigned* out) {
    out[0] = At<unsigned>(self, 0x04 + index * 8);
    out[1] = At<unsigned>(self, 0x08 + index * 8);
}

// A bare five-byte jump onto 0x004a8650, which takes no arguments and cleans
// nothing off the stack, so a call and a return stand in for the jump exactly.
void Relay_446370() { anim::AnimationRuntime::Shutdown(); }

// The tail jump only happens while the flag at +0xf4 is still clear; 0x007477a0
// is the recursive walk that sets it. Nothing on the stack, so the call form is
// equivalent to the original's jump.
void NFS_THISCALL RunIfClear_446550(void* self) {
    if (At<unsigned>(self, 0xf4) == 0) {
        ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(self));
    }
}


// The next four all reach the same subordinate object through +0x14 and do
// nothing when it is absent.
void NFS_THISCALL SetFlag_4466a0(void* self) {
    void* const target = At<void*>(self, 0x14);
    if (target != nullptr) {
        At<unsigned>(target, 0x34) |= 0x8;
    }
}

bool NFS_THISCALL FieldEqualsOne_4466b0(void* self) {
    void* const target = At<void*>(self, 0x14);
    return target != nullptr && At<int>(target, 0x10) == 1;
}

// The scaled path multiplies frames into seconds; the raw path copies the word
// across without going through the coprocessor at all, which is why the
// argument arrives here as a word rather than as a float.
void NFS_THISCALL StoreScaled_4466f0(void* self, unsigned raw, bool scaled) {
    void* const target = At<void*>(self, 0x14);
    if (target == nullptr) {
        return;
    }
    if (scaled) {
        ::nfs::StoreWord<float>(target, 0x68, __builtin_bit_cast(float, raw) *
                                  At<float>(target, 0x60) *
                                  AnimationFramesPerSecond());
    } else {
        At<unsigned>(target, 0x68) = raw;
    }
}

float NFS_THISCALL LoadScaled_446720(void* self, bool scaled) {
    void* const target = At<void*>(self, 0x14);
    if (target == nullptr) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (scaled) {
        return At<float>(target, 0x68) / At<float>(target, 0x60) *
               Constant(NFS_AT_INT(sharedFloatOneThirtieth));
    }
    return At<float>(target, 0x68);
}

// The distance between two marks, in frames, provided both of them are at or
// below the bound; out of range, and with no subordinate object at all, the
// answer is the 9999999.0 at 0x00893540. Both call sites return this value
// straight to their own callers.
//
// The comparisons are written so that an unordered pair -- either argument a
// NaN -- takes the same way out the original's `fnstsw`/`test ah,0x41` does.
template <unsigned LimitOffset, unsigned RateOffset>
float NFS_THISCALL ScaledDifference(void* self, float first, float second) {
    void* const target = At<void*>(self, 0x14);
    if (target == nullptr) {
        return Constant(NFS_AT_INT(rdata_00893540));
    }
    const float limit = At<float>(target, LimitOffset);
    if (first > limit || second > limit) {
        return Constant(NFS_AT_INT(rdata_00893540));
    }
    return (second - first) / At<float>(target, RateOffset) *
           Constant(NFS_AT_INT(sharedFloatOneThirtieth));
}

unsigned NFS_THISCALL Element_446930(void* self, unsigned index) {
    return At<unsigned>(self, 0x44 + index * 4);
}

float NFS_THISCALL Get_4469d0(void* self) {
    return At<float>(self, 0x5c) * At<float>(self, 0x40);
}

void NFS_THISCALL Clear_446af0(void* self) {
    At<unsigned char>(self, 0x2b1) = 0;
}

// One bit out of the bitmap the object keeps at +0x84c. The index shift is
// arithmetic in the original (`sar`), so the argument is signed; the answer is
// the masked byte, not a zero-or-one.
unsigned NFS_THISCALL TestBit_446b00(void* self, int index) {
    const unsigned char* const bits = At<const unsigned char*>(self, 0x84c);
    return bits[index >> 3] & (1u << (index & 7));
}

// Three fixed suffixes -- "_t", "_q", "_s" -- hashed with the caller's value as
// the seed. The original swaps its two stack slots around and tail-jumps into
// the hash; 0x00460c20 is ours, so it is called by name.
unsigned HashByKind_446cf0(unsigned seed, unsigned kind) {
    if (kind == 0) {
        return str::HashSeeded(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008935A4)),
                               seed);
    }
    if (kind == 1) {
        return str::HashSeeded(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008935A0)),
                               seed);
    }
    if (kind == 2) {
        return str::HashSeeded(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089359C)),
                               seed);
    }
    return 0;
}

// A sort predicate over one signed byte reached two hops in. `setge` is the
// signed form, and the byte is compared as a byte.
int CompareByByte29_446dc0(void* first, void* second) {
    const signed char left = At<signed char>(At<void*>(first, 0x08), 0x29);
    const signed char right = At<signed char>(At<void*>(second, 0x08), 0x29);
    return left >= right ? 1 : 0;
}

// Three words and a tag into the globals at 0x0090daa0 and 0x0090da08, and the
// same four back out. Both call sites of the first drop eax on the floor.


// The answer is 1 on both paths; the flag only decides whether the globals or
// zeroes come back.


void Reset_447240() {
    auto& progress = SceneLoading();
    auto& arena = SceneArena();
    progress.registeredFirstBand = 0;
    progress.registeredSecondBand = 0;
    const unsigned saved = reinterpret_cast<unsigned>(arena.memory);
    progress.active = 1;
    arena.cursor = saved;
}

// A bump cursor rounded up to sixteen. The unrounded sum is stored first and
// then overwritten, which is visible to anyone reading the cursor in between.
unsigned AdvanceAligned_447260(unsigned* cursor, unsigned delta) {
    unsigned value = *cursor + delta;
    *cursor = value;
    const unsigned remainder = value & 0xf;
    if (remainder != 0) {
        value = value - remainder + 0x10;
        *cursor = value;
    }
    return value;
}

// Four parallel arrays of four floats each, indexed by the slot. A second
// argument at or below zero means the slot carries only `first`; above zero it
// carries the span as well. The bound is checked signed and both ends bail out
// on the same return.
void StoreSlot_447390(int slot, float first, float second, float third) {
    if (slot < 0 || static_cast<unsigned>(slot) >= kDoorFadeChannelCount) {
        return;
    }
    auto& state = DoorFadeChannelsState();
    auto& output = DoorFadeChannelsOutput();
    using Word = unsigned __attribute__((may_alias));
    *reinterpret_cast<Word*>(&state.elapsed[slot]) = 0u;
    if (second > Constant(NFS_AT_INT(sharedFloatZero))) {
        state.duration[slot] = second;
        state.start[slot] = first;
        state.delta[slot] = third - first;
        output[slot] = first;
    } else {
        *reinterpret_cast<Word*>(&state.duration[slot]) = 0u;
        output[slot] = first;
    }
}

// Sixteen-byte records from 0x0090dba0 to 0x0090dca0, walked from the +0x04
// field the way the original walks them. A record is a candidate only while
// the word at +0x0c is not negative; the first whose +0x04 matches has its
// +0x08 cleared and the walk stops there. The lone caller overwrites eax on
// the next instruction, so nothing comes back.
//
// The empty asm keeps the cursor opaque. Without it GCC unrolls all sixteen
// turns at -O3 and writes out thirty-three absolute addresses, not one of
// which the original spells out -- `make consts` would have to carry every
// one of them. With it, 0x0090dba4 is the only address this function names,
// and the original names it too.
void ClearMatching_447770(unsigned key) {
    const unsigned firstCar = reinterpret_cast<unsigned>(&SceneCarSlots()[0].car);
    const auto* entry = reinterpret_cast<const unsigned char*>(firstCar);
    // The end is counted, not compared against 0x0090dca4: written as an
    // address comparison GCC rewrites the bound into 0x0090dca3 or 0x0090dc94,
    // neither of which the original names. Sixteen records is the same range.
    for (int remaining = 0x10; remaining != 0; --remaining) {
        __asm__("" : "+r"(entry));
        if (*reinterpret_cast<const int*>(entry + 0x8) >= 0 &&
            *reinterpret_cast<const unsigned*>(entry) == key) {
            *reinterpret_cast<unsigned*>(const_cast<unsigned char*>(entry) +
                                         0x4) = 0;
            return;
        }
        entry += 0x10;
    }
}

// The second stack slot is read by nobody; the original still takes it off the
// stack, so it stays in the signature to keep the `ret` operand at eight.
// Note which object the back-pointer lands in: it is the argument's, not ours.
void NFS_THISCALL Attach_4477d0(void* self, void* target, unsigned /*unused*/) {
    At<void*>(self, 0x10) = target;
    At<void*>(target, 0x14) = static_cast<unsigned char*>(target) + 0x40;
}

// `movzx`: the byte widens without sign.
void NFS_THISCALL StoreByte_447810(void* self, unsigned char value) {
    At<unsigned>(self, 0x10) = value;
}

// A ticket counter that runs 1..0xffff and starts again at one, never at zero.
// The bumped value is stored before the bound is tested, so the out-of-range
// 0x10000 is briefly visible in the global.
unsigned NextCounter_447830() {
    int value = *reinterpret_cast<const int*>(NFS_AT_INT(data_0090DA7C)) + 1;
    *reinterpret_cast<int*>(NFS_AT_INT(data_0090DA7C)) = value;
    if (value >= 0x10000) {
        value = 1;
        *reinterpret_cast<int*>(NFS_AT_INT(data_0090DA7C)) = value;
    }
    return static_cast<unsigned>(value);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00445ba0, nfs::anim::SetFlagThenStore<0x80, 0x6c>);
NFS_DIAGNOSTIC_CODE(0x00445ba0, nfs::anim::SetFlagThenStore<0x80, 0x6c>);
NFS_BIND_CODE(0x004469e0, nfs::anim::SetFlagThenStore<0x80, 0x68>);
NFS_DIAGNOSTIC_CODE(0x004469e0, nfs::anim::SetFlagThenStore<0x80, 0x68>);
NFS_BIND_CODE(0x00446a00, nfs::anim::SetFlagThenStore<0x100, 0x6c>);
NFS_DIAGNOSTIC_CODE(0x00446a00, nfs::anim::SetFlagThenStore<0x100, 0x6c>);

NFS_BIND_CODE(0x00446150, nfs::anim::Construct_446150);
NFS_DIAGNOSTIC_CODE(0x00446150, nfs::anim::Construct_446150);
NFS_BIND_CODE(0x00446170, nfs::anim::ElementAt_446170);
NFS_DIAGNOSTIC_CODE(0x00446170, nfs::anim::ElementAt_446170);
NFS_BIND_CODE(0x004461a0, nfs::anim::LoadPair_4461a0);
NFS_DIAGNOSTIC_CODE(0x004461a0, nfs::anim::LoadPair_4461a0);

NFS_BIND_CODE(0x00446370, nfs::anim::Relay_446370);
NFS_DIAGNOSTIC_CODE(0x00446370, nfs::anim::Relay_446370);
NFS_BIND_CODE(0x004498a0, nfs::anim::Relay_446370);
NFS_DIAGNOSTIC_CODE(0x004498a0, nfs::anim::Relay_446370);
NFS_BIND_CODE(0x00446550, nfs::anim::RunIfClear_446550);
NFS_DIAGNOSTIC_CODE(0x00446550, nfs::anim::RunIfClear_446550);
NFS_BIND_CODE(0x004466a0, nfs::anim::SetFlag_4466a0);
NFS_DIAGNOSTIC_CODE(0x004466a0, nfs::anim::SetFlag_4466a0);

// The second is a twin of the first.
NFS_BIND_CODE(0x004466b0, nfs::anim::FieldEqualsOne_4466b0);
NFS_DIAGNOSTIC_CODE(0x004466b0, nfs::anim::FieldEqualsOne_4466b0);
NFS_BIND_CODE(0x00446d50, nfs::anim::FieldEqualsOne_4466b0);
NFS_DIAGNOSTIC_CODE(0x00446d50, nfs::anim::FieldEqualsOne_4466b0);

NFS_BIND_CODE(0x004466f0, nfs::anim::StoreScaled_4466f0);
NFS_DIAGNOSTIC_CODE(0x004466f0, nfs::anim::StoreScaled_4466f0);
NFS_BIND_CODE(0x00446720, nfs::anim::LoadScaled_446720);
NFS_DIAGNOSTIC_CODE(0x00446720, nfs::anim::LoadScaled_446720);
NFS_BIND_CODE(0x00446750, nfs::anim::ScaledDifference<0x64, 0x60>);
NFS_DIAGNOSTIC_CODE(0x00446750, nfs::anim::ScaledDifference<0x64, 0x60>);
NFS_BIND_CODE(0x00446d70, nfs::anim::ScaledDifference<0x60, 0x5c>);
NFS_DIAGNOSTIC_CODE(0x00446d70, nfs::anim::ScaledDifference<0x60, 0x5c>);
NFS_BIND_CODE(0x00446930, nfs::anim::Element_446930);
NFS_DIAGNOSTIC_CODE(0x00446930, nfs::anim::Element_446930);
NFS_BIND_CODE(0x004469d0, nfs::anim::Get_4469d0);
NFS_DIAGNOSTIC_CODE(0x004469d0, nfs::anim::Get_4469d0);
NFS_BIND_CODE(0x00446af0, nfs::anim::Clear_446af0);
NFS_DIAGNOSTIC_CODE(0x00446af0, nfs::anim::Clear_446af0);
NFS_BIND_CODE(0x00446b00, nfs::anim::TestBit_446b00);
NFS_DIAGNOSTIC_CODE(0x00446b00, nfs::anim::TestBit_446b00);
NFS_BIND_CODE(0x00446cf0, nfs::anim::HashByKind_446cf0);
NFS_DIAGNOSTIC_CODE(0x00446cf0, nfs::anim::HashByKind_446cf0);
NFS_BIND_CODE(0x00446dc0, nfs::anim::CompareByByte29_446dc0);
NFS_DIAGNOSTIC_CODE(0x00446dc0, nfs::anim::CompareByByte29_446dc0);
NFS_BIND_CODE(0x00447240, nfs::anim::Reset_447240);
NFS_DIAGNOSTIC_CODE(0x00447240, nfs::anim::Reset_447240);
NFS_BIND_CODE(0x00447260, nfs::anim::AdvanceAligned_447260);
NFS_DIAGNOSTIC_CODE(0x00447260, nfs::anim::AdvanceAligned_447260);
NFS_BIND_CODE(0x00447390, nfs::anim::StoreSlot_447390);
NFS_DIAGNOSTIC_CODE(0x00447390, nfs::anim::StoreSlot_447390);
NFS_BIND_CODE(0x00447770, nfs::anim::ClearMatching_447770);
NFS_DIAGNOSTIC_CODE(0x00447770, nfs::anim::ClearMatching_447770);
NFS_BIND_CODE(0x004477d0, nfs::anim::Attach_4477d0);
NFS_DIAGNOSTIC_CODE(0x004477d0, nfs::anim::Attach_4477d0);
NFS_BIND_CODE(0x00447810, nfs::anim::StoreByte_447810);
NFS_DIAGNOSTIC_CODE(0x00447810, nfs::anim::StoreByte_447810);
NFS_BIND_CODE(0x00447830, nfs::anim::NextCounter_447830);
NFS_DIAGNOSTIC_CODE(0x00447830, nfs::anim::NextCounter_447830);

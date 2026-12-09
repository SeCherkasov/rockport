#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/sound_collisionevent.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl



// 0x004C3E80, 567 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov ebx,ecx`
// at 0x004C3E89) and one stack word, the CollectionHandle read at 0x004C3E85
// from [esp+0x20], which is [esp_entry+4] after `sub esp,0x14` and two pushes.
// One caller: 0x004C7650, a constructor -- it writes a vtable at 0x004C767B.
//
// What the body does is pick one entry out of four groups of array attributes
// and publish two words about it.
//
// The four groups are counted first, at 0x004C3E9A, 0x004C3EA5, 0x004C3EB0 and
// 0x004C3EBB. Every one of those is nfs::attrib::ValueCount<key> -- thiscall,
// nothing on the stack, bare `ret` -- and the four keys are 0xC15856DF,
// 0xDADB5580, 0xC9218F8C and 0xEFBCA3C9, read off the pushes inside those
// bodies at 0x004AAC39, 0x004AACB9, 0x004AAD39 and 0x004AADB9. The counts land
// in five consecutive words of the frame, the fifth zeroed at 0x004C3EC6, and
// the walk at 0x004C3ED0 stops at the first zero. So what it counts is how
// many groups are present without a gap; the zero terminator is what keeps the
// walk from running off five words of frame. None of the four attribute names
// is in data/attrib_names.txt, so the keys stay as numbers here.
//
// The fraction at self+0x40 picks among them. It is clamped at 0x004C3EEA and
// 0x004C3F01, and both halves of that clamp are read off the status word
// rather than guessed:
//
//   0x004C3EF2 `test ah,0x5` + `jp` -- of the four outcomes only "less" leaves
//   a single bit of the C0/C2 pair set, so only "less" has odd parity and only
//   "less" falls through. Greater, equal and unordered all jump to 0x004C3F41
//   and take 1.0 from 0x0089096C. That is `!(fraction < 1.0f)` taking the
//   ceiling, which is what C++ does with a NaN too.
//
//   0x004C3F07 `test ah,0x41` + `jne` on `0.0 fcomp fraction`: the fall-through
//   is the one case where neither C3 nor C0 is set, that is `0.0 > fraction`,
//   and there the value is replaced by the 0.0 at 0x00890968. Everything else
//   -- less, equal, unordered -- keeps the value.
//
// With no group present at all the body drops the clamped value off the
// register stack at 0x004C40AE and returns having written only self+0x100.
// That guard is at 0x004C3F16 and it is part of the body.
//
// The index is `(present - 1) * clamped + 0.5` truncated, at 0x004C3F24 through
// 0x004C3F30, and then pinned into [0, present-1] at 0x004C3F3B and 0x004C3F4B.
// The whole expression stays on the register stack -- there is no `fst` in the
// middle of it -- so it is written wide here. 0x007C4B80 is the CRT's _ftol and
// its truncation toward zero is what the cast performs; it is spelled as a cast
// rather than a call because _ftol takes its argument on the x87 stack and a
// call through it would have to narrow the argument to pass it.
//
// The member of the group is picked by a counter global, not by a generator:
// 0x00913C3C is stepped at 0x004C3F60 and the remainder of the signed division
// by the group's count at 0x004C3F67 is the element index.
//
// The two published words:
//   self+0xD0  a signed halfword of the eight-byte attribute 0xFCC8E754, at
//              offset 2*group -- 0x004C3FB3, 0x004C407C, 0x004C4038 and
//              0x004C3FF1 read offsets 0, 2, 4 and 6 for groups 0, 1, 2 and 3.
//   self+0xD8  the word at +8 of a list node, the node found by walking
//              0x00913C3C's pick many links from the head at
//              *(*0x00911FA8 + 0x88) + 4 -- 0x004C4086 through 0x004C409E.
//
// The dec-chain at 0x004C3F69 has its fall-through on "group 0 or anything
// else"; group can only be 0..3 here, so the default and group 0 agree, and
// the switch below is written the way the chain is.
//
// The MSVC exception frame the caller carries is not in this body at all --
// 0x004C3E80 opens with a plain `sub esp,0x14`.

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

// 0x004AAC20, 0x004AACA0, 0x004AAD20, 0x004AADA0 -- nfs::attrib::ValueCount
// with the four keys. Thiscall, nothing on the stack, bare `ret`. All four are
// ours since bind.cpp, hence CodeAt.
using ValueCountFn = int NFS_THISCALL(CollectionHandle* handle);

// 0x0045D380 -- walk a circular list. `this` is the head, the one stack word is
// how many links to follow, `ret 0x4`, and the walk stops early if it comes
// back round to the head. Ours since stl/ringnodeat.cpp, hence CodeAt.
using ListAdvanceFn = void* NFS_THISCALL(void* head, unsigned steps);

const unsigned kCountBodies[4] = {CodeAddress(0x004aac20u),
    CodeAddress(0x004aaca0u), CodeAddress(0x004aad20u),
                                      CodeAddress(0x004aada0u)};
constexpr unsigned kGroupKeys[4] = {0xc15856dfu, 0xdadb5580u, 0xc9218f8cu,
                                    0xefbca3c9u};

// The eight-byte record the published halfword comes out of.
constexpr unsigned kHalfwordsKey = 0xfcc8e754u;

// The stepped counter the element index is taken from.
constexpr auto kTicketCounter = NFS_DATA_LOCATION(bss_00913C3C);

// The pair the original writes out at every one of its value reads: ask the
// handle, and fall back on a zeroed block of the given width.
const void* ValueOrDefault(CollectionHandle* handle, unsigned key, int index,
                           unsigned width) {
    if (void* const value = GetValuePtr(handle, key, index)) {
        return value;
    }
    return DefaultValuePtr(width);
}

}  // namespace

int Sound_CollisionEvent::CountImpactGroups(
    CollectionHandle* handle, int (&counts)[5]) {
    for (unsigned group = 0; group < 4u; ++group) {
        counts[group] =
            ::nfs::CodeAt<ValueCountFn>(kCountBodies[group])(handle);
    }
    counts[4] = 0;

    int present = 0;
    for (unsigned slot = 0; slot < 5u; ++slot) {
        if (counts[slot] == 0) {
            break;
        }
        ++present;
    }

    return present;
}

void Sound_CollisionEvent::PublishImpactSelection(
    Sound_CollisionEvent* collisionevent, CollectionHandle* handle, int group,
    int index) {
    unsigned key = kGroupKeys[0];
    unsigned halfword_at = 0;
    switch (group) {
        case 1:
            key = kGroupKeys[1];
            halfword_at = 2;
            break;
        case 2:
            key = kGroupKeys[2];
            halfword_at = 4;
            break;
        case 3:
            key = kGroupKeys[3];
            halfword_at = 6;
            break;
        default:
            break;
    }

    const unsigned picked =
        *static_cast<const unsigned*>(ValueOrDefault(handle, key, index, 4));

    const void* const record =
        ValueOrDefault(handle, kHalfwordsKey, 0, 8);
    collisionevent->field_d0 = *reinterpret_cast<const short*>(
        static_cast<const unsigned char*>(record) + halfword_at);

    void* const owner = NFS_OBJ(bss_00911FA8, .field_00);
    void* const list = At<void*>(owner, 0x88);
    void* const node = ::nfs::Named<ListAdvanceFn>(&::nfs::stl::RingNodeAt_45d380)(
        static_cast<unsigned char*>(list) + 4, picked);
    collisionevent->field_d8 = At<unsigned>(node, 0x8);
}

void NFS_THISCALL Sound_CollisionEvent::InitializeImpact(
    Sound_CollisionEvent* event, CollectionHandle* handle) {
    auto* const collisionevent = event;
    collisionevent->field_100 = HandleGetCollectionKey(handle);

    // Five words, the fifth a terminator, exactly as the frame holds them.
    int counts[5];
    int present = CountImpactGroups(handle, counts);

    const float fraction = collisionevent->field_40;
    float clamped;
    if (fraction < 1.0f) {
        clamped = (0.0f > fraction) ? 0.0f : fraction;
    } else {
        clamped = 1.0f;
    }

    if (present == 0) {
        return;
    }

    const int top = present - 1;
    const int scaled = static_cast<int>(static_cast<long double>(top) *
                                            static_cast<long double>(clamped) +
                                        0.5L);

    int group = scaled;
    if (group < 0) {
        group = 0;
    } else if (group > top) {
        group = top;
    }

    const int count = counts[group];
    if (count == 0) {
        return;
    }

    const int ticket = ++Global<int>(NFS_LOCATION_ADDRESS(kTicketCounter));
    const int index = ticket % count;

    PublishImpactSelection(event, handle, group, index);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004c3e80, nfs::attrib::Sound_CollisionEvent::InitializeImpact);
NFS_DIAGNOSTIC_CODE(0x004c3e80, nfs::attrib::Sound_CollisionEvent::InitializeImpact);

#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/sim/world.h"
#include "game/memory/pools/slotpool.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/race/objects/gameplay_object.h"
#include "game/race/database/race_database.h"
#include "game/sim/clock.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/x87.h"
#include "game/race/legacy/gmanager.h"
#include "game/race/racers/gracerinfo.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/pools/objpool.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
int NFS_THISCALL PushMessages_5ec160(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::race {
unsigned char CanPlaySMS_5ec040();
void NFS_THISCALL Advance_5d8b00(void* self);
void NFS_THISCALL AgeListEntries_5d9050(void* self);
void NFS_THISCALL Clear_5d8e80(void* self);
void NFS_THISCALL Drop_5dd8e0(void* self, void* instance);
void NFS_THISCALL Retreat_5d8b60(void* self);
}  // namespace nfs::race
namespace nfs::render {
}  // namespace nfs::render
namespace nfs::str {
char* CopyBounded(char* dst, const char* src, int size);
}  // namespace nfs::str
namespace nfs::sweep09 {
}  // namespace nfs::sweep09
namespace nfs::sweep27 {
void NFS_THISCALL UnlinkNode_5dac10(void* self);
}  // namespace nfs::sweep27



namespace nfs::race {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline float AsFloat(unsigned word) {
    return __builtin_bit_cast(float, word);
}

// A float word carried through the register stack, as `fld DWORD; fstp
// DWORD` does it: a signalling NaN comes out quiet.
inline unsigned ThroughX87(const float* source) {
    unsigned word;
    __asm__("flds %1\n\tfstps %0" : "=m"(word) : "m"(*source));
    return word;
}

}  // namespace

// 0x005D8F20, 107 bytes. Destructor body: the vtable 0x008A36EC goes back,
// the entries are dropped (0x5D8E80), and the list whose sentinel sits at
// +0x28 is emptied, each node unlinked and handed back (0x466440). The EH
// frame only unwinds. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_5d8f20(void* self) {
    using DropFn = void NFS_THISCALL(void* self);
    using FreeFn = void(void* node);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A36E0, 0xc);
    ::nfs::Named<DropFn>(&::nfs::race::Clear_5d8e80)(self);
    unsigned char* const sentinel = static_cast<unsigned char*>(self) + 0x28;
    unsigned char* node = At<unsigned char*>(sentinel, 0x0);
    while (node != sentinel) {
        unsigned char* const next = At<unsigned char*>(node, 0x0);
        unsigned char* const prev = At<unsigned char*>(node, 0x4);
        At<unsigned char*>(prev, 0x0) = next;
        At<unsigned char*>(next, 0x4) = prev;
        ::nfs::memory::PooledListNodes::Release(node);
        node = At<unsigned char*>(sentinel, 0x0);
    }
}

// 0x005D91C0, 276 bytes. One step of a two-state fade: the list is aged
// (0x5D9050); with the states +0x18 and +0x1C equal the level +0x24 is
// handed on as it stands (0x5D8D00). Otherwise the goal is 0.0 or 1.0
// (0x00890968 / 0x0089096C) by the direction of travel -- reversed for the
// states 2 and 3 -- and when the goal lies more than 0x008A3624 from the
// level +0x20 it is walked to at once. Else the state advances (0x5D8B00
// when +0x1C > +0x18, 0x5D8B60 otherwise) and the new goal, or +0x24
// through the register stack when the states now agree, is walked to.
// Signed compares. The level pair is ordered by `test ah,0x5` / `jp`
// (0x5D9219): swapped only when goal < level. The gap test is
// `test ah,0x41` / `je` (0x5D923E): strictly greater. Thiscall, one unused
// stack word, `ret 0x4`.
void NFS_THISCALL Step_5d91c0(void* self, unsigned) {
    using AgeFn = void NFS_THISCALL(void* self);
    using WalkFn = void NFS_THISCALL(void* self, unsigned target);
    using AdvanceFn = void NFS_THISCALL(void* self);
    ::nfs::Named<AgeFn>(&::nfs::race::AgeListEntries_5d9050)(self);
    const int from = At<int>(self, 0x18);
    const int to = At<int>(self, 0x1c);
    if (from == to) {
        ::nfs::CodeAt<WalkFn>(0x005d8d00u)(self, At<unsigned>(self, 0x24));
        return;
    }
    const bool low = (from == 3 || from == 2) ? to <= from : to > from;
    const unsigned goal =
        Global<unsigned>(low ? NFS_AT(sharedFloatZero) : NFS_AT(sharedUnitAndBaseInterface));
    const float target = AsFloat(goal);
    const float level = At<float>(self, 0x20);
    float high = target;
    float bottom = level;
    if (target < level) {
        high = level;
        bottom = target;
    }
    if (static_cast<long double>(high) - bottom >
        NFS_OBJ(sharedRaceAndMathFloat0p01)) {
        ::nfs::CodeAt<WalkFn>(0x005d8d00u)(self, goal);
        return;
    }
    if (to > from) {
        ::nfs::Named<AdvanceFn>(&::nfs::race::Advance_5d8b00)(self);
    } else {
        ::nfs::Named<AdvanceFn>(&::nfs::race::Retreat_5d8b60)(self);
    }
    const int now = At<int>(self, 0x18);
    const int next = At<int>(self, 0x1c);
    if (now == next) {
        ::nfs::CodeAt<WalkFn>(0x005d8d00u)(self, ThroughX87(&At<float>(self, 0x24)));
        return;
    }
    const bool zero = (now == 3 || now == 2) ? next <= now : next > now;
    ::nfs::CodeAt<WalkFn>(0x005d8d00u)(
        self, Global<unsigned>(zero ? NFS_AT(sharedFloatZero) : NFS_AT(sharedUnitAndBaseInterface)));
}

// 0x005DC320, 121 bytes. Rank of a column: the value of (`row`, `column`,
// `extra`) from 0x5DC280, rounded to float (fstp at 0x5DC33D), against the
// value of every other column of the +0x1958 count; a column counts when
// its wide value is below ours (`test ah,0x5` / `jp` at 0x5DC370) and
// strictly above 0.0 (`test ah,0x41` / `jne` at 0x5DC37D). Answers the count
// plus one. Thiscall, three stack words, `ret 0xc`.
int NFS_THISCALL Rank_5dc320(void* self, int row, int column, int extra) {
    using ValueFn = long double NFS_THISCALL(void* self, int row, int column,
                                             int extra);
    volatile float mine = static_cast<float>(
        ::nfs::CodeAt<ValueFn>(0x005dc280u)(self, row, column, extra));
    const int count = At<int>(self, 0x1958);
    int above = 0;
    for (int other = 0; other < count; ++other) {
        if (other == column) {
            continue;
        }
        const long double value =
            ::nfs::CodeAt<ValueFn>(0x005dc280u)(self, row, other, extra);
        if (value < mine && value > NFS_OBJ(sharedFloatZero)) {
            ++above;
        }
    }
    return above + 1;
}

// 0x005E5640, 117 bytes. Reads the word attribute 0xDDF411F5 (index 0,
// DefaultDataArea(4) when missing) through a local handle bound to the key
// at +0x4 (0x5E2580) and released after (0x45A430). The EH frame only
// unwinds the handle. Thiscall, no stack words, bare `ret`.
unsigned NFS_THISCALL ReadWord_5e5640(void* self) {
    using ReleaseFn = void NFS_THISCALL(void* handle);
    ::nfs::attrib::CollectionHandle handle;
    ::nfs::attrib::CollectionHandle::BindGameplay(&handle, At<unsigned>(self, 0x4));
    const unsigned* value =
        static_cast<const unsigned*>(::nfs::attrib::GetValuePtr(&handle, 0xddf411f5u, 0u));
    if (value == nullptr) {
        value = static_cast<const unsigned*>(::nfs::attrib::DefaultValuePtr(4));
    }
    const unsigned answer = *value;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&handle));
    return answer;
}

// 0x005E5810, 117 bytes. A byte-for-byte twin of 0x005E5640 (EH state
// table 0x875298 instead of 0x875238): the word attribute 0xDDF411F5 of a
// local handle bound to the key at +0x4. Thiscall, no stack words, bare
// `ret`.
unsigned NFS_THISCALL ReadWord_5e5810(void* self) {
    using ReleaseFn = void NFS_THISCALL(void* handle);
    ::nfs::attrib::CollectionHandle handle;
    ::nfs::attrib::CollectionHandle::BindGameplay(&handle, At<unsigned>(self, 0x4));
    const unsigned* value =
        static_cast<const unsigned*>(::nfs::attrib::GetValuePtr(&handle, 0xddf411f5u, 0u));
    if (value == nullptr) {
        value = static_cast<const unsigned*>(::nfs::attrib::DefaultValuePtr(4));
    }
    const unsigned answer = *value;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&handle));
    return answer;
}



// 0x005EDFE0, 169 bytes. Delivers queued text messages: with messages
// waiting (+0x2AC) and SMS allowed (0x5EC040), the first one pushed to the
// inbox (0x5EC160) is shown by an event (0x627400, 0xC bytes, 0x631420)
// unless none qualified, and the first player's slot +0x20 object is told
// through its interface 0x5659C0, slot +0x1C (list 0x92D87C, count
// 0x92D884). The EH frame only guards the event. Thiscall, bare `ret`.



}  // namespace nfs::race

NFS_BIND_CODE(0x005d8f20, nfs::race::Destroy_5d8f20);
NFS_DIAGNOSTIC_CODE(0x005d8f20, nfs::race::Destroy_5d8f20);
NFS_BIND_CODE(0x005d91c0, nfs::race::Step_5d91c0);
NFS_DIAGNOSTIC_CODE(0x005d91c0, nfs::race::Step_5d91c0);
NFS_BIND_CODE(0x005dc320, nfs::race::Rank_5dc320);
NFS_DIAGNOSTIC_CODE(0x005dc320, nfs::race::Rank_5dc320);
NFS_BIND_CODE(0x005e5640, nfs::race::ReadWord_5e5640);
NFS_DIAGNOSTIC_CODE(0x005e5640, nfs::race::ReadWord_5e5640);
NFS_BIND_CODE(0x005e5810, nfs::race::ReadWord_5e5810);
NFS_DIAGNOSTIC_CODE(0x005e5810, nfs::race::ReadWord_5e5810);

NFS_BIND_CODE(0x005d9030,
    nfs::memory::DeleteOwnedStorage<0x005d9030, &nfs::race::Destroy_5d8f20>);
NFS_DIAGNOSTIC_CODE(0x005d9030,
    nfs::memory::DeleteOwnedStorage<0x005d9030, &nfs::race::Destroy_5d8f20>);

#include "game/attrib/instances/default_value.h"
#include "game/message/events/arena_storage.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/message/events/event_scratch.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"
#include "game/lua/state/value_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7b50.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);;
using InverseLerp_401ae0Fn = float(float value, float low, float high);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep23 {
}  // namespace nfs::sweep23


// Advance, Assign, Bind, Construct and others, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// 0x00452380, Attrib_HandleInit: thiscall, three stack words, `ret 0xc`.

}  // namespace

// 0x00633910, 45 bytes. Attrib handle constructor: HandleInit (0x00452380)
// with the three words, and a null +0x8 falls back to the default value
// 0x009205E0. Answers `this`. Thiscall, three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_633910(void* self, unsigned first,
                                    unsigned second, unsigned third) {
    ::nfs::attrib::HandleInit(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(self),
        reinterpret_cast<::nfs::attrib::Collection*>(first), second, reinterpret_cast<void*>(third));
    if (At<unsigned>(self, 0x8) == 0u) {
        At<unsigned>(self, 0x8) = NFS_AT(defaultAttributeValueStorage);
    }
    return self;
}

}  // namespace nfs::init

namespace nfs::init {


}  // namespace nfs::init

namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::init

namespace nfs::init {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::init

namespace nfs::init {
namespace {
// The arena cursor is advanced whatever it held and only then is the old
// value tested, as every MakeEvent callback of zMain does.
unsigned Reserve_6233d0(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return cursor;
}

}  // namespace

// 0x00639460, 98 bytes. With no values on the Lua stack (0x00605A50) a
// 0x10 record is taken from the arena and built by 0x00639350 (thiscall,
// `ret 0x4`) with the handle at 0x0091F1B8. Cdecl, one stack word, bare
// `ret`; answers 0. The EH frame only unwinds.
int Bind_639460(void* state) {
    using MakeFn = void NFS_THISCALL(void* self, unsigned handle);
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 0) {
        return 0;
    }
    const unsigned address = Reserve_6233d0(0x10u);
    if (address != 0u) {
        ::nfs::CodeAt<MakeFn>(0x00639350u)(reinterpret_cast<void*>(address),
                                           EventScratch::Word(EventScratch::Slot::SourceKey));
    }
    return 0;
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00640040, 38 bytes. for_each over a tree range bumping the counter
// behind the third argument once per node, the iterator being the first
// argument's slot stepped by 0x00629990; same body as 0x00643880. Cdecl,
// three words, bare `ret`.
void CountNodes_640040(void* first, void* last, unsigned* counter) {
    void* iterator = first;
    while (iterator != last) {
        ++*counter;
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&iterator)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    }
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00642420, 38 bytes. Deleting destructor over the bump arena: the body
// (0x0063BA70, thiscall, bare `ret`) runs, and with bit 0 of `flags` the
// object's size at +0x4 is added to the counter at 0x00920394. Thiscall,
// `ret 0x4`; answers `this`.
using Body642420Fn = void NFS_THISCALL(void* self);

void* NFS_THISCALL Delete_642420(void* self, unsigned flags) {
    CodeAt<Body642420Fn>(0x0063ba70u)(self);
    if ((flags & 1u) != 0u) {
        Global<unsigned>(::nfs::message::EventArenaRetirementAddress()) += At<unsigned>(self, 0x4);
    }
    return self;
}

}  // namespace nfs::init


namespace nfs::init {
// 0x006439A0, 71 bytes. Finds `key` in the sorted key array at +8 of
// length +0 and
// answers the slot this + 4 * (count + 2 * index + 2) of the matching
// entry, or 0 when the key is absent. Thiscall, `ret 0x4`.
void* NFS_THISCALL FindSlot_6439a0(void* self, unsigned key) {
    const unsigned count = At<unsigned>(self, 0x0);
    unsigned* const keys = &At<unsigned>(self, 0x8);
    unsigned* const end = stl::UnsignedWordEnd(keys, count);
    unsigned* const found = stl::UnsignedWordLowerBound(keys, end, key);
    if (found >= end || *found != key) {
        return nullptr;
    }
    const unsigned index = static_cast<unsigned>(found - keys);
    return static_cast<unsigned char*>(self) +
           (count + index * 2u + 2u) * 4u;
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
// 0x0063FF80, lower_bound over floats; cdecl, the original pushes four
// words (the fourth, a zero predicate, at 0x00643A3C).
using Lower643a30Fn = float* (float* first, float* last, const float* key,
                              unsigned predicate);

}  // namespace

// 0x00643A30, 54 bytes. lower_bound (0x0063FF80) for the float key over
// the sorted float run that starts at +0x10 + 4 * [+0x4] and holds [+0x8]
// entries; answers its index, or -1 when it falls at the end. No equality
// test. Thiscall, one stack word, `ret 0x4`.
int NFS_THISCALL Lower_643a30(void* self, float key) {
    float* const first = &At<float>(self, 0x10 + 4u * At<unsigned>(self, 0x4));
    float* const last = first + At<int>(self, 0x8);
    float* const found =
        ::nfs::CodeAt<Lower643a30Fn>(0x0063ff80u)(first, last, &key, 0u);
    if (found >= last) {
        return -1;
    }
    return static_cast<int>(found - first);
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00644240, 49 bytes. Looks `key` up in the tree at 0x00920418 (Find,
// 0x00643600, thiscall, `ret 0x8`, the key read through the argument's own
// slot) and answers the node's +0x10, or 0 at the header 0x0092041C holds.
// Cdecl, `ret`.
using Find644240Fn = void** NFS_THISCALL(void* self, void** result,
                                         const unsigned* key);

unsigned Lookup_644240(unsigned key) {
    void* node;
    CodeAt<Find644240Fn>(0x00643600u)(reinterpret_cast<void*>(NFS_AT(bss_00920418)),
                                      &node, &key);
    if (node == Global<void*>(NFS_AT(bss_00920418, __builtin_offsetof(::nfs::copy::Bss_00920418, field_04)))) {
        return 0;
    }
    return At<unsigned>(node, 0x10);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x006440B0: thiscall, one stack word (a three-word message), `ret 0x4`.
using Accept6448b0Fn = unsigned char NFS_THISCALL(void* self,
                                                  const unsigned* message);

}  // namespace

// 0x006448B0, 46 bytes. When the word at +0x268 is not negative, hands
// 0x006440B0 the message {0x89, [+0x268], 0}. Thiscall, bare `ret`.
void NFS_THISCALL Post_6448b0(void* self) {
    const int index = At<int>(self, 0x268);
    if (index < 0) {
        return;
    }
    unsigned message[3];
    message[0] = 0x89u;
    message[1] = static_cast<unsigned>(index);
    message[2] = 0u;
    ::nfs::CodeAt<Accept6448b0Fn>(0x006440b0u)(self, message);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00633910, nfs::init::Construct_633910);
NFS_DIAGNOSTIC_CODE(0x00633910, nfs::init::Construct_633910);
NFS_BIND_CODE(0x00639460, nfs::init::Bind_639460);
NFS_DIAGNOSTIC_CODE(0x00639460, nfs::init::Bind_639460);
NFS_BIND_CODE(0x00640040, nfs::init::CountNodes_640040);
NFS_DIAGNOSTIC_CODE(0x00640040, nfs::init::CountNodes_640040);
NFS_BIND_CODE(0x00642420, nfs::init::Delete_642420);
NFS_DIAGNOSTIC_CODE(0x00642420, nfs::init::Delete_642420);
NFS_BIND_CODE(0x006439a0, nfs::init::FindSlot_6439a0);
NFS_DIAGNOSTIC_CODE(0x006439a0, nfs::init::FindSlot_6439a0);
NFS_BIND_CODE(0x00643a30, nfs::init::Lower_643a30);
NFS_DIAGNOSTIC_CODE(0x00643a30, nfs::init::Lower_643a30);
NFS_BIND_CODE(0x00644240, nfs::init::Lookup_644240);
NFS_DIAGNOSTIC_CODE(0x00644240, nfs::init::Lookup_644240);
NFS_BIND_CODE(0x006448b0, nfs::init::Post_6448b0);
NFS_DIAGNOSTIC_CODE(0x006448b0, nfs::init::Post_6448b0);

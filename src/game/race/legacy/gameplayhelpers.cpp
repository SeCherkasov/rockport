#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/world/roads/road_network_publication.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/lua/state/value_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/race/legacy/class_008a36e0.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Bodies of zGameplay.obj that have no file of their own yet.

namespace nfs::race {
// 0x005D86B0, 62 bytes. Builds a 16-byte key on the stack from a name --
// the 64-bit hash (0x004522F0, cdecl, edx:eax) at +0x0, the 32-bit hash
// (0x004519D0, cdecl) at +0x8, the name itself at +0xC -- and looks it up
// with 0x005D84E0 (thiscall, `ret 0x4`), whose answer it returns.
// Thiscall, `ret 0x4`.
using Find5d86b0Hash64Fn = unsigned long long(const char* name);
using Find5d86b0Hash32Fn = unsigned(const char* name);
using Find5d86b0LookupFn = void* NFS_THISCALL(void* self, void* key);

void* NFS_THISCALL Find_5d86b0(void* self, const char* name) {
    unsigned key[4];
    const unsigned long long wide =
        ::nfs::Named<Find5d86b0Hash64Fn>(&::nfs::hash::Hash64String)(name);
    key[0] = static_cast<unsigned>(wide);
    key[1] = static_cast<unsigned>(wide >> 32);
    key[2] = ::nfs::Named<Find5d86b0Hash32Fn>(&::nfs::HashString)(name);
    key[3] = reinterpret_cast<unsigned>(name);
    return ::nfs::CodeAt<Find5d86b0LookupFn>(0x005d84e0u)(self, key);
}

}  // namespace nfs::race

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
// Slot +0x0 of the object at +0x4: the deleting destructor, thiscall, one
// stack word.
using Delete5d89f0Fn = void NFS_THISCALL(void* self, unsigned flags);

}  // namespace

// 0x005D89F0, 20 bytes. Destructor body: restores the vtable 0x008A36E0
// and deletes (slot +0x0 with 1) the object at +0x4 when there is one.
// Thiscall, bare `ret`.
void NFS_THISCALL Destroy_5d89f0(void* self) {
    auto* const obj = static_cast<::nfs::race::Class_008A36E0*>(self);
    obj->field_0 = NFS_AT(rdata_008A36E0);
    void* const object = At<void*>(self, 0x4);
    if (object != nullptr) {
        Slot<Delete5d89f0Fn>(object, 0x0)(object, 1u);
    }
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005D8A50, 18 bytes. Clears the five words from +0x4 to +0x14; the zero
// stays in eax. Thiscall, bare `ret`.
unsigned NFS_THISCALL Clear_5d8a50(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    return 0u;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005D8B00, 76 bytes. Steps the mode at +0x18 forward through the jump
// table at 0x005D8B4C: 0 -> 1, 1 -> 2, 2 -> 3; mode 3 returns at once
// (its entry is the `ret` at 0x005D8B48), anything above 3 is kept. Then
// +0x20 gets 0.0f (0x00890968) for modes 2 and 3, 1.0f (0x0089096C)
// otherwise. Thiscall, bare `ret`.
void NFS_THISCALL Advance_5d8b00(void* self) {
    switch (At<unsigned>(self, 0x18)) {
    case 0u:
        At<unsigned>(self, 0x18) = 1u;
        break;
    case 1u:
        At<unsigned>(self, 0x18) = 2u;
        break;
    case 2u:
        At<unsigned>(self, 0x18) = 3u;
        break;
    case 3u:
        return;
    default:
        break;
    }
    const unsigned mode = At<unsigned>(self, 0x18);
    if (mode == 3u || mode == 2u) {
        At<float>(self, 0x20) = NFS_OBJ(sharedFloatZero);
    } else {
        At<float>(self, 0x20) = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005D8B60, 76 bytes. The mirror of 0x005D8B00: the table at 0x005D8BAC
// steps 1 -> 0, 2 -> 1, 3 -> 2, and mode 0 returns at once (entry 0 is the
// `ret` at 0x005D8BA8). Then +0x20 gets 1.0f (0x0089096C) for modes 2 and
// 3, 0.0f (0x00890968) otherwise. Thiscall, bare `ret`.
void NFS_THISCALL Retreat_5d8b60(void* self) {
    switch (At<unsigned>(self, 0x18)) {
    case 0u:
        return;
    case 1u:
        At<unsigned>(self, 0x18) = 0u;
        break;
    case 2u:
        At<unsigned>(self, 0x18) = 1u;
        break;
    case 3u:
        At<unsigned>(self, 0x18) = 2u;
        break;
    default:
        break;
    }
    const unsigned mode = At<unsigned>(self, 0x18);
    if (mode == 3u || mode == 2u) {
        At<float>(self, 0x20) = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    } else {
        At<float>(self, 0x20) = NFS_OBJ(sharedFloatZero);
    }
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00652AD0: runtime heap allocation, cdecl (size), through 0x007C66D0.

// 0x005D8C40, 42 bytes. Allocates a 0x14-byte list node carrying `value`
// in its first word, the other four words cleared; null when the
// allocation fails. Stdcall, `ret 0x4`.
void* NFS_STDCALL MakeNode_5d8c40(unsigned value) {
    void* const node = ::nfs::memory::runtime::Allocate(0x14u);
    if (node == nullptr) {
        return nullptr;
    }
    At<unsigned>(node, 0x0u) = value;
    At<unsigned>(node, 0x4u) = 0;
    At<unsigned>(node, 0x8u) = 0;
    At<unsigned>(node, 0xcu) = 0;
    At<unsigned>(node, 0x10u) = 0;
    return node;
}

}  // namespace nfs::race

namespace nfs::race {
// Slot +0x0 of the owned object's table: the deleting destructor,
// thiscall, `ret 0x4` (flags).
// Two one-slot gameplay dispatches border the owning wrapper's table. No
// further fields are established for either entry.
struct RaceGameplaySubobjectDispatch { unsigned table; };

template<unsigned TableOffset>
__attribute__((naked, noipa))
RaceGameplaySubobjectDispatch* NFS_THISCALL DeleteRaceGameplaySubobject(
    RaceGameplaySubobjectDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A36E0, TableOffset),
                                   &memory::runtime::ReleaseUnspecified);
}

using Delete5d8c70Fn = void* NFS_THISCALL(void* object, unsigned flags);
// 0x00652B00: operator delete, cdecl (block).
using Free5d8c70Fn = void* (void* block);

// 0x005D8C70, 44 bytes. Scalar deleting destructor (slot 0 of 0x008A36E0):
// stores its table, deletes the object owned at +0x4 through that object's
// own slot 0 with flag 1, and frees itself through 0x00652B00 when bit 0 of
// `flags` is set. Answers self. Thiscall, `ret 0x4`.
void* NFS_THISCALL Delete_5d8c70(void* self, unsigned flags) {
    auto* const obj = static_cast<::nfs::race::Class_008A36E0*>(self);
    void* const owned = At<void*>(self, 0x4u);
    obj->field_0 = NFS_AT(rdata_008A36E0);
    if (owned != nullptr) {
        Slot<Delete5d8c70Fn>(owned, 0x0u)(owned, 1u);
    }
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005D8E30, 16 bytes. The first node of the list whose head is at +0x28
// of the object at +0x4, or 0 when the list is empty (the head points at
// itself). Thiscall, bare `ret`.
void* NFS_THISCALL First_5d8e30(void* self) {
    unsigned char* const owner = At<unsigned char*>(self, 0x4);
    void* const head = owner + 0x28;
    void* const first = At<void*>(head, 0x0);
    if (first == head) {
        return nullptr;
    }
    return first;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005D8E80, 90 bytes. Empties the ring list whose sentinel is at +0x28
// (+0x2C is the last node): each node's payload at +0x8, when set, is
// released (0x00652B00, cdecl), the node is unlinked from its neighbours
// (next at +0x0, prev at +0x4) and freed (0x00466440, cdecl). The next node
// is taken before the payload goes. Thiscall, bare `ret`.
using Clear5d8e80ReleaseFn = void* (void* block);

void NFS_THISCALL Clear_5d8e80(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const sentinel = at + 0x28;
    void* node = At<void*>(at, 0x28) == sentinel ? nullptr
                                                 : At<void*>(at, 0x28);
    while (node != nullptr) {
        void* const current = node;
        void* const payload = At<void*>(current, 0x8);
        node = current == At<void*>(at, 0x2c) ? nullptr
                                              : At<void*>(current, 0x0);
        if (payload != nullptr) {
            ::nfs::memory::runtime::Release(payload);
        }
        void* const next = At<void*>(current, 0x0);
        void* const prev = At<void*>(current, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        ::nfs::memory::PooledListNodes::Release(current);
    }
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005D8C40: makes a 0x14-byte list node, stdcall, `ret 0x4`.
using MakeNode5d8f90Fn = void* NFS_STDCALL(unsigned value);
// 0x005D8DE0: links a node at the tail of the list, thiscall, `ret 0x4`.
using Link5d8f90Fn = void* NFS_THISCALL(void* list, void* node);

// 0x005D8F90, 40 bytes. The sibling of 0x005D8FC0 on its own list: only
// while the list at +0x28 is empty (its head points to itself), makes a
// node for `value`, puts `extra` at +0x8 and links it at the tail.
// Thiscall, `ret 0x8`.
void NFS_THISCALL AddFirst_5d8f90(void* self, unsigned value,
                                  unsigned extra) {
    void* const list = static_cast<unsigned char*>(self) + 0x28;
    if (At<void*>(self, 0x28u) != list) {
        return;
    }
    void* const node =
        ::nfs::Named<MakeNode5d8f90Fn>(&::nfs::race::MakeNode_5d8c40)(value);
    At<unsigned>(node, 0x8u) = extra;
    ::nfs::CodeAt<Link5d8f90Fn>(0x005d8de0u)(list, node);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005D8C40 above, called by address: stdcall, `ret 0x4`.
using MakeNode5d8fc0Fn = void* NFS_STDCALL(unsigned value);
// 0x005D8DE0: links a node at the tail of the list, thiscall, `ret 0x4`.
using Link5d8fc0Fn = void* NFS_THISCALL(void* list, void* node);

// 0x005D8FC0, 43 bytes. Only while the list at +0x28 of the object stored
// at +0x4 is empty (its head points to itself): makes a node for `value`
// (0x005D8C40), puts `extra` at +0x8 and links it at the tail. Thiscall,
// `ret 0x8`.
void NFS_THISCALL AddFirst_5d8fc0(void* self, unsigned value,
                                  unsigned extra) {
    unsigned char* const owner = At<unsigned char*>(self, 0x4u);
    void* const list = owner + 0x28;
    if (At<void*>(owner, 0x28u) != list) {
        return;
    }
    void* const node =
        ::nfs::Named<MakeNode5d8fc0Fn>(&::nfs::race::MakeNode_5d8c40)(value);
    At<unsigned>(node, 0x8u) = extra;
    ::nfs::CodeAt<Link5d8fc0Fn>(0x005d8de0u)(list, node);
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.

}  // namespace

// 0x005D9860, 40 bytes. Copies the eight-byte attribute 0x9A4A020A[0] of
// the instance in ecx into `out` and answers true; false when missing.
// Thiscall, `ret 0x4`, al.
bool NFS_THISCALL GetPair_5d9860(void* self, unsigned* out) {
    const unsigned* const value = static_cast<const unsigned*>(
        ::nfs::attrib::GetValuePtr(self, 0x9a4a020au, 0u));
    if (value == nullptr) {
        return false;
    }
    out[0] = value[0];
    out[1] = value[1];
    return true;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.

// 0x005D9C50, 43 bytes. Copies the eight-byte attribute 0x56E1436D[index]
// of the instance in ecx into `out` and answers true; false when missing.
// Thiscall, `ret 0x8`, al.
bool NFS_THISCALL GetPair_5d9c50(void* self, unsigned* out, unsigned index) {
    const unsigned* const value = static_cast<const unsigned*>(
        ::nfs::attrib::GetValuePtr(self, 0x56e1436du,
                                                    static_cast<int>(index)));
    if (value == nullptr) {
        return false;
    }
    out[0] = value[0];
    out[1] = value[1];
    return true;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.

// 0x005DA350, 34 bytes. Copies the word attribute 0x39BF8002[0] of the
// instance in ecx (passed straight on) to `out` and answers 1, or answers
// 0 and leaves `out` alone when it is missing. Thiscall, `ret 0x4`, al.
bool NFS_THISCALL GetWord_5da350(void* self, unsigned* out) {
    const unsigned* const value = static_cast<const unsigned*>(
        ::nfs::attrib::GetValuePtr(self, 0x39bf8002u, 0u));
    if (value == nullptr) {
        return false;
    }
    *out = *value;
    return true;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DA9D0, 16 bytes. 1 when the short at +0x2 shares no bit with `mask`,
// else 0 (`neg`/`sbb`/`inc`, all of eax). Thiscall, one stack word,
// `ret 0x4`.
int NFS_THISCALL Lacks_5da9d0(void* self, unsigned mask) {
    return (At<unsigned short>(self, 0x2) & mask) == 0u ? 1 : 0;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DAB30, 16 bytes. Stores the word at +0x1C and clears the short at
// +0x1A. The second stack word is not read. Thiscall, two stack words,
// `ret 0x8`.
void NFS_THISCALL Set_5dab30(void* self, unsigned value,
                             unsigned /*unused*/) {
    At<unsigned>(self, 0x1c) = value;
    At<unsigned short>(self, 0x1a) = 0;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
// Routes a float through st(0), as the original's `fld`/`fstp` pair does:
// a signalling NaN comes out quiet, which a plain word copy would not do.
inline float ThroughX87(float value) {
    long double wide = value;
    asm("" : "+t"(wide));
    return static_cast<float>(wide);
}

}  // namespace

// 0x005DB3C0, 21 bytes. Appends the float (through the coprocessor) at
// entry [+0x30] of the table at +0x34 and bumps the count. Thiscall, one
// stack word, `ret 0x4`.
void NFS_THISCALL Push_5db3c0(void* self, float value) {
    const int count = At<int>(self, 0x30);
    At<float>(self, 0x34 + count * 4) = ThroughX87(value);
    At<int>(self, 0x30) = At<int>(self, 0x30) + 1;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.
// 0x006269B0, Attrib::DefaultDataArea: cdecl (size).
using Default5db570Fn = void*(unsigned size);

}  // namespace

// 0x00460D20, bStrCmp: cdecl.
using Compare5db6b0Fn = int(const char* left, const char* right);

// 0x005DB6B0, 51 bytes. 1 when the string attribute 0x3E225EC1[0] of the
// instance at +0x4 (default data area of 4 bytes on a miss) equals "done"
// (0x008A3878), else 0 -- `neg; sbb; inc` over bStrCmp. Thiscall, bare
// `ret`.
int NFS_THISCALL IsDone_5db6b0(void* self) {
    void* slot = ::nfs::attrib::GetValuePtr(
        static_cast<unsigned char*>(self) + 0x4, 0x3e225ec1u, 0u);
    if (slot == nullptr) {
        slot = ::nfs::Named<Default5db570Fn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    const int order = ::nfs::Named<Compare5db6b0Fn>(&::nfs::str::Compare)(
        *static_cast<const char**>(slot),
        reinterpret_cast<const char*>(NFS_AT(doneStatusToken)));
    return order == 0 ? 1 : 0;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00614E00: pushes a string onto a Lua state; cdecl (state, text).
// 0x00605EB0: cdecl (state).
// 0x0060E370: lua_settable, cdecl (state, index).

// 0x005DB800, 49 bytes. Pushes the name stored at [[+0xC]], a zero tag,
// and stores the pair into the table at pseudo-index -10000 (0xFFFFD8F0);
// then clears the byte +0x3D. Thiscall, `ret 0x4` (state).
void NFS_THISCALL Publish_5db800(void* self, void* state) {
    static_cast<::nfs::lua::ValueStack*>(state)->PushString(*At<const char**>(self, 0xcu));
    static_cast<::nfs::lua::ValueStack*>(state)->PushNil();
    static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-10000);
    At<unsigned char>(self, 0x3du) = 0;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DB850, 17 bytes. Clears the bits of `mask` in the byte at +0x4D.
// Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL ClearFlags_5db850(void* self, unsigned char mask) {
    At<unsigned char>(self, 0x4d) &= static_cast<unsigned char>(~mask);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DBCA0, 16 bytes. Entry `index` (eight bytes each) of the table the
// pointer at 0x009B38C8 names. Ecx is not read. Stdcall, one word,
// `ret 0x4`.
void* NFS_STDCALL Entry_5dbca0(unsigned index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().roads) + index * 8u;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DBCB0, 16 bytes. The same body as 0x005DBCA0.
void* NFS_STDCALL Entry_5dbcb0(unsigned index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().roads) + index * 8u;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005d86b0, nfs::race::Find_5d86b0);
NFS_DIAGNOSTIC_CODE(0x005d86b0, nfs::race::Find_5d86b0);
NFS_BIND_CODE(0x005d89f0, nfs::race::Destroy_5d89f0);
NFS_DIAGNOSTIC_CODE(0x005d89f0, nfs::race::Destroy_5d89f0);
NFS_BIND_CODE(0x005d8a50, nfs::race::Clear_5d8a50);
NFS_DIAGNOSTIC_CODE(0x005d8a50, nfs::race::Clear_5d8a50);
NFS_BIND_CODE(0x005d8b00, nfs::race::Advance_5d8b00);
NFS_DIAGNOSTIC_CODE(0x005d8b00, nfs::race::Advance_5d8b00);
NFS_BIND_CODE(0x005d8b60, nfs::race::Retreat_5d8b60);
NFS_DIAGNOSTIC_CODE(0x005d8b60, nfs::race::Retreat_5d8b60);
NFS_BIND_CODE(0x005d8c40, nfs::race::MakeNode_5d8c40);
NFS_DIAGNOSTIC_CODE(0x005d8c40, nfs::race::MakeNode_5d8c40);
NFS_BIND_CODE(0x005d8c70, nfs::race::Delete_5d8c70);
NFS_DIAGNOSTIC_CODE(0x005d8c70, nfs::race::Delete_5d8c70);
NFS_BIND_CODE(0x005d8e30, nfs::race::First_5d8e30);
NFS_DIAGNOSTIC_CODE(0x005d8e30, nfs::race::First_5d8e30);
NFS_BIND_CODE(0x005d8e80, nfs::race::Clear_5d8e80);
NFS_DIAGNOSTIC_CODE(0x005d8e80, nfs::race::Clear_5d8e80);
NFS_BIND_CODE(0x005d8f90, nfs::race::AddFirst_5d8f90);
NFS_DIAGNOSTIC_CODE(0x005d8f90, nfs::race::AddFirst_5d8f90);
NFS_BIND_CODE(0x005d8fc0, nfs::race::AddFirst_5d8fc0);
NFS_DIAGNOSTIC_CODE(0x005d8fc0, nfs::race::AddFirst_5d8fc0);
NFS_BIND_CODE(0x005d9860, nfs::race::GetPair_5d9860);
NFS_DIAGNOSTIC_CODE(0x005d9860, nfs::race::GetPair_5d9860);
NFS_BIND_CODE(0x005d9c50, nfs::race::GetPair_5d9c50);
NFS_DIAGNOSTIC_CODE(0x005d9c50, nfs::race::GetPair_5d9c50);
NFS_BIND_CODE(0x005da350, nfs::race::GetWord_5da350);
NFS_DIAGNOSTIC_CODE(0x005da350, nfs::race::GetWord_5da350);
NFS_BIND_CODE(0x005da9d0, nfs::race::Lacks_5da9d0);
NFS_DIAGNOSTIC_CODE(0x005da9d0, nfs::race::Lacks_5da9d0);
NFS_BIND_CODE(0x005dab30, nfs::race::Set_5dab30);
NFS_DIAGNOSTIC_CODE(0x005dab30, nfs::race::Set_5dab30);
NFS_BIND_CODE(0x005db3c0, nfs::race::Push_5db3c0);
NFS_DIAGNOSTIC_CODE(0x005db3c0, nfs::race::Push_5db3c0);
NFS_BIND_CODE(0x005db6b0, nfs::race::IsDone_5db6b0);
NFS_DIAGNOSTIC_CODE(0x005db6b0, nfs::race::IsDone_5db6b0);
NFS_BIND_CODE(0x005db800, nfs::race::Publish_5db800);
NFS_DIAGNOSTIC_CODE(0x005db800, nfs::race::Publish_5db800);
NFS_BIND_CODE(0x005db850, nfs::race::ClearFlags_5db850);
NFS_DIAGNOSTIC_CODE(0x005db850, nfs::race::ClearFlags_5db850);
NFS_BIND_CODE(0x005dbca0, nfs::race::Entry_5dbca0);
NFS_DIAGNOSTIC_CODE(0x005dbca0, nfs::race::Entry_5dbca0);
NFS_BIND_CODE(0x005dbcb0, nfs::race::Entry_5dbcb0);
NFS_DIAGNOSTIC_CODE(0x005dbcb0, nfs::race::Entry_5dbcb0);
NFS_BIND_CODE(0x005d8cc0, nfs::race::DeleteRaceGameplaySubobject<0x4>);
NFS_DIAGNOSTIC_CODE(0x005d8cc0, nfs::race::DeleteRaceGameplaySubobject<0x4>);
NFS_BIND_CODE(0x005d8ce0, nfs::race::DeleteRaceGameplaySubobject<0x8>);
NFS_DIAGNOSTIC_CODE(0x005d8ce0, nfs::race::DeleteRaceGameplaySubobject<0x8>);

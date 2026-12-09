#include "game/anim/controllers/animation_clock.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/anim/controllers/world_controller.h"
#include "game/anim/legacy/canimplayer.h"
#include "core/field.h"
#include "game/anim/legacy/canimworldscene.h"
#include "game/anim/legacy/animkeyedlink.h"
#include "core/hook.h"
#include "game/stl/lists/listlink.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/objpool.h"
#include "game/anim/sequences/canimctrl.h"
#include "game/anim/legacy/canimscene.h"
#include "game/anim/resources/scene_sources.h"
#include "game/anim/legacy/worldaniminstancedirectory.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
void DrainSceneList_44e250();
}  // namespace nfs::anim
namespace nfs::sweep06 {
}  // namespace nfs::sweep06

// The world-animation cluster, 0x0044BFA0..0x0044ED60.
//
// One subsystem holds almost all of it. Its owner object keeps five slot
// pools -- WorldAnimEntity, WorldAnimEntityTree, WorldAnimEntityTreeInfo,
// WorldAnimCtrl and WorldAnimInstanceEntry -- opened on first use by
// 0x0044D510 and reached through the five pointers at +0x00..+0x10, with the
// byte at +0x14 as the "already opened" flag. Seven of the entry points below
// begin the same way -- two globals are consulted and the body runs only if
// both are clear -- and five of those seven go on to open the pools if the
// flag says they are not open. The dword at 0x009260D8 and the byte at
// 0x0090D9EC are the two globals; either one nonzero means the subsystem
// answers nothing at all. They are read in the original's order, which is
// 0x009260D8 first everywhere except the two message handlers.
//
// The lists are all the same shape and it is worth naming once. A list head
// is a pair of pointers; the pointer stored in it does not address the node
// but the node's link word, four bytes in, so every walk subtracts four after
// loading and the sentinel is the head's own address minus four. MSVC wrote
// that subtraction as `p ? p - 4 : nullptr`, and the null arm is dead in
// practice -- a null link would compare unequal to the sentinel and then be
// dereferenced. NodeOf below is that expression, copied rather than repaired.
//
// What is reached from here and is already ours is called by name; an
// OriginalAt onto an address we have replaced would come straight back to us
// instead of reaching the original. The rest is used by address with the
// convention its disassembly shows.
//
// Three addresses of this run have no body in this file: 0x0044D510 (the
// pool opener), 0x0044CF90 (make the entry for a key) and 0x0044ED60 (take a
// node off the ring at +0x24). All three are replaced elsewhere
// (worldaniminstance.cpp, scenelists.cpp, entities.cpp); the first two are
// called from the bodies below through CodeAt, the way the game calls them.


namespace nfs::stl {
// rings.cpp, hooked onto 0x0045D3A0 there.
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
// listlink.cpp, hooked onto 0x0044C100 there among others.
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);
}  // namespace nfs::stl

namespace nfs::anim {
// leaves13.cpp, hooked onto 0x0044A670 there.
}  // namespace nfs::anim

namespace nfs::anim {
}  // namespace nfs::anim

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The stored-pointer-to-node adjustment described in the file comment.
unsigned char* NodeOf(unsigned char* stored) {
    return stored != nullptr ? stored - 4 : nullptr;
}

// 0x0044AE10, thiscall, ret 4: the list at +0x30 searched for the node whose
// +0x0C field is the key; replaced in scenelists.cpp. It is the workhorse of
// the entity-lookup half of this file.
void* NFS_THISCALL FindEntry(void* self, const void* key) {
    return ::nfs::CodeAt<void* NFS_THISCALL(void*, const void*)>(0x0044ae10u)(
        self, key);
}



}  // namespace

// ------------------------------------------------------- pools and gate ----



// ------------------------------------------------------------- lookups -----





// 0x0044CBF0. The node 0x0044AC30 finds for this key, then two loads through
// it: +0x10 and +0x14 of what that points at.
unsigned Field_44cbf0(const void* key) {
    void* const node = AnimationSceneSources::Find(reinterpret_cast<unsigned>(key));
    if (node == nullptr) {
        return 0;
    }
    return At<unsigned>(At<void*>(node, 0x10), 0x14);
}

// 0x0044CF70. Whether the entry for this key exists and has something at
// +0x10. The original leaves the pointer's high bytes in eax above the al it
// sets; nothing above al is meant.
bool NFS_THISCALL HasValue_44cf70(void* self, const void* key) {
    void* const entry = FindEntry(self, key);
    return entry != nullptr && At<void*>(entry, 0x10) != nullptr;
}

// 0x0044E310. The same question one indirection out: 0x0044A670 finds the
// object whose +0x0C is `first`, and the entry for `second` is looked for in
// that. The lookup runs on our own `this`, which the original passes through
// in ecx without touching it.
bool NFS_THISCALL HasValue_44e310(void* self, const void* first,
                                  const void* second) {
    void* const owner = static_cast<anim::CAnimPlayer*>(self)->FindAnimScene(reinterpret_cast<unsigned>(first));
    if (owner == nullptr) {
        return false;
    }
    void* const entry = FindEntry(owner, second);
    return entry != nullptr && At<void*>(entry, 0x10) != nullptr;
}

// 0x0044E340. Two lists deep: every node of the list at +0x04, and inside
// each of them the list at +0x30, looking for the entry whose +0x0C is the
// key. An entry that matches but has nothing at +0x10 ends the inner walk
// without ending the outer one -- the original branches to the sibling step,
// not to the answer.
bool NFS_THISCALL AnyEntryFor_44e340(void* self, const void* key) {
    unsigned char* const outer_end = static_cast<unsigned char*>(self);
    unsigned char* outer = NodeOf(At<unsigned char*>(self, 0x4));
    while (outer != outer_end) {
        unsigned char* const inner_end = outer + 0x2c;
        unsigned char* inner = NodeOf(At<unsigned char*>(outer, 0x30));
        while (inner != inner_end) {
            if (At<const void*>(inner, 0xc) == key) {
                if (At<void*>(inner, 0x10) != nullptr) {
                    return true;
                }
                break;
            }
            inner = NodeOf(At<unsigned char*>(inner, 0x4));
        }
        outer = NodeOf(At<unsigned char*>(outer, 0x4));
    }
    return false;
}






// -------------------------------------------------------- construction -----

// 0x0044C520. The frame of a freshly taken object reset: everything from
// +0x08 to +0x7C to zero except +0x60, which takes 1.0f. Written out store by
// store rather than as a fill -- a loop here becomes a call to memset the
// original does not make -- and in the original's order, which is not the
// order of the offsets. The object comes back in eax.






// 0x0044CF90. Make sure the list at +0x30 has an entry for `key`, and give it
// `value` if it has to be made. An entry already there is left exactly as it
// is -- the original jumps straight to the exit without touching +0x10.
//
// The block is twenty bytes: vtable, the two link words at +0x04, the key at
// +0x0C and the byte-wide value widened at +0x10. What goes on the list is
// the block plus four. The original has a second exit for an allocation that
// answered null and then writes through that null four instructions later; it
// is not reproduced, because a fault at the first write says what a fault at
// the fourth would say.
// The body is not written out here: 0x0044CF90 is replaced in
// scenelists.cpp, and a second copy of it would be a second answer to the
// same question.

// 0x0044E6D0. Set the value of the entry for `key`, or make the entry with
// that value. The answer says which happened: true when the entry was
// already there. The widening differs between the two arms in the original --
// movzx into the found entry, the whole stack word forwarded to 0x0044CF90 --
// and it is written that way here, which is why the value is carried as a
// word rather than a byte.
bool NFS_THISCALL SetValue_44e6d0(void* self, void* key, unsigned value) {
    void* const entry = FindEntry(self, key);
    if (entry != nullptr) {
        At<unsigned>(entry, 0x10) = value & 0xffu;
        return true;
    }
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, unsigned)>(0x0044cf90u)(
        self, key, value);
    return false;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListLinkTailFn = decltype(::nfs::stl::ListLinkTail);





// ---------------------------------------------------------- destruction ----



// 0x0044D4E0. The deleting destructor with no destructor at all: the object
// goes straight back to the pool behind 0x0090DB60 and the outstanding count
// at 0x0090DA94 comes down by one. Both happen only when the low bit of the
// flags is set; the object comes back in eax either way.
void* NFS_THISCALL Delete_44d4e0(void* self, unsigned flags) {
    if ((flags & 1) != 0) {
        --NFS_OBJ(data_0090DA94);
        memory::ObjPool::ReleaseObjectTo(static_cast<memory::ObjPool*>(WorldAnimInstanceDirectory::Shared().field_10), self);
    }
    return self;
}

// 0x0044D660 and 0x0044D6A0, byte for byte the same. Unlink the node the
// object keeps at +0x04 from the ring it is on and give the block back to the
// node pool. Neither checks anything: a missing node is written through.
void NFS_THISCALL DropNode_44d660(void* self) {
    void* const node = At<void*>(self, 0x4);
    void* const next = At<void*>(node, 0x0);
    void* const previous = At<void*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
    memory::PooledListNodes::Release(node);
}

// 0x0044D700. Empty the ring whose sentinel is the object itself, giving each
// block back to the pool behind 0x0090DB60 and bringing the count at
// 0x0090DA94 down as it goes. The head is re-read from memory on every turn,
// which is what the original does.
void NFS_THISCALL DrainRing_44d700(void* self) {
    while (static_cast<::nfs::stl::ListLinkPrefix*>(self)->next != self) {
        void* const node = static_cast<::nfs::stl::ListLinkPrefix*>(self)->next;
        void* const next = static_cast<::nfs::stl::ListLinkPrefix*>(node)->next;
        void* const previous = static_cast<::nfs::stl::ListLinkPrefix*>(node)->previous;
        static_cast<::nfs::stl::ListLinkPrefix*>(previous)->next = next;
        static_cast<::nfs::stl::ListLinkPrefix*>(next)->previous = previous;
        --NFS_OBJ(data_0090DA94);
        memory::ObjPool::ReleaseObjectTo(static_cast<memory::ObjPool*>(WorldAnimInstanceDirectory::Shared().field_10), node);
    }
}

// 0x0044ED60 is the counterpart of the push above -- the node whose +0x08 is
// the value taken off the ring at +0x24 and handed back to the node pool,
// stopping at the first match. It is replaced in entities.cpp, and no body
// for it is written out here.

// ------------------------------------------------------ message handlers ---

// --------------------------------------------------------------- ticks -----

// 0x0044E2D0 and 0x0044E2F0. The same body twice, once cdecl and once
// stdcall with one argument it never reads: run 0x0044E250 unless the byte at
// 0x0090DA10 says not to, and say whether it ran.
bool Tick_44e2d0() {
    if (SceneLoading().active != 0) {
        return false;
    }
    ::nfs::Named<void()>(&::nfs::anim::DrainSceneList_44e250)();
    return true;
}

bool NFS_STDCALL Tick_44e2f0(void* unused) {
    static_cast<void>(unused);
    if (SceneLoading().active != 0) {
        return false;
    }
    ::nfs::Named<void()>(&::nfs::anim::DrainSceneList_44e250)();
    return true;
}

// 0x0044CAD0. The object at +0x14 gets a new value at +0x64 when `scale` is
// set, or is told about `value` through 0x0044BAB0 when it is not. The
// product is taken in the original's order -- +0x5C, then +0x40, then the
// argument, then the constant at 0x0089309C -- because x87 rounds after every
// one of them.
void NFS_THISCALL Apply_44cad0(void* self, float value, unsigned char scale) {
    void* const target = At<void*>(self, 0x14);
    if (target == nullptr) {
        return;
    }
    if (scale != 0) {
        At<float>(target, 0x64) = At<float>(target, 0x5c) *
                                  At<float>(target, 0x40) * value *
                                  AnimationFramesPerSecond();
        return;
    }
    static_cast<CWorldAnimCtrl*>(target)->Seek(value);
}

}  // namespace nfs::anim

// =========================================================== hooks ====

NFS_BIND_CODE(0x0044cad0, nfs::anim::Apply_44cad0);
NFS_DIAGNOSTIC_CODE(0x0044cad0, nfs::anim::Apply_44cad0);
NFS_BIND_CODE(0x0044cbf0, nfs::anim::Field_44cbf0);
NFS_DIAGNOSTIC_CODE(0x0044cbf0, nfs::anim::Field_44cbf0);
NFS_BIND_CODE(0x0044cf70, nfs::anim::HasValue_44cf70);
NFS_DIAGNOSTIC_CODE(0x0044cf70, nfs::anim::HasValue_44cf70);
NFS_BIND_CODE(0x0044d4e0, nfs::anim::Delete_44d4e0);
NFS_DIAGNOSTIC_CODE(0x0044d4e0, nfs::anim::Delete_44d4e0);
NFS_BIND_CODE(0x0044d660, nfs::anim::DropNode_44d660);
NFS_DIAGNOSTIC_CODE(0x0044d660, nfs::anim::DropNode_44d660);
NFS_BIND_CODE(0x0044d6a0, nfs::anim::DropNode_44d660);
NFS_DIAGNOSTIC_CODE(0x0044d6a0, nfs::anim::DropNode_44d660);
NFS_BIND_CODE(0x0044d700, nfs::anim::DrainRing_44d700);
NFS_DIAGNOSTIC_CODE(0x0044d700, nfs::anim::DrainRing_44d700);
NFS_BIND_CODE(0x0044e2d0, nfs::anim::Tick_44e2d0);
NFS_DIAGNOSTIC_CODE(0x0044e2d0, nfs::anim::Tick_44e2d0);
NFS_BIND_CODE(0x0044e2f0, nfs::anim::Tick_44e2f0);
NFS_DIAGNOSTIC_CODE(0x0044e2f0, nfs::anim::Tick_44e2f0);
NFS_BIND_CODE(0x0044e310, nfs::anim::HasValue_44e310);
NFS_DIAGNOSTIC_CODE(0x0044e310, nfs::anim::HasValue_44e310);
NFS_BIND_CODE(0x0044e340, nfs::anim::AnyEntryFor_44e340);
NFS_DIAGNOSTIC_CODE(0x0044e340, nfs::anim::AnyEntryFor_44e340);
NFS_BIND_CODE(0x0044e6d0, nfs::anim::SetValue_44e6d0);
NFS_DIAGNOSTIC_CODE(0x0044e6d0, nfs::anim::SetValue_44e6d0);

#include "game/memory/pools/fast_memory.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/containers/link_membership_registry.h"
#include "game/sim/service_attachment.h"
#include "game/sim/model_object.h"
#include "game/sim/legacy/sim_model.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::world {
unsigned NFS_THISCALL Notify_728920(void* self);;
using Notify_728920Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::world {
}  // namespace nfs::world



// 0x006778F0 -- the reset pass of an object that carries an attribute owner at
// +0xA4 and two polymorphic subobjects, one at +0x34 and one at +0xE4.
//
// thiscall, no stack arguments, plain `ret`.  Its one caller, 0x0067BC20, does
// not read eax.
//
// The scratch buffer is 0x40 bytes and the number is the original's: the frame
// opens `sub esp,0x40` at 0x006778F0 and the buffer's base is handed out twice
// as `lea edx,[esp+0xC]` at 0x0067796B and `lea eax,[esp+0x10]` at 0x00677979,
// which after the three register pushes is the same address both times -- the
// top of the reservation.  The virtual at slot +0x04 of the subobject at +0xE4
// fills it and 0x00672840 reads it back; giving it a word or two less would
// put that callee's writes onto our saved registers, which is the fault
// `src/game/attrib/legacy/paramblocks.cpp` was written up for.
//
// The three subobject calls at +0x64, +0x7C and +0x10 go through a real vtable
// -- the original loads the subobject's first word and indexes it -- so the
// subobject travels in ecx and the convention is thiscall.  The same is true of
// slot +0x04 on +0xE4.  A flat table of pointers would be one dereference and
// would put the object on the stack instead; the distinction is the one
// docs/RULES.md draws, and getting it backwards here is a call with no `this`.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void* VtableSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

using PlainVirtualFn = void NFS_THISCALL(void* self);
using TwoWordVirtualFn = void NFS_THISCALL(void* self, unsigned first,
                                           unsigned second);
using FillVirtualFn = unsigned char NFS_THISCALL(void* self, void* into);

using StepFn = void NFS_THISCALL(void* self);
using FindResourceFn = void*(void* key);
using RetireResourceFn = unsigned NFS_THISCALL (void* resource);
using TearDownFn = void NFS_THISCALL(void* holder);

// The small-block pool the game keeps at 0x00925B30. The block at +0xD0 is
// eight bytes and it came from here -- `push 0; push 8; push edi;
// mov ecx,0x925B30` at 0x00677998 -- so it goes back here and not to the heap.
void* const kFastMem = reinterpret_cast<void*>(NFS_AT(fastMemoryPool));

}  // namespace

void NFS_THISCALL Reset_6778f0(void* self) {
    unsigned char scratch[0x40];

    void* const stage = static_cast<unsigned char*>(self) + 0x34;
    reinterpret_cast<PlainVirtualFn*>(VtableSlot(stage, 0x64))(stage);
    reinterpret_cast<PlainVirtualFn*>(VtableSlot(stage, 0x7c))(stage);

    static_cast<::nfs::sim::SimulationServiceAttachment*>(self)->ReleaseCurrent();
    ::nfs::sim::ModelObject::ReleaseHeldSound(
        static_cast<::nfs::sim::ModelObject*>(self));
    ::nfs::CodeAt<StepFn>(0x006e9f60u)(self);

    // The resource named by [[self+0xF0]+0x2C] is looked up once and retired,
    // and the byte at +0xEC remembers that it was: the original tests it
    // against 1 rather than against zero, so a value of 2 would come in here
    // again.  The lookup answers null often enough that the guard at
    // 0x00677940 is part of the body.
    void* const holder = At<void*>(self, 0xf0);
    if (holder != nullptr && At<unsigned char>(self, 0xec) != 1) {
        void* const resource =
            ::nfs::CodeAt<FindResourceFn>(0x00723c90u)(At<void*>(holder, 0x2c));
        if (resource != nullptr) {
            At<unsigned char>(resource, 0x04) &= 0xefu;
            ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(resource);
        }
        At<unsigned char>(self, 0xec) = 1;
    }

    reinterpret_cast<TwoWordVirtualFn*>(VtableSlot(stage, 0x10))(stage, 0, 0);

    void* const source = static_cast<unsigned char*>(self) + 0xe4;
    if (reinterpret_cast<FillVirtualFn*>(VtableSlot(source, 0x04))(source,
                                                                   scratch) !=
        0) {
        static_cast<::nfs::sim::Sim_Model*>(self)->PlaceTrigger(reinterpret_cast<const float*>(scratch), 1u);
    } else {
        void* const block = At<void*>(self, 0xd0);
        if (block != nullptr) {
            static_cast<::nfs::car::SmackableTrigger*>(block)->Destroy();
            ::nfs::memory::FastMemFree(static_cast<::nfs::memory::FastMem*>(kFastMem), block, 8, nullptr);
            At<void*>(self, 0xd0) = nullptr;
        }
    }

    // Two attributes of the owner at +0xA4, both a single byte.  Neither hash
    // is in the dictionary `make names` builds, so they are carried as numbers:
    // an invented name would be worse than none.
    void* const owner = static_cast<unsigned char*>(self) + 0xa4;

    const void* first = GetValuePtr(owner, 0x5739788bu, 0);
    if (first == nullptr) {
        first = DefaultValuePtr(1);
    }
    const unsigned char enabled = *static_cast<const unsigned char*>(first);

    const void* second = GetValuePtr(owner, 0x73c58cbfu, 0);
    if (second == nullptr) {
        second = DefaultValuePtr(1);
    }
    const unsigned char overridden = *static_cast<const unsigned char*>(second);

    // The shape of this branch matters and is easy to get wrong by reading the
    // records rather than the jumps.  With the second attribute set, the flag
    // at [[+0xD0]+0x10] loses bit 0x100 -- but ONLY when +0xD0 is there, and
    // either way the tail below runs.  With it clear, the tail runs only when
    // the first attribute is set.  That is the `je 0x677A0F` at 0x006779FE
    // landing on the common code rather than skipping it.
    bool publish = false;
    if (overridden != 0) {
        void* const block = At<void*>(self, 0xd0);
        if (block != nullptr) {
            At<unsigned>(*static_cast<void**>(block), 0x10) &= 0xfffffeffu;
        }
        publish = true;
    } else if (enabled != 0) {
        publish = true;
    }

    if (publish) {
        // 0x006E9F20 is `ret 0x4`: one stack word, and the original builds it
        // with `push ecx` for the slot and `mov [eax],edx` for the value.
        ::nfs::sim::ModelObject::EnsureServiceHandle(
            static_cast<::nfs::sim::ModelObject*>(self),
            At<void*>(At<void*>(self, 0xac), 0x08));
    }

    // Bit 0 of +0xDA is a once-only latch: the third attribute is only asked
    // for while it is clear, and asking sets it.
    if ((At<unsigned char>(self, 0xda) & 0x1u) == 0) {
        const void* third = GetValuePtr(owner, 0xe9d83d0cu, 0);
        if (third == nullptr) {
            third = DefaultValuePtr(1);
        }
        if (*static_cast<const unsigned char*>(third) != 0) {
            ::nfs::containers::LinkMembershipRegistry::Insert(
                static_cast<unsigned char*>(self) + 0x94);
            At<unsigned char>(self, 0xda) |= 0x1u;
        }
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006778f0, nfs::attrib::Reset_6778f0);
NFS_DIAGNOSTIC_CODE(0x006778f0, nfs::attrib::Reset_6778f0);

namespace nfs::attrib {

void NFS_THISCALL ResetAttributeOwnerFromInterface(void* face) {
    Reset_6778f0(static_cast<char*>(face) - 0xe4);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00677a70, nfs::attrib::ResetAttributeOwnerFromInterface);
NFS_DIAGNOSTIC_CODE(0x00677a70, nfs::attrib::ResetAttributeOwnerFromInterface);

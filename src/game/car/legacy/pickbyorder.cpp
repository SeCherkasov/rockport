#include "game/sim/interface_list_storage.h"
#include "core/field.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/car/physics/physicsobject.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A ring is walked and one virtual is called on every item in it. The head is
// read again on each turn, as in the original.
template <unsigned Head, unsigned Slot>
void NFS_THISCALL ForEachVirtual(void* self, void* arg) {
    static_assert(Head == 0x60u);
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x40);
    auto* node = physicsObject->field_a0->next;
    while (node != physicsObject->field_a0) {
        void* item = node->object;
        void** vtable = *reinterpret_cast<void***>(item);
        reinterpret_cast<void NFS_THISCALL (*)(void*, void*)>(
            vtable[Slot / 4u])(item, arg);
        node = node->next;
    }
}

// The tail of a scalar deleting destructor: the low bit of the flag says the
// block belongs to the caller of new, and the size is known at the call site
// because the type is.
template <unsigned Size>
void* NFS_THISCALL FreeIfFlagSized(void* self, unsigned flags) {
    if ((flags & 1u) != 0 && self != nullptr) {
        nfs::memory::PoolFree(self, Size, nullptr);
    }
    return self;
}

// A pair is looked up in a global array of eight-byte entries and its second
// word is the answer. The search answers with a null on a miss, not with the
// end of the range, which is why the test is against zero.
template <auto Count, auto Base>
void* LookupPair(void* key) {
    if (key == nullptr) {
        return nullptr;
    }
    unsigned count = *reinterpret_cast<unsigned*>(Count.Address());
    unsigned char* base = *reinterpret_cast<unsigned char**>(Base.Address());
    void** hit = ::nfs::CodeAt<void**(void*, void*, void*)>(0x005d51f0u)(
        base, base + count * 8u, key);
    return hit == nullptr ? nullptr : hit[1];
}

// Two tables of floats side by side: which one answers depends on the order of
// the two indices, and equal indices fall through to the constant.
template <unsigned Above, unsigned Below, auto Fallback>
float NFS_THISCALL PickByOrder(void* self, int index, int other) {
    const unsigned char* base = static_cast<const unsigned char*>(self);
    if (index >= 1 && other > 1) {
        if (other > index) {
            return *reinterpret_cast<const float*>(
                base + index * 4 + Above);
        }
        if (other < index) {
            return *reinterpret_cast<const float*>(
                base + index * 4 + Below);
        }
    }
    return *reinterpret_cast<const float*>(Fallback.Address());
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x00634f00, nfs::shape4::LookupPair<NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0xc), NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0x4)>);
NFS_DIAGNOSTIC_CODE(0x00634f00, nfs::shape4::LookupPair<NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0xc), NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0x4)>);
NFS_BIND_CODE(0x0067b450, nfs::shape4::ForEachVirtual<0x60u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x0067b450, nfs::shape4::ForEachVirtual<0x60u, 0x10u>);
NFS_BIND_CODE(0x0067b480, nfs::shape4::ForEachVirtual<0x60u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x0067b480, nfs::shape4::ForEachVirtual<0x60u, 0x14u>);
NFS_BIND_CODE(0x00692ee0, nfs::shape4::PickByOrder<0x50u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00692ee0, nfs::shape4::PickByOrder<0x50u, 0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00693340, nfs::shape4::PickByOrder<0x2cu, 0x54u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00693340, nfs::shape4::PickByOrder<0x2cu, 0x54u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00693570, nfs::shape4::PickByOrder<0x24u, 0x4cu, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00693570, nfs::shape4::PickByOrder<0x24u, 0x4cu, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a5220, nfs::shape4::FreeIfFlagSized<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a5220, nfs::shape4::FreeIfFlagSized<0x4cu>);

}  // namespace

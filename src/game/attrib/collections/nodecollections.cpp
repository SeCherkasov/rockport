#include "game/attrib/collections/collection_handle.h"
// 0x004D98C0 -- one pass down a list of nodes, touching each record's handle.

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments. Ours.
using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);

// The record hangs off the node at +0x34 and carries a handle of its own at
// +0x200; the word tested at 0x004D98D7 is that handle's collection, four
// bytes into it.
constexpr unsigned kRecordAt = 0x34u;
constexpr unsigned kHandleAt = 0x200u;

}  // namespace

// 0x004D98C0, thiscall, no stack arguments, bare `ret`.
//
// Every node of the list at +0x10, chained through +0x04. A node whose record
// holds a bound collection gets that handle copied onto a work handle of ours
// and the copy released at once.
//
// The pair is not idle. The copy raises the collection's holder count and the
// release lowers it again, but a collection that nobody else was holding goes
// from nought to one and back to nought -- and 0x0045A430 treats a count of
// one as the last holder, so the collection is queued for destruction rather
// than decremented. This walk is how records let go of collections that only
// they still name.
//
// The work handle is the twenty bytes the prologue reserves, and it is the
// same twenty bytes on every turn of the loop: the original reuses the slot.
void NFS_THISCALL ReleaseNodeCollections_4d98c0(void* self) {
    void* node = At<void*>(self, 0x10u);
    while (node != nullptr) {
        void* const record = At<void*>(node, kRecordAt);
        if (record != nullptr) {
            CollectionHandle* const held =
                reinterpret_cast<CollectionHandle*>(
                    static_cast<unsigned char*>(record) + kHandleAt);
            if (held->collection != nullptr) {
                CollectionHandle work;
                CollectionHandle::CopyPhysicsVehicle(&work, held);
                ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&work);
            }
        }
        node = At<void*>(node, 0x4u);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004d98c0, nfs::attrib::ReleaseNodeCollections_4d98c0);
NFS_DIAGNOSTIC_CODE(0x004d98c0, nfs::attrib::ReleaseNodeCollections_4d98c0);

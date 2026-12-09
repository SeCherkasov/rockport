#include "game/world/streaming/carloader.h"
#include "game/world/legacy/loadedrideinfo.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x0075BAD0, 107 bytes. CarLoader::Unload: find the ride keyed `key`
// in the list at +0x58; when it is referenced (+0x08), move it to the
// list's tail if +0x10 is set, drop one reference (the last one also
// drops the live count +0x20), and unload it once neither +0x08 nor
// +0x0C holds it. thiscall, ret 0x4.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CarLoader::ReleaseRideByKey(CarLoader* self, int key) {
    auto* const carloader = static_cast<::nfs::world::CarLoader*>(self);
    void* const head = &carloader->field_58;
    void* link = carloader->field_58;
    if (link == head) {
        return;
    }
    while (static_cast<int>(static_cast<::nfs::world::LoadedRideInfo*>(link)->serial) != key) {
        link = *static_cast<void**>(link);
        if (link == head) {
            return;
        }
    }
    if (static_cast<::nfs::world::LoadedRideInfo*>(link)->reference_count == 0) {
        return;
    }
    if (static_cast<::nfs::world::LoadedRideInfo*>(link)->field_10 != 0) {
        void* const next = static_cast<::nfs::world::LoadedRideInfo*>(link)->next;
        void* const prev = static_cast<::nfs::world::LoadedRideInfo*>(link)->previous;
        At<void*>(prev, 0x0u) = next;
        At<void*>(next, 0x4u) = prev;
        void* const tail = carloader->field_5c;
        At<void*>(tail, 0x0u) = link;
        carloader->field_5c = link;
        static_cast<::nfs::world::LoadedRideInfo*>(link)->previous = tail;
        static_cast<::nfs::world::LoadedRideInfo*>(link)->next = head;
    }
    if (--static_cast<::nfs::world::LoadedRideInfo*>(link)->reference_count == 0) {
        --carloader->field_20;
    }
    if (static_cast<::nfs::world::LoadedRideInfo*>(link)->reference_count == 0 && static_cast<::nfs::world::LoadedRideInfo*>(link)->load_state == 0) {
        self->UnloadRideInfo(link, 0);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075bad0, nfs::world::CarLoader::ReleaseRideByKey);
NFS_DIAGNOSTIC_CODE(0x0075bad0, nfs::world::CarLoader::ReleaseRideByKey);

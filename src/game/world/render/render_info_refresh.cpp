#include "game/world/original_data/world_object_slots.h"
#include "game/world/render/render_info_refresh.h"
#include "game/world/render/view_listener_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
// Existing opaque provider. Its separate raw-reply ambiguity is not changed here.
void NFS_THISCALL Refresh_7425f0(void* self);
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
using ThisOnlyFn = void NFS_THISCALL(void*);
using Refresh744800Fn = void NFS_THISCALL(void* info);
}  // namespace

// 745140: keep the initial item cursor, but refresh base after a visit and
// count every iteration before advancing that cursor. Frontend traversal is last.
__attribute__((force_align_arg_pointer))
void RenderInfoRefresh::RefreshMatchingLoaded(int filter) {
    const auto& listeners = ::nfs::world::RenderViewListeners();
    void** base = listeners.Entries();
    void** item = base;
    unsigned count = listeners.Count();
    if (item != base + count) {
        for (;;) {
            void* const record = *item;
            if (filter == -1 || At<int>(record, 0x2c) == filter) {
                if (At<int>(record, 0x28) >= 2) {
                    ::nfs::Named<ThisOnlyFn>(&::nfs::world::Refresh_7425f0)(
                        At<void*>(record, 0x44));
                    base = listeners.Entries();
                }
            }
            count = listeners.Count();
            ++item;
            if (item == base + count) {
                break;
            }
        }
    }
    RefreshMatchingFrontend(filter);
}

// 744800: hold the sentinel; read the next link only after any refresh callback.
__attribute__((force_align_arg_pointer))
void RenderInfoRefresh::RefreshMatchingFrontend(int key) {
    void* const end = reinterpret_cast<void*>(NFS_AT(frontendRenderingCarRing));
    for (void* car = NFS_OBJ(frontendRenderingCarRing, .next); car != end;
         car = *static_cast<void**>(car)) {
        if (key != -1 && At<int>(car, 0x8) != key) {
            continue;
        }
        void* const info = At<void*>(car, 0x318);
        if (info != nullptr) {
            ::nfs::Named<Refresh744800Fn>(&::nfs::world::Refresh_7425f0)(info);
        }
    }
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00745140, nfs::world::RenderInfoRefresh::RefreshMatchingLoaded);
NFS_DIAGNOSTIC_CODE(0x00745140, nfs::world::RenderInfoRefresh::RefreshMatchingLoaded);
NFS_BIND_CODE(0x00744800, nfs::world::RenderInfoRefresh::RefreshMatchingFrontend);
NFS_DIAGNOSTIC_CODE(0x00744800, nfs::world::RenderInfoRefresh::RefreshMatchingFrontend);

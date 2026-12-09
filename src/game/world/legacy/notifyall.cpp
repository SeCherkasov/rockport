#include "game/world/render/view_notifications.h"
#include "game/world/render/view_listener_registry.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstdint>
#include <limits>

// NotifyAll, zWorld.obj.

namespace nfs::world {
namespace detail {
constinit RenderViewListenerRegistry renderViewListeners{};
}  // namespace detail

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00744DD0, 66 bytes. Passes two words to every listener in the array
// at 0x009B37CC (count at 0x009B37D4, both re-read after every call)
// through its vtable slot +0xC (thiscall, two words). Cdecl, bare `ret`.
using Notify744dd0Fn = void NFS_THISCALL(void* self, void* first,
                                         unsigned second);

void NotifyRenderViewListeners(void* view, unsigned value) {
    const auto& listeners = RenderViewListeners();
    for (unsigned index = 0;; ++index) {
        // A listener can register/unregister another listener. Re-read the
        // descriptor before each load instead of keeping a stale cursor.
        void** const entries = listeners.Entries();
        const unsigned count = listeners.Count();
        const unsigned capacity = listeners.descriptor.capacity;
        if (index >= count) {
            return;
        }
        const auto base = reinterpret_cast<std::uintptr_t>(entries);
        const auto maxAddress = std::numeric_limits<std::uintptr_t>::max();
        if (entries == nullptr || count > capacity ||
            count > (maxAddress - base) / sizeof(void*)) {
            return;
        }
        // The registered allocator 0x754800 returns self+0x10 for every
        // requested size. The inline storage physically holds twenty words.
        if (base == reinterpret_cast<std::uintptr_t>(listeners.inlineWords) &&
            count > RenderViewListenerRegistry::InlineCapacity) {
            return;
        }
        void* const listener = entries[index];
        if (listener == nullptr) {
            continue;
        }
        void* const vtable = *static_cast<void**>(listener);
        if (vtable == nullptr) {
            continue;
        }
        auto* const notify = At<Notify744dd0Fn*>(vtable, 0xc);
        if (notify != nullptr) {
            notify(listener, view, value);
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00744dd0, nfs::world::NotifyRenderViewListeners);
NFS_DIAGNOSTIC_CODE(0x00744dd0, nfs::world::NotifyRenderViewListeners);

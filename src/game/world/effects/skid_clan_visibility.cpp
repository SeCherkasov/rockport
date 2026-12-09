#include "game/world/effects/skid_clan.h"
#include "core/hook.h"
#include "game/render/scene/scene_view.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The same arrangement for the sweep list, where the head word is the
// sentinel and the word after it is the tail link.
constexpr auto kSweepList = NFS_DATA_LOCATION(bss_009AA480);

}  // namespace

// 0x007268C0. cdecl, one stack argument, plain `ret`.
//
// A pass over the sweep list. Every node is put to the owner twice: 0x004FCB60
// answers with a number and only above ten is 0x004FCA70 asked at all; a node
// that passes both and has not been stamped for more than 0x12C ticks is
// unlinked and threaded back in at the front with its stamp at +0x14
// refreshed. Every node passing both visibility tests is drawn, whether or
// not its ring membership needed refreshing.
//
// The next pointer is taken before any of that: the node moves inside the list
// while the walk is still standing on it, and the original keeps the pointer
// in a stack slot it opened with `push ecx` for exactly this.
//
// eax at the exit is whatever the last call left there. The one caller,
// 0x006DE300, overwrites it before reading anything, so nothing is promised.
__attribute__((force_align_arg_pointer))
void SkidClan::DrawVisible(void* owner) {
    void* node = Global<void*>(NFS_LOCATION_ADDRESS(kSweepList));
    while (node != reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSweepList))) {
        void* const next = At<void*>(node, 0x0);
        void* const first = &At<unsigned char>(node, 0x30);
        void* const second = &At<unsigned char>(node, 0x40);

        const int rank = ::nfs::CodeAt<int NFS_THISCALL(void*, void*, void*)>(0x004fcb60u)(owner, first, second);
        if (rank > 10) {
            auto* const view = static_cast<::nfs::render::SceneView*>(owner);
            if (view->ClassifyBounds(first, second, nullptr) != 0) {
                const int now = Global<int>(NFS_AT(data_008F830C));
                if (now - At<int>(node, 0x14) > 0x12c) {
                    void* const prev = At<void*>(node, 0x4);
                    At<int>(node, 0x14) = now;
                    At<void*>(prev, 0x0) = At<void*>(node, 0x0);
                    At<void*>(At<void*>(node, 0x0), 0x4) = prev;

                    void* const head = Global<void*>(NFS_LOCATION_ADDRESS(kSweepList));
                    Global<void*>(NFS_LOCATION_ADDRESS(kSweepList)) = node;
                    At<void*>(head, 0x4) = node;
                    At<void*>(node, 0x4) = reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSweepList));
                    At<void*>(node, 0x0) = head;
                }
                SkidClan::Draw(owner, node);
            }
        }
        node = next;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007268c0, nfs::world::SkidClan::DrawVisible);
NFS_DIAGNOSTIC_CODE(0x007268c0, nfs::world::SkidClan::DrawVisible);

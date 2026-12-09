#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/effects/skid_clan.h"
#include "game/world/effects/skid_set.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/render/scene/scene_view.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::render {
int NFS_THISCALL Scale_4fca80(void* self, float amount, float limit);
}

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
using Distance7267c0Fn = long double(const void* a, const void* b);
using PixelSize7267c0Fn = int NFS_THISCALL(void* view, float distance,
                                           float scale);
}  // namespace

// Original 0x007267C0: cdecl(view, clan), void, native four-byte stack.
// Keep the distance, size materialization, fade and ring updates together.
__attribute__((force_align_arg_pointer))
void SkidClan::Draw(void* view, void* clan) {
    unsigned char* const list = static_cast<unsigned char*>(clan) + 0x8;
    for (void* node = At<void*>(list, 0x0); node != list;
         node = At<void*>(node, 0x0)) {
        unsigned char* const set =
            static_cast<unsigned char*>(At<void*>(node, 0x8));
        auto* const sceneView = static_cast<::nfs::render::SceneView*>(view);
        if (sceneView->ClassifyBounds(set + 0x60, set + 0x50, nullptr) == 0) {
            continue;
        }
        const long double distance =
            ::nfs::CodeAt<Distance7267c0Fn>(0x0045f340u)(
                set + 0x100,
                static_cast<unsigned char*>(At<void*>(view, 0x40)) + 0x40);
        const int size = ::nfs::Named<PixelSize7267c0Fn>(&::nfs::render::Scale_4fca80)(
            view, static_cast<float>(distance), 1.0f);
        volatile float rounded = static_cast<float>(size);
        if (!(static_cast<long double>(size) >
              Global<const float>(NFS_AT(rdata_008B277C)))) {
            continue;
        }
        const float sized = rounded;
        unsigned char alpha;
        if (sized > Global<const float>(NFS_AT(rdata_008B2780))) {
            alpha = 0;
        } else {
            const long double top = Global<const float>(NFS_AT(sharedFloat256));
            const long double fade =
                (static_cast<long double>(sized) -
                 Global<const float>(NFS_AT(rdata_008B277C))) *
                top * Global<const float>(NFS_AT(sharedFloatOneSixth));
            alpha = static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(top - fade));
        }
        SkidSet::Render(set, view, alpha);
        void* const next = At<void*>(set, 0x0);
        void* const prev = At<void*>(set, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        unsigned char* const head =
            reinterpret_cast<unsigned char*>(NFS_AT(bss_009AA4D0));
        void* const first = At<void*>(head, 0x0);
        At<void*>(head, 0x0) = set;
        At<void*>(first, 0x4) = set;
        At<void*>(set, 0x4) = head;
        At<void*>(set, 0x0) = first;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007267c0, nfs::world::SkidClan::Draw);
NFS_DIAGNOSTIC_CODE(0x007267c0, nfs::world::SkidClan::Draw);

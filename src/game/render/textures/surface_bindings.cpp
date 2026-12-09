#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/render/lighting/shadow_targets.h"
#include "game/render/textures/render_targets.h"
#include "game/render/textures/surface_binding.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

alignas(8) constinit SurfaceBinding detail::surfaceBindings[detail::kSurfaceBindingCount]{};
static_assert(sizeof(detail::surfaceBindings) == 0x134);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
namespace {

// Six of the eleven entries share one shape: two handles out of fixed slots,
// a kind, and a size that is either one apiece or the scale at 0x008F8FF4,
// depending on the mode at 0x009017B8.  The original asks the mode twice --
// once per field -- and both answers are the same.
void FillScaledEntry(SurfaceBinding* record, int kind, unsigned face,
                     int mode, int scale) {
    const CubeMapTargetSlots& slots = CubeMapTargets::Slots();
    record->colour = slots.faceSurfaces[face];
    record->depth = slots.depthSurfaces[face];
    record->kind = kind;
    record->unk_10 = 1;
    record->width = mode == 0 ? 1 : scale;
    record->height = mode == 0 ? 1 : scale;
}

}  // namespace

// 0x006BD0D0, 668 bytes.  Eleven records of 0x1C bytes at 0x0093DAB8 are laid
// out, one per index. Index four uses the active shadow target dimensions
// and then refreshes the two shared surface settings.
void RenderTargets::RebuildBindings() {
    int mode = Global<int>(NFS_AT(data_009017B8));
    int scale = Global<int>(NFS_AT(data_008F8FF4));
    unsigned shared = Global<unsigned>(NFS_AT(bss_00982A28));
    int extent = NFS_OBJ(bss_00982BE4);

    for (unsigned index = 0; index < SurfaceBindings::kCount; ++index) {
        auto* const record = Opaque(&SurfaceBindings::At(index));
        record->index = static_cast<int>(index);

        switch (index) {
            case 0:
                record->depth = reinterpret_cast<void*>(Global<unsigned>(NFS_AT(bss_00982A2C)));
                record->colour = reinterpret_cast<void*>(shared);
                record->kind = 1;
                record->unk_10 = 1;
                record->width = extent;
                record->height = NFS_OBJ(bss_00982BE8);
                break;
            case 1:
                record->colour = RoadReflectionTargets::Slots().primarySurface;
                record->depth = RoadReflectionTargets::Slots().depthSurface;
                record->kind = 4;
                record->unk_10 = 1;
                record->width = 0x140;
                record->height = 0xf0;
                break;
            case 2:
                record->colour = reinterpret_cast<void*>(shared);
                record->kind = 0;
                record->unk_10 = 1;
                record->width = extent;
                record->height = NFS_OBJ(bss_00982BE8);
                break;
            case 3:
                record->colour = reinterpret_cast<void*>(Global<unsigned>(NFS_AT(bss_00982A80)));
                record->depth = reinterpret_cast<void*>(Global<unsigned>(NFS_AT(bss_00982A84)));
                record->width = Global<int>(NFS_AT(data_008F9008));
                record->kind = 3;
                record->unk_10 = 1;
                record->height = Global<int>(NFS_AT(data_008F900C));
                break;
            case 4: {
                const auto& slots = ShadowTargets::LiveSlots();
                void* const colour = slots.colourSurface;
                void* const depth = slots.depthSurface;
                record->colour = colour;
                record->depth = depth;
                record->kind = 0xf;
                record->unk_10 = 1;
                record->width =
                    static_cast<int>(ShadowTargets::Width());
                const int second =
                    static_cast<int>(ShadowTargets::Height());
                shared = Global<unsigned>(NFS_AT(bss_00982A28));
                extent = NFS_OBJ(bss_00982BE4);
                scale = Global<int>(NFS_AT(data_008F8FF4));
                record->height = second;
                mode = Global<int>(NFS_AT(data_009017B8));
                break;
            }
            case 5:
                FillScaledEntry(record, 0x13, 0, mode, scale);
                break;
            case 6:
                FillScaledEntry(record, 0x15, 1, mode, scale);
                break;
            case 7:
                FillScaledEntry(record, 0x16, 2, mode, scale);
                break;
            case 8:
                FillScaledEntry(record, 0x17, 3, mode, scale);
                break;
            case 9:
                FillScaledEntry(record, 0x12, 4, mode, scale);
                break;
            case 10:
                FillScaledEntry(record, 0x14, 5, mode, scale);
                break;
            default:
                break;
        }
    }
}

}  // namespace nfs::render

namespace nfs::sweep29 {
void BuildSurfaceTable_6bd0d0() { render::RenderTargets::RebuildBindings(); }
}
NFS_BIND_CODE(0x006bd0d0, nfs::sweep29::BuildSurfaceTable_6bd0d0);
NFS_DIAGNOSTIC_CODE(0x006bd0d0, nfs::sweep29::BuildSurfaceTable_6bd0d0);
NFS_BIND_CODE(0x006bd3a0, nfs::render::SurfaceBindings::AddressFromRawIndex);
NFS_DIAGNOSTIC_CODE(0x006bd3a0, nfs::render::SurfaceBindings::AddressFromRawIndex);

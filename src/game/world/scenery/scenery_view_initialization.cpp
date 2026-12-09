#include "game/race/status/race_publication.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/world/scenery/scenery_view_record.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using ApplyViewFn = void*(void*, SceneryViewRecord*);
}

// 0x004FAE40: view mode is sampled before the view kind and flag policy.
void SceneryViewRecord::Initialize(void* view, unsigned flags) {
    auto* const target = this;
    const int mode = ::nfs::render::SceneViewLayout::RequestedCameraMode();
    const int kind = At<int>(view, 0x4u);
    flags |= 0x10u;
    if (kind == 1 || kind == 2) {
        flags |= 0x2u;
    }
    if (mode == 4 || mode == 3) {
        flags |= 0x1u;
    }
    if (kind >= 0x12 && kind <= 0x17) {
        flags |= 0x100u;
    }
    void* const record = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (record != nullptr && At<int>(record, 0x1960u) == 1) {
        flags |= 0x4u;
    }
    if ((flags & 0x1800u) != 0) {
        flags |= 0x8000040u;
    }
    if ((flags & 0x1000u) != 0) {
        flags |= 0x2u;
    }
    if (kind == 3) {
        flags |= 0x20u;
    }
    ::nfs::Named<ApplyViewFn>(&SceneryViewRecord::BindView)(view, target);
    target->renderFlags = flags;
}
}  // namespace nfs::world

namespace nfs::render {
void Setup_4fae40(void* view, void* target, unsigned flags) {
    static_cast<world::SceneryViewRecord*>(target)->Initialize(view, flags);
}
}
NFS_BIND_CODE(0x004fae40, nfs::render::Setup_4fae40);
NFS_DIAGNOSTIC_CODE(0x004fae40, nfs::render::Setup_4fae40);

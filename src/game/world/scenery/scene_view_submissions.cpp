#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/render/scene/scene_view.h"
#include "game/world/scenery/grandscenerycullinfo.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::world {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}
namespace {

// ---------------------------------------------------------------------------
// 0x006BFDD0 and 0x006C06A0: the view set.
// ---------------------------------------------------------------------------


// The scan proper.  0x006BFDD0 leaves through a tail `jmp' in every one of
// its exits, so the body is written as a helper and the tail call is made
// once, below.
void ClassifyDrawSlotsBody(void* self) {
    if (Global<void*>(NFS_AT(data_008F9330)) == nullptr) {
        return;
    }
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        return;
    }

    using render::SceneViewRegistry;
    auto* const views = SceneViewRegistry::Data();
    auto& rear = SceneViewRegistry::Rear();
    auto& effect = SceneViewRegistry::PlayerEffect();
    auto& reflection = SceneViewRegistry::Reflection();
    auto& shadow = views[SceneViewRegistry::FirstShadow];
    for (unsigned step = 0; step < 3u; ++step) {
        auto* const view = &views[step + 1];
        const int tag = static_cast<int>(step) + 1;
        if (view->enabled == 0) {
            continue;
        }
        if (Read<int>(Read<void*>(view, 0x60u), 0x10u) == 0) {
            continue;
        }
        const int index = static_cast<GrandSceneryCullInfo*>(self)->viewCount;
        auto* const record = reinterpret_cast<SceneryViewRecord*>(
            reinterpret_cast<unsigned char*>(self) + index * 0xd0);
        static_cast<GrandSceneryCullInfo*>(self)->viewCount = index + 1;

        unsigned flags;
        if (view == &rear) {
            flags = 0x1000u;
        } else if (Global<int>(NFS_AT(bss_00982AF4)) != 0) {
            flags = 0x1000u;
        } else {
            // `cmp ebx,3; setne cl; dec ecx; and ecx,0xffffc000; add ecx,0x6000'
            // gives 0x2000 for ebx == 3 and 0x6000 otherwise.  The 0x2000 arm
            // cannot be reached -- esi equals 0x00919730 exactly when ebx is 3,
            // and that case was taken above -- but it is transcribed as the
            // original computes it.
            flags = (tag == 3) ? 0x2000u : 0x6000u;
        }
        record->Initialize(view, flags);
    }

    if (Global<void*>(NFS_AT(data_009017B8)) != nullptr) {
        // esi walks 0x00919DC0 .. 0x00919FF0 in steps of 0x70; ebx is pinned
        // at 2 here, the second loop never increments it.
        for (unsigned step = 0; step < 6u; ++step) {
            auto* const view = &views[SceneViewRegistry::FirstCubeFace + step];
            if (view->enabled == 0) {
                continue;
            }
            if (Read<int>(Read<void*>(view, 0x60u), 0x10u) == 0) {
                continue;
            }
            const int index = static_cast<GrandSceneryCullInfo*>(self)->viewCount;
            auto* const record = reinterpret_cast<SceneryViewRecord*>(
                reinterpret_cast<unsigned char*>(self) + index * 0xd0);
            static_cast<GrandSceneryCullInfo*>(self)->viewCount = index + 1;
            const unsigned flags =
                (Global<int>(NFS_AT(data_00901830)) >= 2) ? 0x1000u : 0x1100u;
            record->Initialize(view, flags);
        }
    }

    if (Global<void*>(NFS_AT(data_009017D4)) != nullptr) {
        // fld [eax+0x36a0]; fcomp 0x00890DC4; test ah,0x41; jne skip -- the
        // original goes on only when the value is strictly greater, so an
        // unordered comparison skips.
        const float measure = Read<float>(SceneViewRegistry::Primary().unknown68, 0x36a0u);
        if (measure > NFS_OBJ(earlySharedFloat0p01) &&
            effect.enabled != 0 &&
            Read<int>(effect.unknown60, 0x10u) != 0) {
            const int index = static_cast<GrandSceneryCullInfo*>(self)->viewCount;
            auto* const record = reinterpret_cast<SceneryViewRecord*>(
                reinterpret_cast<unsigned char*>(self) + index * 0xd0);
            static_cast<GrandSceneryCullInfo*>(self)->viewCount = index + 1;
            record->Initialize(
                &effect, 0x800u);
        }
    }

    if (Global<void*>(NFS_AT(data_009017C4)) != nullptr && reflection.enabled != 0) {
        const int index = static_cast<GrandSceneryCullInfo*>(self)->viewCount;
        auto* const record = reinterpret_cast<SceneryViewRecord*>(
            reinterpret_cast<unsigned char*>(self) + index * 0xd0);
        static_cast<GrandSceneryCullInfo*>(self)->viewCount = index + 1;
        record->Initialize(
            &reflection, 0u);
    }

    if (Global<int>(NFS_AT(data_00901830)) > 0 && shadow.enabled != 0 &&
        Read<int>(shadow.unknown60, 0x10u) != 0) {
        const int index = static_cast<GrandSceneryCullInfo*>(self)->viewCount;
        auto* const record = reinterpret_cast<SceneryViewRecord*>(
            reinterpret_cast<unsigned char*>(self) + index * 0xd0);
        static_cast<GrandSceneryCullInfo*>(self)->viewCount = index + 1;
        record->Initialize(
            &shadow, 0x6102u);
    }
}

}  // namespace

// 0x006BFDD0 (499 bytes, cdecl, one pointer argument).
//
// Rebuilds the caller's array of 0xD0-byte submit records -- count at
// +0x9C0 -- from the six view blocks the game keeps as globals, then hands
// the filled array to 0x00731B80.  Each of the five sources contributes at
// most one record and each carries its own flag word.
void GrandSceneryCullInfo::RebuildFromViews() {
    void* const self = this;
    static_cast<GrandSceneryCullInfo*>(self)->viewCount = 0;
    ClassifyDrawSlotsBody(self);
    PrepareBuckets();
}
}  // namespace nfs::world
namespace nfs::sweep29 {
void ClassifyDrawSlots_6bfdd0(void* self) {
    static_cast<world::GrandSceneryCullInfo*>(self)->RebuildFromViews();
}
}
NFS_BIND_CODE(0x006bfdd0, nfs::sweep29::ClassifyDrawSlots_6bfdd0);
NFS_DIAGNOSTIC_CODE(0x006bfdd0, nfs::sweep29::ClassifyDrawSlots_6bfdd0);

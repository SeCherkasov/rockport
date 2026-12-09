#include "game/anim/legacy/canimplayer.h"
#include "game/anim/legacy/canimscene.h"
#include "game/anim/directory/directory.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using ReadFlag = unsigned char NFS_THISCALL(void*);
using SetTime = void NFS_THISCALL(void*, unsigned);
using DeleteScene = void* NFS_THISCALL(void*, unsigned);
CAnimScene* SceneFromLink(void* link) {
    const unsigned word = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<CAnimScene*>(word != 0 ? word - 4u : 0u);
}
AnimSceneRing& SceneLink(CAnimScene* scene) {
    return *reinterpret_cast<AnimSceneRing*>(reinterpret_cast<unsigned>(scene) + 4u);
}
template<class Fn> Fn* Slot(CAnimScene* scene, unsigned offset) {
    void** const table = scene->table;
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
struct RetirementLifetime {
    CAnimPlayer* player;
    volatile int stage;
    void* result;
};
void ReleaseSceneRing(void* payload) {
    auto& life = *static_cast<RetirementLifetime*>(payload);
    if (life.stage >= 0) {
        life.stage = -1;
        life.player->scenes.Drain();
    }
}
void DestroyPlayer(void* payload) {
    auto& life = *static_cast<RetirementLifetime*>(payload);
    auto& player = *life.player;
    player.table = reinterpret_cast<void**>(NFS_AT(rdata_0089388C,
        __builtin_offsetof(copy::Rdata_0089388C, field_10)));
    life.stage = 0;
    player.Kill(1, 0);
    life.stage = -1;
    life.result = player.scenes.Drain();
}
}  // namespace

// 0x0044C060 reloads the head after each deletion and returns it in EAX.
void* AnimSceneRing::Drain() {
    void* link = next;
    while (link != this) {
        auto& node = *static_cast<AnimSceneRing*>(link);
        auto* const forward = static_cast<AnimSceneRing*>(node.next);
        auto* const back = static_cast<AnimSceneRing*>(node.previous);
        back->next = forward;
        forward->previous = back;
        const unsigned object = reinterpret_cast<unsigned>(link) - 4u;
        if (object != 0) {
            auto* const scene = reinterpret_cast<CAnimScene*>(object);
            Slot<DeleteScene>(scene, 0x34)(scene, 1);
        }
        link = next;
    }
    return link;
}
bool CAnimPlayer::RetireScenes(unsigned char destroy) {
    return static_cast<unsigned char>(RetireScenesArgument(destroy)) != 0;
}
unsigned CAnimPlayer::RetireScenesArgument(const volatile unsigned char& destroy) {
    CAnimScene* scene = SceneFromLink(firstSceneLink);
    CAnimScene* const sentinel = SceneFromLink(&scenes);
    unsigned char any = 0;
    while (scene != sentinel) {
        // Deletion may unlink this scene. The successor is captured first.
        CAnimScene* const next = SceneFromLink(SceneLink(scene).next);
        const int state = scene->playbackState;
        if (state == 1 || state == 2) {
            const unsigned char bound = scene->bound;
            scene->playbackState = 0;
            if (bound != 0) {
                if (Slot<ReadFlag>(scene, 8)(scene) != 0)
                    scene->pendingStart = 0;
                scene->UnbindCars();
                scene->bound = 0;
            }
            const unsigned startTime = scene->startTimeWord;
            Slot<SetTime>(scene, 0x10)(scene, startTime);
        }
        // The physical entry argument is deliberately reloaded after callbacks.
        if (destroy != 0) DestroyScene(scene->ticket);
        if (any == 0) any = 1;
        scene = next;
    }
    // The native exit replaces AL of the sentinel comparison's EAX.
    return (reinterpret_cast<unsigned>(sentinel) & 0xffffff00u) | any;
}
void* CAnimPlayer::Destroy() {
    RetirementLifetime life{this, -1, nullptr};
    platform::RunWithRuntimeCleanup(DestroyPlayer, ReleaseSceneRing, &life);
    return life.result;
}
CAnimPlayer* CAnimPlayer::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
}  // namespace nfs::anim

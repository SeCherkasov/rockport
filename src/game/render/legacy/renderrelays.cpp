#include "game/render/geometry/render_pools.h"
#include "game/render/models/scene_model.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Render-side entry points that free a slot pool or start a model.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004FB830, 13 bytes. Deletes the slot pool held at 0x00915FB4
// (bDeleteSlotPool, 0x00466330, cdecl, one word) and returns its answer.
// Called by 0x00500A80 (render/closeengine.cpp). cdecl, `ret`.
void* DeletePool_4fb830() {
    return reinterpret_cast<void*>(
        ::nfs::memory::SlotPoolManager::DestroyCurrentNative(Global<void*>(::nfs::render::kModelPool.Address())));
}

// 0x006700A0, 27 bytes. Clears +0x08 and +0x0C, starts the model with the
// argument (eModel::Init, 0x00506AF0, thiscall, ret 4) and returns this.
// Dead in the retail build. thiscall, one stack word, `ret 4`.

void* NFS_THISCALL Construct_6700a0(void* self, void* arg) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    reinterpret_cast<::nfs::render::SceneModel*>(self)->Initialize(reinterpret_cast<unsigned>(arg));
    return self;
}

// 0x006BE320, 13 bytes. Deletes the slot pool held at 0x00982A8C
// (bDeleteSlotPool, 0x00466330, cdecl, one word) and returns its answer.
// Called by 0x00500A80 (render/closeengine.cpp). cdecl, `ret`.
void* DeletePool_6be320() {
    return reinterpret_cast<void*>(
        ::nfs::memory::SlotPoolManager::DestroyCurrentNative(NFS_OBJ(bss_00982A8C)));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fb830, nfs::render::DeletePool_4fb830);
NFS_DIAGNOSTIC_CODE(0x004fb830, nfs::render::DeletePool_4fb830);
NFS_BIND_CODE(0x006700a0, nfs::render::Construct_6700a0);
NFS_DIAGNOSTIC_CODE(0x006700a0, nfs::render::Construct_6700a0);
NFS_BIND_CODE(0x006be320, nfs::render::DeletePool_6be320);
NFS_DIAGNOSTIC_CODE(0x006be320, nfs::render::DeletePool_6be320);

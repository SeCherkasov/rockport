#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void NFS_THISCALL DrainDelete_504350(void* self);
}  // namespace nfs::render



// zEcstasy.obj: the element destructor of the static array at 0x009195E0
// (0x18 elements of 0x70 bytes), handed to the vector destructor iterators
// by 0x00886210 and 0x0088E390.

namespace nfs::render {

// 0x00504350 (render/render004fbea0.cpp, DrainDelete_504350): thiscall,
// bare `ret`.
using Drain506020Fn = void NFS_THISCALL(void* self);

// 0x00506020, 8 bytes. 0x00504350 on this+0x44 (tail jump). Thiscall,
// `ret`.
void NFS_THISCALL Destroy_506020(void* self) {
    ::nfs::Named<Drain506020Fn>(&::nfs::render::DrainDelete_504350)(
        static_cast<unsigned char*>(self) + 0x44);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00506020, nfs::render::Destroy_506020);
NFS_DIAGNOSTIC_CODE(0x00506020, nfs::render::Destroy_506020);

namespace nfs::render {

namespace {
void NFS_THISCALL InitializeSceneView(void* storage) {
    static_cast<SceneView*>(storage)->Initialize();
}

void DestroySceneViews() {
    ::nfs::array::DestroyElements(
        SceneViewRegistry::Data(), sizeof(SceneView), SceneViewRegistry::Count,
        Destroy_506020);
}
}  // namespace

// Native startup slot 0x00886210 constructs the array before registering cleanup.
int InitializeSceneViews() {
    ::nfs::array::ConstructElements(
        SceneViewRegistry::Data(), sizeof(SceneView), SceneViewRegistry::Count,
        InitializeSceneView, Destroy_506020);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroySceneViews);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00886210, nfs::render::InitializeSceneViews);
NFS_DIAGNOSTIC_CODE(0x00886210, nfs::render::InitializeSceneViews);

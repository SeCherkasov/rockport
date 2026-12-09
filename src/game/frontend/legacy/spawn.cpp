#include "game/math/scalar/fixed_point16_scale.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/scene/scene_view.h"
#include "game/render/geometry/frame_arena.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* Identity_4450c0(void* matrix);
void* eRotateZ(void* result, const void* source, unsigned angle);
}  // namespace nfs::math
namespace nfs::sweep51 {
void NFS_THISCALL Emit_7a1ef0(void* self, void* target, void* payload, unsigned select);
}  // namespace nfs::sweep51
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::frontend {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00405ED0 -- cdecl, one stack word.
// 0x00466F20 -- cdecl, one stack word.
using Identity7a2200Fn = void*(void* matrix);
// 0x007A2160 -- answers a constant in st(0); ecx is set but not read.
using Spin7a2200Fn = long double NFS_THISCALL(void* self);
// 0x006BDD20 eRotateZ -- cdecl, three stack words.
using RotateZ7a2200Fn = void*(void* result, const void* source,
                              unsigned angle);
// 0x00516E10 FEManager::Get -- cdecl; 0x00516E20 -- thiscall, `ret`.
using FeGet7a2200Fn = void*();
using FeMode7a2200Fn = unsigned NFS_THISCALL (void* self);
// 0x007A1EF0 -- thiscall, three stack words, `ret 0xc`.
using Emit7a2200Fn = void NFS_THISCALL(void* self, void* target,
                                       void* payload, unsigned select);

int FeMode7a2200() {
    return FEManager::Current()->GarageType();
}

}  // namespace

// 0x007A2200, 251 bytes. Unless +0x6C is set: allocates a matrix
// (0x00405ED0 with 1), makes it identity (0x00466F20) and turns it about Z
// by trunc(0x007A2160 * 65536) / 360 (0x006BDD20); +0x30 and +0x38 of it
// are zeroed and +0x34 is 0.075 when the front end mode (0x00516E20) is 5,
// else 0.0 -- the mode is asked three times, as the original does; the
// matrix goes out through +0x38 (0x007A1EF0) with the slot at
// 0x009195E0 + 0x70 * (+0x70) and the caller's word. Then (tail jump) the
// emitter system 0x009166C0 updates by 0x009259BC (0x0050D320).
// thiscall, `ret 0x4`.
void NFS_THISCALL Spawn_7a2200(void* self, unsigned select) {
    if (At<int>(self, 0x6c) != 0) {
        return;
    }
    render::SceneView* const slot = render::SceneViewRegistry::Get(At<unsigned>(self, 0x70));
    void* const matrix = ::nfs::render::FrameArena::AllocateMatrices(1u);
    if (matrix != nullptr) {
        ::nfs::Named<Identity7a2200Fn>(&::nfs::math::Identity_4450c0)(matrix);
        const long double spin =
            ::nfs::CodeAt<Spin7a2200Fn>(0x007a2160u)(self) *
            ::nfs::math::FixedPoint16Scale();
        const int turns = static_cast<int>(spin) / 360;
        ::nfs::Named<RotateZ7a2200Fn>(&::nfs::math::eRotateZ)(
            matrix, matrix, static_cast<unsigned>(turns));
        FeMode7a2200();
        At<unsigned>(matrix, 0x30) = 0u;
        const int mode = FeMode7a2200();
        At<float>(matrix, 0x34) = mode == 5 ? NFS_OBJ(rdata_008B71E8, .field_00)
                                            : NFS_OBJ(sharedFloatZero);
        FeMode7a2200();
        At<unsigned>(matrix, 0x38) = 0u;
        ::nfs::Named<Emit7a2200Fn>(&::nfs::sweep51::Emit_7a1ef0)(
            static_cast<unsigned char*>(self) + 0x38, slot, matrix, select);
    }
    ::nfs::render::EmitterSystem::Current().Update(
        Global<unsigned>(NFS_AT(bss_009259BC)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a2200, nfs::frontend::Spawn_7a2200);
NFS_DIAGNOSTIC_CODE(0x007a2200, nfs::frontend::Spawn_7a2200);

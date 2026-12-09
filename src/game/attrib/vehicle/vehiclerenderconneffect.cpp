#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/vehicles/vehicle_emitter_effect.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::world {
void* eMulMatrix(void* result, const void* left, const void* right);;
using eMulMatrixFn = void*(void* result, const void* left, const void* right);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// VehicleRenderConn_Effect_Fire, zWorld.obj.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00744890 -- thiscall, three stack arguments, `ret 0xC`. Opens an attribute
// handle on the collection named by its first argument and writes as far as
// +0x08 of it.
using OpenHandleFn = void NFS_THISCALL(void* handle, void* key, int zero,
                                       int also_zero);
// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments, `ret`.
// 0x0050C7B0 -- thiscall, two stack arguments, `ret 8`.
// 0x00503B60 -- thiscall, one stack argument, `ret 4`.
// 0x006BD900 -- cdecl, three arguments, `ret`; the whole of it is a jump into
// D3DXMatrixMultiply, so all sixty-four bytes of the destination are written.
// 0x00503BC0 -- thiscall, one stack argument, `ret 4`.
// 0x00503C00 -- thiscall, one stack argument, `ret 4`.

}  // namespace

// ---------------------------------------------------------------------------
// 0x00744980 -- spawn one subject from an attribute key and put it where the
// owner says.
//
// thiscall, four stack arguments, `ret 0x10`.
//
// The SEH frame is the usual MSVC bookkeeping for the handle below -- it says
// the handle would have to be released if one of the calls threw -- and is not
// reproduced: nothing here throws under -fno-exceptions, and the release the
// original does on its own way out is written plainly at the end.
//
// The handle is a local; the original leaves 0x14 bytes of frame for it and
// 0x00744890 writes as far as +0x08, so the local here is the same 0x14 bytes.
// Its +0x04 is the collection the key resolved to, and everything below is
// skipped when there is none.
//
// The owner carries its own transform at +0x10. When the first argument is set
// it is a second matrix and the subject is placed at the product of the two;
// with no first argument the owner's own transform is used as it stands.
// Sixty-four bytes are written into the product because D3DXMatrixMultiply
// writes a whole matrix, and the original aligns its frame to sixteen for it.
// ---------------------------------------------------------------------------
void NFS_THISCALL VehicleRenderConn_Effect_Fire(void* self, const float* offset,
                                            void* key, void* owner,
                                            void* extra) {
    auto* const effectObject = static_cast<::nfs::world::VehicleEmitterEffect*>(self);
    unsigned char handle[0x14];
    ::nfs::CodeAt<OpenHandleFn>(0x00744890)(handle, key, 0, 0);

    if (At<void*>(handle, 4) != nullptr) {
        void* const subject = ::nfs::render::EmitterSystem::Current().CreateGroup(
            static_cast<::nfs::attrib::Collection*>(At<void*>(handle, 4)),
            0x10c00000u);
        if (subject != nullptr) {
            At<void*>(subject, 0x68) = owner;
            reinterpret_cast<::nfs::render::EmitterGroup*>(subject)->MakeOneShot(1);
            At<unsigned>(subject, 0x18) |= 1u;

            const float* const own = effectObject->localTransform;
            if (offset != nullptr) {
                alignas(16) float placed[16];
                ::nfs::Named<::nfs::world::eMulMatrixFn>(&::nfs::world::eMulMatrix)(placed, own,
                                                            offset);
                reinterpret_cast<::nfs::render::EmitterGroup*>(subject)->SetTransform(placed);
            } else {
                reinterpret_cast<::nfs::render::EmitterGroup*>(subject)->SetTransform(own);
            }

            if (extra != nullptr) {
                reinterpret_cast<::nfs::render::EmitterGroup*>(subject)
                    ->SetInheritedVelocity(static_cast<const float*>(extra));
            }
        }
    }

    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00744980, nfs::attrib::VehicleRenderConn_Effect_Fire);
NFS_DIAGNOSTIC_CODE(0x00744980, nfs::attrib::VehicleRenderConn_Effect_Fire);

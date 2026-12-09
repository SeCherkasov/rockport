#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "platform/render.h"
#include "game/render/scene/scene_view.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
}  // namespace nfs::render
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str

// Bodies of zPlatform.obj that have no file of their own yet.

// Effect parameter upload for a screen pass (zPlatform.obj).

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

using StringHash6c58c0Fn = unsigned(const char* text);
using TextureInfo6c58c0Fn = void*(unsigned hash, int first, int second);
// ID3DXEffect +0xD0 SetTexture, +0x98 SetMatrix, +0x78 SetFloat;
// IDirect3DDevice9 +0xE4 SetRenderState. COM: the object is the first
// stack word, the callee pops.
// 0x007E7D5E -- `jmp ds:0x008904B0`, D3DXMatrixMultiply, stdcall.
using Multiply6c58c0Fn = void* NFS_STDCALL(void* out, const void* first,
                                           const void* second);

constexpr auto kEffect = NFS_DATA_LOCATION(bss_00982C80);
constexpr auto kScale = NFS_DATA_LOCATION(sharedUnsignedByteMaximum);

// 0x007C4B80 is the CRT's _ftol: the argument arrives on the x87 stack
// and the answer leaves in edx:eax. The original feeds it the unrounded
// product `fld ds:X; fmul ds:0x00899DD8` (0x006C5A42..0x006C5A56), so the
// product is formed on the register stack here as well.
int ScaledTruncate6c58c0(unsigned address) {
    int low;
    void (*const target)() = ::nfs::math::LoadX87TruncationEntry();
    __asm__ volatile("flds %1\n\t"
                     "fmuls %2\n\t"
                     "call *%3"
                     : "=a"(low)
                     : "m"(Global<float>(address)), "m"(Global<float>(NFS_LOCATION_ADDRESS(kScale))),
                       "r"(target)
                     : "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return low;
}

void* Fx6c58c0() {
    return At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kEffect)), 0x48);
}

unsigned Handle6c58c0(unsigned offset) {
    return At<unsigned>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kEffect)), 0x44), offset);
}

// 0x006C58CC..0x006C594A, written twice in the original (again from
// 0x006C5A9A): the named texture and two global textures go to handles
// +0x7F4, +0x7A4 and +0xAEC.
void BindTextures6c58c0() {
    const unsigned hash = ::nfs::Named<StringHash6c58c0Fn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008AF2AC)));
    void* const info =
        ::nfs::Named<TextureInfo6c58c0Fn>(&::nfs::render::GetTextureInfo_503400)(hash, 1, 0);
    const unsigned texture = At<unsigned>(*static_cast<void**>(info), 0x18);
    void* fx = Fx6c58c0();
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(Handle6c58c0(0x7f4))), reinterpret_cast<void*>(texture));
    fx = Fx6c58c0();
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(Handle6c58c0(0x7a4))), reinterpret_cast<void*>(Global<unsigned>(NFS_AT(bss_0093D068))));
    fx = Fx6c58c0();
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(Handle6c58c0(0xaec))),
        RoadReflectionTargets::Slots().primaryTexture);
}

}  // namespace

// 0x006C58C0, 641 bytes. Binds three textures to the current effect. When
// the byte at +0x40 is clear it also uploads a texture matrix (scale 0.5,
// -0.5, bias 0.5, 0.5, multiplied by the view slot 0x009195E0 +
// [0x00982A20]+4 * 0x70 when that slot address is not zero, the third
// column then replaced by the fourth) to handle +0xAC4, and sets the
// texture factor (D3DRS 0x3C) from the colour at 0x008FAE88..0x008FAE90
// scaled by 0x00899DD8; when set, it binds the textures a second time and
// sets the float 0.1 at handle +0xB14. thiscall, bare `ret`.
void NFS_THISCALL Bind_6c58c0(void* self) {
    BindTextures6c58c0();
    if (At<unsigned char>(self, 0x40) != 0) {
        BindTextures6c58c0();
        void* const fx = Fx6c58c0();
        ::nfs::platform::render::MaterialSetFloat(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(Handle6c58c0(0xb14))), 0.1f);
        return;
    }

    alignas(16) unsigned matrix[16];
    matrix[0] = 0x3f000000u;
    matrix[1] = 0u;
    matrix[2] = 0u;
    matrix[3] = 0u;
    matrix[4] = 0u;
    matrix[5] = 0xbf000000u;
    matrix[6] = 0u;
    matrix[7] = 0u;
    matrix[8] = 0u;
    matrix[9] = 0u;
    matrix[10] = 0x3f800000u;
    matrix[11] = 0u;
    matrix[12] = 0x3f000000u;
    matrix[13] = 0x3f000000u;
    matrix[14] = 0u;
    matrix[15] = 0x3f800000u;
    // 0x006C59E1..0x006C59EC: the slot address itself is tested for zero.
    SceneView* const slot = SceneViewRegistry::Get(At<unsigned>(NFS_OBJ(bss_00982A20), 0x4));
    if (slot != nullptr) {
        void* const view = slot->platform;
        ::nfs::Named<Multiply6c58c0Fn>(&::nfs::render::MatrixMultiply_7e7d5e)(
            matrix, &At<unsigned char>(view, 0x40), matrix);
        matrix[2] = matrix[3];
        matrix[6] = matrix[7];
        matrix[10] = matrix[11];
        matrix[14] = matrix[15];
        void* const fx = Fx6c58c0();
        ::nfs::platform::render::MaterialSetMatrix(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(Handle6c58c0(0xac4))), matrix);
    }

    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    unsigned colour =
        static_cast<unsigned>(ScaledTruncate6c58c0(NFS_AT(data_008FAE88)));
    colour = (colour << 8) |
             static_cast<unsigned>(ScaledTruncate6c58c0(NFS_AT(data_008FAE8C)));
    colour = (colour << 8) |
             static_cast<unsigned>(ScaledTruncate6c58c0(NFS_AT(data_008FAE8C, __builtin_offsetof(::nfs::copy::Data_008FAE8C, field_04))));
    ::nfs::platform::render::SetSurfaceTint(device, colour);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c58c0, nfs::render::Bind_6c58c0);
NFS_DIAGNOSTIC_CODE(0x006c58c0, nfs::render::Bind_6c58c0);

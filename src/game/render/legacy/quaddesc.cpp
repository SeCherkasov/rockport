#include "platform/render/materials.h"
#include "platform/render.h"
#include "game/render/shaders/shader_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep12 {
}  // namespace nfs::sweep12

// Quad, zSim.obj.

// zSim.obj: a rotated screen quad drawn through the current effect.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using Bind6d1f90Fn = void(void* texture, unsigned stage);

// One vertex as the original lays it in its frame: position, w, u, v.
struct Vertex6d1f90 {
    float x;
    float y;
    unsigned z;
    unsigned w;
    unsigned u;
    unsigned v;
};

// The words of the description that are only moved, never computed.
unsigned Word6d1f90(void* base, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<unsigned char*>(base) + offset, 4);
    return word;
}

}  // namespace

// 0x006D1F90, 290 bytes. The description holds the centre (+0x0, +0x4),
// the depth +0x8, w +0x10, the texture coordinates +0x14/+0x18 and
// +0x1C/+0x20, and the two half axes +0x30 and +0x44. The four corners
// (centre -/+ the axes, turning as a fan) are drawn with DrawPrimitiveUP
// (triangle fan, 2, stride 0x18) after the texture is bound (0x006C6CC0,
// stage 0) and between CommitChanges/BeginPass(0) and EndPass of the
// effect at +0x48 of 0x0093DE9C. Stdcall, three stack words (the third
// unread), `ret 0xc`.
void NFS_STDCALL Quad_6d1f90(void* quad, void* texture, unsigned unused) {
    (void)unused;
    const float cx = At<float>(quad, 0x0);
    const float cy = At<float>(quad, 0x4);
    const float ax = At<float>(quad, 0x30);
    const float ay = At<float>(quad, 0x44);
    const unsigned z = Word6d1f90(quad, 0x8);
    const unsigned w = Word6d1f90(quad, 0x10);
    const unsigned u0 = Word6d1f90(quad, 0x14);
    const unsigned v0 = Word6d1f90(quad, 0x18);
    const unsigned u1 = Word6d1f90(quad, 0x1c);
    const unsigned v1 = Word6d1f90(quad, 0x20);

    Vertex6d1f90 corners[4];
    corners[0] = {cx - ax, cy - ay, z, w, u0, v0};
    corners[1] = {cx + ay, cy - ax, z, w, u1, v0};
    corners[2] = {cx + ax, cy + ay, z, w, u1, v1};
    corners[3] = {cx - ay, cy + ax, z, w, u0, v1};

    ::nfs::CodeAt<Bind6d1f90Fn>(0x006c6cc0u)(texture, 0u);
    void* fx = At<void*>(ShaderRegistry::Read(9), 0x48);
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
    fx = At<void*>(ShaderRegistry::Read(9), 0x48);
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), 0u);
    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SubmitVertices(device, ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, corners, 0x18u);
    fx = At<void*>(ShaderRegistry::Read(9), 0x48);
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d1f90, nfs::render::Quad_6d1f90);
NFS_DIAGNOSTIC_CODE(0x006d1f90, nfs::render::Quad_6d1f90);

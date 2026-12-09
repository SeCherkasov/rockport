#include "platform/render/materials.h"
#include "game/render/device/render_state.h"
#include "game/render/scene/frame_matrices.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep12 {
void IncrementCounter_c6ed0();
}  // namespace nfs::sweep12

// DrawRecordQuad, zSim.obj.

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

// 0x00982BDC -- the Direct3D device.
constexpr auto kDevice = NFS_DATA_LOCATION(bss_00982BDC);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006D1A40, 529 bytes, cdecl, three stack words, plain `ret`. Two callers,
// 0x006BE6E0 and 0x006BE750.
//
// Draws two triangles straight off the stack. The record in the first argument
// carries four corners: three words of position at +0x00 and a step of 0x10, a
// pair of texture words at +0x40 and a step of 8, and four bytes of colour at
// +0x80 and a step of 4. They go into four vertices of 0x20 bytes each, six
// words of each vertex written and the last two left alone -- the original
// leaves them alone too, and the stride it hands Direct3D is 0x20 all the
// same.
//
// The colour is packed the way the original packs it and not in the order the
// bytes lie: the fourth byte goes to the top, then the first, the second and
// the third.
//
// The third argument stands in for 0x00987AB0 when it is null. The second, when
// it is not null, goes to 0x006C6CC0 with a nought behind it.
void DrawRecordQuad_6d1a40(void* record, void* second, void* third) {
    if (third == nullptr) {
        third = DefaultWorldTransform();
    }

    unsigned char vertices[0x80];
    for (unsigned corner = 0; corner < 4u; ++corner) {
        unsigned char* const vertex = vertices + corner * 0x20u;
        At<unsigned>(vertex, 0x00) = At<unsigned>(record, 0x00 + corner * 0x10u);
        At<unsigned>(vertex, 0x04) = At<unsigned>(record, 0x04 + corner * 0x10u);
        At<unsigned>(vertex, 0x08) = At<unsigned>(record, 0x08 + corner * 0x10u);

        const unsigned char* const colour =
            &At<unsigned char>(record, 0x80 + corner * 4u);
        At<unsigned>(vertex, 0x0c) =
            (static_cast<unsigned>(colour[3]) << 24) |
            (static_cast<unsigned>(colour[0]) << 16) |
            (static_cast<unsigned>(colour[1]) << 8) | colour[2];

        At<unsigned>(vertex, 0x10) = At<unsigned>(record, 0x40 + corner * 8u);
        At<unsigned>(vertex, 0x14) = At<unsigned>(record, 0x44 + corner * 8u);
    }

    if (second != nullptr) {
        ::nfs::CodeAt<void(void*, int)>(0x006c6cc0u)(second, 0);
    }

    FrameMatrices::Publish(
        third, At<unsigned>(NFS_OBJ(bss_00982A20), 0x4));

    if (void* const pending = Global<void*>(NFS_AT(bss_00982BC4))) {
        void* const renderer = NFS_OBJ(bss_00982C80);
        void* const effect = At<void*>(renderer, 0x48);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(At<void*>(At<void*>(renderer, 0x44), 0x2a4)), pending);
    }

    if (Global<unsigned char>(NFS_AT(data_008F9358)) != 0) {
        void* renderer = NFS_OBJ(bss_00982C80);
        void* effect = At<void*>(renderer, 0x48);
        ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(effect));

        renderer = NFS_OBJ(bss_00982C80);
        ::nfs::render::RenderState::ForgetVertexBuffer();
        effect = At<void*>(renderer, 0x48);
        ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(effect), 0u);

        void* const device = Global<void*>(NFS_LOCATION_ADDRESS(kDevice));
        ::nfs::platform::render::SubmitVertices(device, ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, vertices, 0x20u);

        renderer = NFS_OBJ(bss_00982C80);
        effect = At<void*>(renderer, 0x48);
        ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(effect));
    }

    ::nfs::Named<void()>(&::nfs::sweep12::IncrementCounter_c6ed0)();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d1a40, nfs::render::DrawRecordQuad_6d1a40);
NFS_DIAGNOSTIC_CODE(0x006d1a40, nfs::render::DrawRecordQuad_6d1a40);

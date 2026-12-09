#include "game/render/geometry/quad_buffers.h"
#include "game/render/device/vertex_declarations.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/render.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::render {
namespace {

using VertexElement = platform::render::VertexElement;
using VertexType = platform::render::gpu::VertexAttribute::Type;

void CreateDeclaration(std::span<const VertexElement> elements, unsigned destination) {
    void* const device = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00982BDC));
    platform::render::CreateVertexDeclaration(device, elements,
                                             reinterpret_cast<void**>(destination));
}

}  // namespace

void VertexDeclarations::Create() {
    const VertexElement lit[] = {
        {{0, 0x00, 0, 3, VertexType::Float, false, false}, 0, 0},
        {{0, 0x0c, 1, 3, VertexType::Float, false, false}, 3, 0},
        {{0, 0x18, 2, 4, VertexType::Byte, true, true}, 10, 0},
        {{0, 0x1c, 3, 2, VertexType::Float, false, false}, 5, 0},
    };
    CreateDeclaration(lit, reinterpret_cast<unsigned>(QuadBuffers::DeclarationSlot()));

    const VertexElement transformed[] = {
        {{0, 0x00, 0, 4, VertexType::Float, false, false}, 9, 0},
        {{0, 0x10, 1, 4, VertexType::Byte, true, true}, 10, 0},
        {{0, 0x14, 2, 2, VertexType::Float, false, false}, 5, 0},
    };
    // Read the device again after the first creation callback.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    CreateDeclaration(transformed, NFS_ADDR(transformedVertexDeclaration));
#else
    CreateDeclaration(transformed, 0x0093cc60u);
#endif
}

void BuildVertexDeclarations_6bf3e0() { VertexDeclarations::Create(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006bf3e0, nfs::render::BuildVertexDeclarations_6bf3e0);
NFS_DIAGNOSTIC_CODE(0x006bf3e0, nfs::render::BuildVertexDeclarations_6bf3e0);

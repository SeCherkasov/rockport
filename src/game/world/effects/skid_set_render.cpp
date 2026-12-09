#include "game/world/effects/skid_set.h"
#include "game/render/scene/frame_matrices.h"
#include "game/math/geometry/skidsegment.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void*);
using Reset_6c0a30Fn = void* NFS_THISCALL(void*);
}

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006C0A30 -- bare `ret`, nothing on the stack, the shape in ecx. It leaves
// the four colours at +0x80..+0x8F as 0x80808080 and the byte at +0x90 clear.
using BuildShapeFn = void* NFS_THISCALL (void* shape);

// 0x006BE750 -- `ret 0x14`, five stack arguments.
using EmitFn = void NFS_THISCALL(void* owner, void* shape, void* texture,
                                 void* mode, int fourth, int fifth);

// The table of textures the object indexes with its word at +0x30.
void* const* TextureTable() {
    return reinterpret_cast<void* const*>(NFS_AT(bss_009942D8));
}

// `cmp dl,al; jbe` -- the floor is zero and the arithmetic is unsigned.
unsigned char LowerBy(unsigned char value, unsigned char amount) {
    if (amount <= value) {
        return static_cast<unsigned char>(value - amount);
    }
    return 0u;
}

}  // namespace

// Original 0x00722140: ECX storage and owner/lower words, RET 8. Only
// the low byte of lower is read. The aligned shape lives across all quads.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SkidSet::Render(void* self, void* owner,
                                      unsigned char lower) {
    auto* const skidSet = static_cast<::nfs::world::SkidSet*>(self);
    if (TextureTable()[skidSet->field_30] == nullptr) {
        return;
    }

    alignas(16) unsigned char shape[0xa0];
    ::nfs::Named<::nfs::render::Reset_6c0a30Fn>(&::nfs::render::Reset_6c0a30)(shape);

    int index = 0;
    if (skidSet->field_f0 - 1 <= 0) {
        return;
    }

    unsigned char* node = static_cast<unsigned char*>(self) + 0x70u;
    do {
        skidSet->EmitQuad(shape, node, owner, lower);

        ++index;
        node += 0x10u;
    } while (index < skidSet->field_f0 - 1);
}

// Each corner is stored as F32 before its existing byte/color publication.
void SkidSet::EmitQuad(unsigned char* shape, unsigned char* node, void* owner,
                        unsigned char lower) {
    auto* const skidSet = this;
    ::nfs::math::SkidSegment::BuildCorners(
        reinterpret_cast<const ::nfs::math::SkidSegment*>(node),
        reinterpret_cast<float*>(shape + 0x00u),
        reinterpret_cast<float*>(shape + 0x30u));
    ::nfs::math::SkidSegment::BuildCorners(
        reinterpret_cast<const ::nfs::math::SkidSegment*>(node + 0x10u),
        reinterpret_cast<float*>(shape + 0x10u),
        reinterpret_cast<float*>(shape + 0x20u));

    const float lift = Global<const float>(NFS_AT(rdata_008B2774));
    At<float>(shape, 0x08u) = At<float>(shape, 0x08u) + lift;
    At<float>(shape, 0x18u) = At<float>(shape, 0x18u) + lift;
    At<float>(shape, 0x28u) = At<float>(shape, 0x28u) + lift;
    At<float>(shape, 0x38u) = At<float>(shape, 0x38u) + lift;

    const unsigned char firstAlpha = LowerBy(node[0x0fu], lower);
    const unsigned char secondAlpha = LowerBy(node[0x1fu], lower);

    ::nfs::StoreWord(shape, 0x80u, 0x80808080u);
    ::nfs::StoreWord(shape, 0x84u, 0x80808080u);
    ::nfs::StoreWord(shape, 0x88u, 0x80808080u);
    ::nfs::StoreWord(shape, 0x8cu, 0x80808080u);
    shape[0x83u] = firstAlpha;
    shape[0x87u] = secondAlpha;
    shape[0x8bu] = secondAlpha;
    shape[0x8fu] = firstAlpha;

    ::nfs::CodeAt<EmitFn>(0x006be750u)(
        owner, shape, TextureTable()[skidSet->field_30],
        ::nfs::render::DefaultWorldTransform(), 0, 0);

}

}  // namespace nfs::world

NFS_BIND_CODE(0x00722140, nfs::world::SkidSet::Render);
NFS_DIAGNOSTIC_CODE(0x00722140, nfs::world::SkidSet::Render);

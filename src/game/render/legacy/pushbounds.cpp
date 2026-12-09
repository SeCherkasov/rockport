#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformBoundsInPlace(const void* frame, void* lowest, void* highest);
}  // namespace nfs::math
namespace nfs::render {
void NFS_THISCALL Split_4fb8f0(void* self, void* first, void* second);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
}  // namespace nfs::render



// PushBounds, zSim.obj.

namespace nfs::render {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006E5590, 148 bytes. cdecl, two stack words, bare `ret`; the frame is
// aligned to sixteen. Nothing happens unless the byte at 0x00982D0C is set.
// The object's two corners come out of it (0x004FB8F0), the second argument
// is multiplied into the matrix the word at 0x00919650 points at, and the
// corners are carried through the product in place (0x006BE800). The entry
// pushed to 0x00988050 is the second corner followed by the first -- the
// original lays them out in that order at [esp+0x28] (0x006E55DE..0x006E5617).
void PushBounds_6e5590(void* object, const void* matrix) {
    using SplitFn = void NFS_THISCALL(void*, void*, void*);
    using MultiplyFn = void* NFS_STDCALL(void* out, const void* left,
                                         const void* right);
    using BoundsFn = void(const void* frame, void* lowest, void* highest);
    using PushFn = void NFS_THISCALL(void* list, const void* entry);

    if (Global<unsigned char>(NFS_AT(bss_00982D0C)) == 0) {
        return;
    }
    float first[3];
    float second[3];
    alignas(16) float product[16];
    ::nfs::Named<SplitFn>(&::nfs::render::Split_4fb8f0)(object, second, first);
    ::nfs::Named<MultiplyFn>(&::nfs::render::MatrixMultiply_7e7d5e)(product, matrix,
                                           NFS_OBJ(bss_00919650, .field_00));
    ::nfs::Named<BoundsFn>(&::nfs::math::TransformBoundsInPlace)(product, second, first);
    float entry[6];
    entry[0] = second[0];
    entry[1] = second[1];
    entry[2] = second[2];
    entry[3] = first[0];
    entry[4] = first[1];
    entry[5] = first[2];
    ::nfs::CodeAt<PushFn>(0x006e43f0u)(reinterpret_cast<void*>(NFS_AT(bss_00988050)),
                                       entry);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006e5590, nfs::render::PushBounds_6e5590);
NFS_DIAGNOSTIC_CODE(0x006e5590, nfs::render::PushBounds_6e5590);

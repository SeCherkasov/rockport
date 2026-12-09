#include "game/anim/skeleton/skeleton_pose.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"




// PoseTransposed, zEAXSound.obj.

// The posed bones of a skeleton composed in place with their bind matrices
// and transposed.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Compose4a8370Fn = void(void* out, const void* left, const void* right);

// One off-diagonal pair of the transpose: the upper word goes down through
// the coprocessor (`fld`/`fstp`, which quiets a signalling NaN), the lower
// word goes up with `mov`, read before the store over it.
void Swap4a8370(unsigned char* matrix, unsigned upper, unsigned lower) {
    const unsigned old = At<unsigned>(matrix, lower);
    __asm__ volatile("flds %1\n\t"
                     "fstps %0"
                     : "=m"(At<float>(matrix, lower))
                     : "m"(At<float>(matrix, upper))
                     : "memory");
    At<unsigned>(matrix, upper) = old;
}

// Bone `index`: its matrix is composed with the bind matrix of its
// 0x70-byte node at +0x40 through the pointer at 0x008EE51C (cdecl: out,
// left, right; out and left the same) and transposed in place.
void Bone4a8370(void* self, unsigned char* matrices, int index) {
    unsigned char* const matrix = matrices + index * 0x40;
    Global<Compose4a8370Fn*>(NFS_AT(data_008EE51C))(
        matrix, matrix,
        static_cast<unsigned char*>(self) + 0x40 + index * 0x70);
    Swap4a8370(matrix, 0x04, 0x10);
    Swap4a8370(matrix, 0x08, 0x20);
    Swap4a8370(matrix, 0x0c, 0x30);
    Swap4a8370(matrix, 0x18, 0x24);
    Swap4a8370(matrix, 0x1c, 0x34);
    Swap4a8370(matrix, 0x2c, 0x38);
}

}  // namespace

// 0x004A8370, 309 bytes. Poses every bone from the records (0x0049FCF0,
// `ret 0xC`, always without a mask), then for each of the +0x08 bones (read
// before the pose) composes its matrix with its bind matrix and transposes
// it. With a bit mask only the bones whose bit is set are composed;
// without one, all. thiscall, three stack words, `ret 0xc`.
void NFS_THISCALL PoseTransposed_4a8370(void* self, unsigned char* records,
                                        unsigned char* matrices,
                                        const unsigned* mask) {
    const int count = At<int>(self, 0x8);
    SkeletonPose::PoseKeyedEntry(self, records, matrices, nullptr);
    if (mask != nullptr) {
        for (int index = 0; index < count; ++index) {
            if ((mask[index >> 5] & (1u << (index & 0x1f))) != 0) {
                Bone4a8370(self, matrices, index);
            }
        }
        return;
    }
    for (int index = 0; index < count; ++index) {
        Bone4a8370(self, matrices, index);
    }
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a8370, nfs::anim::PoseTransposed_4a8370);
NFS_DIAGNOSTIC_CODE(0x004a8370, nfs::anim::PoseTransposed_4a8370);

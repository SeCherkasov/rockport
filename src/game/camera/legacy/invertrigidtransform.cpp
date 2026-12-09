#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::camera {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// D3DXMatrixMultiply(out, left, right) and D3DXVec4Transform(out, vector,
// matrix), reached through the image's own thunks so that the call goes where
// the original's went.
using MatrixMultiplyFn = void* NFS_STDCALL(void*, const void*, const void*);

constexpr unsigned kMatrixMultiply = 0x007e7d5eu;

// The identity as sixteen words, written out rather than looped: at -O3 any
// loop over this turns into a memset, and the original makes no call there.
void WriteIdentity(void* matrix) {
    At<unsigned>(matrix, 0x00) = 0x3f800000u;
    At<unsigned>(matrix, 0x04) = 0u;
    At<unsigned>(matrix, 0x08) = 0u;
    At<unsigned>(matrix, 0x0c) = 0u;
    At<unsigned>(matrix, 0x10) = 0u;
    At<unsigned>(matrix, 0x14) = 0x3f800000u;
    At<unsigned>(matrix, 0x18) = 0u;
    At<unsigned>(matrix, 0x1c) = 0u;
    At<unsigned>(matrix, 0x20) = 0u;
    At<unsigned>(matrix, 0x24) = 0u;
    At<unsigned>(matrix, 0x28) = 0x3f800000u;
    At<unsigned>(matrix, 0x2c) = 0u;
    At<unsigned>(matrix, 0x30) = 0u;
    At<unsigned>(matrix, 0x34) = 0u;
    At<unsigned>(matrix, 0x38) = 0u;
    At<unsigned>(matrix, 0x3c) = 0x3f800000u;
}

}  // namespace

// 0x006BDE60. The inverse of a rigid transform, assembled as the product of
// two matrices rather than solved: the transpose of the three-by-three, and a
// translation by the negated last row. Seventeen callers, and the answer they
// read is the destination -- the original puts it back in eax by hand after
// the import has already left it there.
void* InvertRigidTransform_6bde60(void* result, const void* source) {
    alignas(16) unsigned char transposed[0x40];
    alignas(16) unsigned char untranslated[0x40];

    At<unsigned>(transposed, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(transposed, 0x04) = At<unsigned>(source, 0x10);
    At<unsigned>(transposed, 0x08) = At<unsigned>(source, 0x20);
    At<unsigned>(transposed, 0x0c) = 0u;
    At<unsigned>(transposed, 0x10) = At<unsigned>(source, 0x04);
    At<unsigned>(transposed, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(transposed, 0x18) = At<unsigned>(source, 0x24);
    At<unsigned>(transposed, 0x1c) = 0u;
    At<unsigned>(transposed, 0x20) = At<unsigned>(source, 0x08);
    At<unsigned>(transposed, 0x24) = At<unsigned>(source, 0x18);
    At<unsigned>(transposed, 0x28) = At<unsigned>(source, 0x28);
    At<unsigned>(transposed, 0x2c) = 0u;
    At<unsigned>(transposed, 0x30) = 0u;
    At<unsigned>(transposed, 0x34) = 0u;
    At<unsigned>(transposed, 0x38) = 0u;
    At<unsigned>(transposed, 0x3c) = 0x3f800000u;

    WriteIdentity(untranslated);
    At<float>(untranslated, 0x30) = -At<float>(source, 0x30);
    At<float>(untranslated, 0x34) = -At<float>(source, 0x34);
    At<float>(untranslated, 0x38) = -At<float>(source, 0x38);

    ::nfs::CodeAt<MatrixMultiplyFn>(kMatrixMultiply)(result, untranslated,
                                                        transposed);
    return result;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x006bde60, nfs::camera::InvertRigidTransform_6bde60);
NFS_DIAGNOSTIC_CODE(0x006bde60, nfs::camera::InvertRigidTransform_6bde60);

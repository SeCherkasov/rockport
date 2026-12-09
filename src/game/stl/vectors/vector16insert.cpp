#include "core/hook.h"
#include "core/original.h"

// InsertN16, InsertOne16, zSim.obj.

namespace nfs::stl {
namespace {

// The same three pointers game/stl/vectors/vector.h names, over an element this file
// does not know the shape of.
struct Vector16 {
    void* allocator;        // +0x00  std::allocator, empty, never read
    unsigned char* first;   // +0x04  _First
    unsigned char* last;    // +0x08  _Last
    unsigned char* end;     // +0x0c  _End
};

}  // namespace

// Compatibility declaration for the remaining single-element wrappers.
void NFS_THISCALL InsertN16_6fa4d0(void* vector, unsigned char* where,
                                 unsigned count, const void* value);

}  // namespace nfs::stl

namespace nfs::stl {
// ---------------------------------------------------------------------------
// 0x006FB640 and 0x006FBB20, 72 bytes each, the same instruction for
// instruction: vector<T>::insert(where, value) over the same sixteen-byte
// element, a thin layer over the range form above. thiscall, `ret 0xC`.
// The index is taken before the call -- nought when there is no buffer or
// no element, a plain `sar 4` otherwise -- and the iterator rebuilt after
// it, because the range form may reallocate. The answer goes through the
// pointer the caller passes, which eax carries back.
unsigned char** NFS_THISCALL InsertOne16_6fb640(void* self,
                                                unsigned char** result,
                                                unsigned char* where,
                                                const void* value) {
    Vector16* const vector = static_cast<Vector16*>(self);
    int index = 0;
    if (vector->first != nullptr &&
        ((vector->last - vector->first) >> 4) != 0) {
        index = static_cast<int>(where - vector->first) >> 4;
    }
    using InsertNFn = void NFS_THISCALL(void* self, unsigned char* where,
                                        unsigned count, const void* value);
    ::nfs::Named<InsertNFn>(&::nfs::stl::InsertN16_6fa4d0)(self, where, 1u, value);
    *result = vector->first + (static_cast<unsigned>(index) << 4);
    return result;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006fb640, nfs::stl::InsertOne16_6fb640);
NFS_DIAGNOSTIC_CODE(0x006fb640, nfs::stl::InsertOne16_6fb640);
NFS_BIND_CODE(0x006fbb20, nfs::stl::InsertOne16_6fb640);
NFS_DIAGNOSTIC_CODE(0x006fbb20, nfs::stl::InsertOne16_6fb640);

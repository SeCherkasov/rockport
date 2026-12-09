#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00712A60, 102 bytes. thiscall, `ret 0xc`: insert of one forty-four-byte
// record into the vector at +0x04 (first) and +0x08 (last). The index of
// `where` is taken before the insert (0x007110B0, thiscall, `ret 0xc`) --
// zero for an empty or absent vector -- and the answer written to `result`
// is the record at that index in the storage as it is afterwards.
void** NFS_THISCALL Insert_712a60(void* self, void** result, void* where,
                                  const void* value) {
    const int first = At<int>(self, 0x4);
    int index = 0;
    if (first != 0 && (At<int>(self, 0x8) - first) / 0x2c != 0) {
        index = (reinterpret_cast<int>(where) - first) / 0x2c;
    }
    using InsertFn = void NFS_THISCALL(void* self, void* where,
                                       unsigned count, const void* value);
    ::nfs::CodeAt<InsertFn>(0x007110b0u)(self, where, 1u, value);
    *result = At<unsigned char*>(self, 0x4) + index * 0x2c;
    return result;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00712a60, nfs::stl::Insert_712a60);
NFS_DIAGNOSTIC_CODE(0x00712a60, nfs::stl::Insert_712a60);

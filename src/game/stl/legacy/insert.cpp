#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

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

// 0x00439840, 106 bytes. Vector insert of one 0x1C-byte record (begin +0x4,
// end +0x8): the index of the position is taken first (0 when the storage
// is null or empty; signed division by 0x1C), the insert goes through
// 0x00437210 (thiscall, `ret 0xc`: position, 1, value), and the answer
// word *result is the reread begin plus the index. Answers result.
// Thiscall, `ret 0xc`.
using Insert439840Fn = void NFS_THISCALL(void* self, unsigned char* where,
                                         unsigned count, const void* value);

unsigned char** NFS_THISCALL Insert_439840(void* self, unsigned char** result,
                                           unsigned char* where,
                                           const void* value) {
    unsigned char* const begin = At<unsigned char*>(self, 0x4);
    int index = 0;
    if (begin != nullptr &&
        static_cast<int>(At<unsigned char*>(self, 0x8) - begin) / 0x1c != 0) {
        index = static_cast<int>(where - begin) / 0x1c;
    }
    ::nfs::CodeAt<Insert439840Fn>(0x00437210u)(self, where, 1u, value);
    *result = At<unsigned char*>(self, 0x4) + index * 0x1c;
    return result;
}

// 0x0043C6B0, 136 bytes. Vector push_back of one 0x1C-byte record (begin
// +0x4, end +0x8, capacity end +0xC): with storage and the size (signed
// division by 0x1C) below the capacity (unsigned `jae` at 0x0043C6F6),
// the record is copied to the end (0x0041DD40, cdecl; the original pushes
// end, 1, value, self, value) and the end moves by 0x1C; otherwise the
// insert 0x00439840 at the end (thiscall, `ret 0xc`) does it, with the
// answer written into the argument slot and dropped. Thiscall, `ret 0x4`.
using Push43c6b0CopyFn = void(unsigned char* end, unsigned count,
                              const void* value, void* self,
                              const void* again);
using Push43c6b0InsertFn = void* NFS_THISCALL(void* self, void* result,
                                              unsigned char* where,
                                              const void* value);

void NFS_THISCALL PushBack_43c6b0(void* self, const void* value) {
    unsigned char* const begin = At<unsigned char*>(self, 0x4);
    unsigned size = 0;
    if (begin != nullptr) {
        size = static_cast<unsigned>(
            static_cast<int>(At<unsigned char*>(self, 0x8) - begin) / 0x1c);
    }
    if (begin != nullptr &&
        size < static_cast<unsigned>(
                   static_cast<int>(At<unsigned char*>(self, 0xc) - begin) /
                   0x1c)) {
        unsigned char* const end = At<unsigned char*>(self, 0x8);
        ::nfs::CodeAt<Push43c6b0CopyFn>(0x0041dd40u)(end, 1u, value, self,
                                                     value);
        At<unsigned char*>(self, 0x8) = end + 0x1c;
        return;
    }
    unsigned char* answer;
    ::nfs::CodeAt<Push43c6b0InsertFn>(0x00439840u)(
        self, &answer, At<unsigned char*>(self, 0x8), value);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00439840, nfs::stl::Insert_439840);
NFS_DIAGNOSTIC_CODE(0x00439840, nfs::stl::Insert_439840);
NFS_BIND_CODE(0x0043c6b0, nfs::stl::PushBack_43c6b0);
NFS_DIAGNOSTIC_CODE(0x0043c6b0, nfs::stl::PushBack_43c6b0);

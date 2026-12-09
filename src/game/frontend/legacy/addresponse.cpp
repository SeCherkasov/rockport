#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL SetCount_5bb370(void* self, unsigned count);
}  // namespace nfs::frontend



// AddResponse, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BB4E0, 54 bytes. Appends a response: the count (+0x10) grows by one
// through FEMessageResponse::SetCount (0x005BB370, thiscall, `ret 0x4`),
// the new 12-byte record of +0x14 gets the first argument as its first
// word and the second through FEResponse::SetParam (0x005B6DF0, thiscall,
// `ret 0x4`). Answers the record's index. thiscall, `ret 0x8`.
using Word5bb4e0Fn = void NFS_THISCALL(void* self, unsigned word);

unsigned NFS_THISCALL AddResponse_5bb4e0(void* self, unsigned id,
                                         unsigned param) {
    const unsigned index = At<unsigned>(self, 0x10);
    ::nfs::Named<Word5bb4e0Fn>(&::nfs::frontend::SetCount_5bb370)(self, index + 1);
    At<unsigned>(At<void*>(self, 0x14), index * 12) = id;
    void* const record =
        static_cast<unsigned char*>(At<void*>(self, 0x14)) + index * 12;
    ::nfs::CodeAt<Word5bb4e0Fn>(0x005b6df0u)(record, param);
    return index;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bb4e0, nfs::frontend::AddResponse_5bb4e0);
NFS_DIAGNOSTIC_CODE(0x005bb4e0, nfs::frontend::AddResponse_5bb4e0);

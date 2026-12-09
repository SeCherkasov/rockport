#include "game/net/link/reporting_runtime.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* NFS_THISCALL Entry_78c380(void* self, int index);
}  // namespace nfs::net
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



namespace nfs::net {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0079F340, 30 bytes. Takes entry 0 of the singleton (0x0079F090, cdecl,
// no words; 0x0078C380, thiscall, ret 0x4), stores it at 0x009B4218 and 2
// at 0x009B41FC. eax keeps the entry. cdecl, `ret`.
using Singleton79f340Fn = void*();
using Entry79f340Fn = void* NFS_THISCALL(void* self, int index);

void* SelectFirst_79f340() {
    void* const owner = ::nfs::net::ReportingRuntime::Global();
    void* const entry = ::nfs::Named<Entry79f340Fn>(&::nfs::net::Entry_78c380)(owner, 0);
    NFS_OBJ(bss_009B4218) = entry;
    NFS_OBJ(bss_009B41FC) = 2;
    return entry;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f340, nfs::net::SelectFirst_79f340);
NFS_DIAGNOSTIC_CODE(0x0079f340, nfs::net::SelectFirst_79f340);

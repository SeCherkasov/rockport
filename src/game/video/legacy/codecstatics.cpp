#include "core/field.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// A static object whose teardown puts the table 0x008C27A0 back into its
// first word -- the table video/codecslots.cpp stores (0x007F9A44).

namespace nfs::video {
namespace {


}  // namespace

// 0x0088DED3, 12 bytes. Registers the teardown 0x0088F26D and nothing
// else. Cdecl, bare `ret`, answers atexit's word.
int Initialise_88ded3() {
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088f26du));
}

// 0x0088F26D, 11 bytes. The teardown: the table 0x008C27A0 into the first
// word of 0x00909E50. Cdecl, bare `ret`.
void ResetTable_88f26d() {
    ::nfs::StoreWordAt(NFS_AT(data_00909E50), NFS_AT(rdata_008C279C, __builtin_offsetof(::nfs::copy::Rdata_008C279C, field_04)));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0088ded3, nfs::video::Initialise_88ded3);
NFS_DIAGNOSTIC_CODE(0x0088ded3, nfs::video::Initialise_88ded3);
NFS_BIND_CODE(0x0088f26d, nfs::video::ResetTable_88f26d);
NFS_DIAGNOSTIC_CODE(0x0088f26d, nfs::video::ResetTable_88f26d);

#include "core/opaque.h"
#include "core/hook.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/attrib/keys/nameindex.h"
#include "game/message/original_data/objects.h"



// A static initialiser of the object at 0x009203C8, which
// message/builders.cpp (0x00626CF0) and message/trackedvalues.cpp
// (0x006479D0) read.

namespace nfs::memory { void NFS_THISCALL ReleaseBlock_5d0560(void* self); }
namespace nfs::message {
namespace {


}  // namespace

// 0x00886940, 27 bytes. 0x009203C8 built from the table 0x008F6728
// through 0x005D2AC0, teardown 0x0088E5D0 registered. Cdecl, bare `ret`,
// answers atexit's word.
int Initialise_886940() {
    ::nfs::attrib::NameIndex::BuildSortedCopies(
        reinterpret_cast<::nfs::attrib::NameIndex*>(NFS_AT(bss_009203C8)),
        reinterpret_cast<::nfs::copy::Data_008F6728_Row*>(
            NFS_AT(data_008F6728)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        [] { memory::ReleaseBlock_5d0560(OpaqueAt<void>(NFS_AT(bss_009203C8))); });
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00886940, nfs::message::Initialise_886940);
NFS_DIAGNOSTIC_CODE(0x00886940, nfs::message::Initialise_886940);

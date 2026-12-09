#pragma once

#include "core/original.h"

namespace nfs::copy { struct Bss_0091CBE0; }

namespace nfs::net {
// The existing filter/settings record remains the authoritative binary storage.
class SessionSettings final {
public:
    using Storage = ::nfs::copy::Bss_0091CBE0;

    static Storage& Global();
    static Storage* NFS_THISCALL Construct(Storage* storage,
        unsigned unk_00, unsigned unk_04, unsigned unk_08, unsigned unk_0c,
        unsigned unk_10, unsigned unk_2c, unsigned unk_14);
    // Writable storage needs only the witnessed 0x31 bytes, including its name.
    static void* NFS_THISCALL ConstructNamed(void* storage, unsigned unk_00,
        const char* name);
    static int InitializeGlobal();
    static void ShutdownGlobal();
};
} // namespace nfs::net

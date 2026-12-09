#include "game/net/sessions/session_settings.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include <cstddef>
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
char* CopyN(char* destination, const char* source, unsigned count);
}

namespace nfs::net {
namespace {
template <class T>
volatile T& Field(void* storage, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(
        static_cast<unsigned char*>(storage) + offset);
}
} // namespace

SessionSettings::Storage& SessionSettings::Global() {
    return *reinterpret_cast<Storage*>(NFS_AT(bss_0091CBE0));
}

SessionSettings::Storage* NFS_THISCALL SessionSettings::Construct(Storage* storage,
    unsigned unk_00, unsigned unk_04, unsigned unk_08, unsigned unk_0c,
    unsigned unk_10, unsigned unk_2c, unsigned unk_14) {
    volatile Storage& record = *storage;
    record.field_00_bits = unk_00;
    record.field_04_bits = unk_04;
    record.field_08_bits = unk_08;
    record.field_0C_bits = unk_0c;
    record.field_10_bits = unk_10;
    // Preserve the native out-of-offset order and the final two byte clears.
    record.field_2C_bits = unk_2c;
    record.field_14_bits = unk_14;
    record.field_18 = 0;
    record.field_30 = 0;
    return storage;
}

void* NFS_THISCALL SessionSettings::ConstructNamed(void* storage, unsigned unk_00,
    const char* name) {
    // Initialize the same settings layout without requiring trailing padding.
    Field<unsigned>(storage, offsetof(Storage, field_00_bits)) = unk_00;
    Field<unsigned>(storage, offsetof(Storage, field_08_bits)) = 2u;
    Field<unsigned>(storage, offsetof(Storage, field_0C_bits)) = 2u;
    Field<unsigned>(storage, offsetof(Storage, field_10_bits)) = 2u;
    Field<unsigned>(storage, offsetof(Storage, field_14_bits)) = 2u;
    Field<unsigned>(storage, offsetof(Storage, field_04_bits)) = 11u;
    Field<unsigned>(storage, offsetof(Storage, field_2C_bits)) = 6u;
    Field<unsigned char>(storage, offsetof(Storage, field_30)) = 0;

    // Clear the 17-byte name before reading any source bytes, including overlap.
    char* const destination = static_cast<char*>(storage) + offsetof(Storage, field_18);
    Field<unsigned>(destination, 0x00) = 0;
    Field<unsigned>(destination, 0x04) = 0;
    Field<unsigned>(destination, 0x08) = 0;
    Field<unsigned>(destination, 0x0c) = 0;
    Field<unsigned char>(destination, 0x10) = 0;
    ::nfs::str::CopyN(destination, name, 0x10u);
    return storage;
}

int SessionSettings::InitializeGlobal() {
    Construct(&Global(), 1000u, 11u, 2u, 2u, 2u, 6u, 2u);
    return runtime::ExitRegistry::RegisterCallback(&ShutdownGlobal) != nullptr ? 0 : -1;
}

// The original shutdown is a bare RET; its exit-registration seat is retained.
void SessionSettings::ShutdownGlobal() {}
} // namespace nfs::net

NFS_BIND_CODE(0x0078bc20, nfs::net::SessionSettings::Construct);
NFS_DIAGNOSTIC_CODE(0x0078bc20, nfs::net::SessionSettings::Construct);
NFS_BIND_CODE(0x008863c0, nfs::net::SessionSettings::InitializeGlobal);
NFS_DIAGNOSTIC_CODE(0x008863c0, nfs::net::SessionSettings::InitializeGlobal);
NFS_BIND_CODE(0x0088e490, nfs::net::SessionSettings::ShutdownGlobal);
NFS_DIAGNOSTIC_CODE(0x0088e490, nfs::net::SessionSettings::ShutdownGlobal);

NFS_BIND_CODE(0x0078bc60, nfs::net::SessionSettings::ConstructNamed);
NFS_DIAGNOSTIC_CODE(0x0078bc60, nfs::net::SessionSettings::ConstructNamed);

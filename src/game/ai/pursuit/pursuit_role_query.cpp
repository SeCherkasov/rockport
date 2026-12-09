#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/ai/pursuit/pursuit_status.h"
#include "game/sim/registered_interface.h"
#include "core/hook.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
} // namespace

unsigned NFS_STDCALL AIVehiclePursuit::SubjectHasPursuitRole(void* subject) {
    void* const registry = static_cast<sim::RegisteredInterface*>(subject)->registry;
    void* const pursuit = stl::SortedFindValue8(registry,
        CodeAddress(static_cast<unsigned>(sim::RegisteredInterface::Kind::PursuitAI)));
    if (pursuit == nullptr) return 0u;

    const volatile pursuit_status::RoleTable& table =
        **reinterpret_cast<const volatile pursuit_status::RoleTable* const volatile*>(pursuit);
    const volatile Word* const record = static_cast<const volatile Word*>(table.role(pursuit));
    const unsigned role = *record;
    // Native SETNE changes only AL of the returned record pointer.
    return (reinterpret_cast<unsigned>(record) & 0xffffff00u) | unsigned(role != 0u);
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00410d60, nfs::ai::AIVehiclePursuit::SubjectHasPursuitRole);
NFS_DIAGNOSTIC_CODE(0x00410d60, nfs::ai::AIVehiclePursuit::SubjectHasPursuitRole);

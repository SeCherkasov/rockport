#include "core/original_data/shared/easter_eggs_and_average_dispatch.h"
#include "game/runtime/exit_registry.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/eastereggs.h"

// EasterEggs, zMisc.obj.

namespace nfs::frontend {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace {

// Retail 0x652F89 publishes this array; 0x652FB0 and 0x65C410 step by 0x34.
constinit EasterEggCode easterEggCodes[] = {
    {"burgerking", 3, 0, 0, 0, 0, 1, 1, 0},
    {"castrol", 4, 0, 0, 0, 0, 1, 1, 0},
};
static_assert(sizeof(easterEggCodes) == 0x68);
constexpr unsigned kEasterEggCodeCount = sizeof(easterEggCodes) / sizeof(easterEggCodes[0]);

}  // namespace

constinit EasterEggs easterEggState{
    copy::raw::easterEggsBaseDispatch, nullptr, 0, 0, {}, 0,
    easterEggCodes, kEasterEggCodeCount, {}, 0, 0,
};
#endif

// 0x00887030 is in the packed startup table at 0x008EA7DC.
void RestoreEasterEggsBaseTable() {
    CurrentEasterEggs()->dispatchTable = reinterpret_cast<void*>(
        NFS_AT(easterEggsBaseDispatch));
}

int RegisterEasterEggsCleanup() {
    return runtime::ExitRegistry::RegisterAtExit(RestoreEasterEggsBaseTable);
}

// 0x00652FB0. Clear the first byte of every 0x34-byte record whose second byte
// is not set. The count at +0x14 is read again on every turn, as the original
// reads it.
void NFS_THISCALL EasterEggs_ClearNonPersistent(void* self) {
    auto* const easterEggs = static_cast<::nfs::frontend::EasterEggs*>(self);
    for (unsigned index = 0; index < easterEggs->codeCount; ++index) {
        volatile auto& code = easterEggs->codes[index];
        if (code.persistent == 0) {
            code.active = 0;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00652fb0, nfs::frontend::EasterEggs_ClearNonPersistent);
NFS_DIAGNOSTIC_CODE(0x00652fb0, nfs::frontend::EasterEggs_ClearNonPersistent);

NFS_BIND_CODE(0x00887030, nfs::frontend::RegisterEasterEggsCleanup);
NFS_DIAGNOSTIC_CODE(0x00887030, nfs::frontend::RegisterEasterEggsCleanup);
NFS_BIND_CODE(0x0088e760, nfs::frontend::RestoreEasterEggsBaseTable);
NFS_DIAGNOSTIC_CODE(0x0088e760, nfs::frontend::RestoreEasterEggsBaseTable);

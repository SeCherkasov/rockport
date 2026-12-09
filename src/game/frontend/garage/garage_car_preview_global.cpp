#include "game/frontend/garage/garage_car_preview.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
volatile unsigned& GlobalGuard() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BA9D0));
}
}
struct GarageCarPreviewSession::GlobalInitialization {
    bool armed = true;
};

GarageCarPreviewSession& GarageCarPreviewSession::Storage() {
    return *reinterpret_cast<GarageCarPreviewSession*>(NFS_AT(bss_009BA3A0));
}

void GarageCarPreviewSession::InitializeGlobal(void* payload) {
    auto& state = *static_cast<GlobalInitialization*>(payload);
    Storage().Initialize();
    ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAddress<void (*)()>(0x0088f120));
    state.armed = false;
}

void GarageCarPreviewSession::ReleaseFailedGlobal(void* payload) {
    if (static_cast<GlobalInitialization*>(payload)->armed) {
        // Native funclet 8831e0 preserves all other once flags.
        const unsigned guard = GlobalGuard();
        GlobalGuard() = guard & ~1u;
    }
}

GarageCarPreviewSession& GarageCarPreviewSession::Global() {
    const unsigned char firstFlags =
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009BA9D0));
    if ((firstFlags & 1u) == 0) {
        const unsigned guard = GlobalGuard();
        GlobalGuard() = guard | 1u;
        GlobalInitialization state;
        platform::RunWithRuntimeCleanup(InitializeGlobal, ReleaseFailedGlobal, &state);
    }
    return Storage();
}
} // namespace nfs::frontend

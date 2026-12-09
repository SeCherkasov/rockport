#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/onlineloginscreenmanager.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL FindByName_520260(void*, const char*);
}
namespace nfs::str { int CompareNoCase(const char*, const char*); }

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct ManagerReleaseTable {
    using Release = void NFS_THISCALL(void* manager, int flags);
    Release* release;
};
}

// 0x53357B/0x5335E7: three words are pending before the borrowed record is
// published. The engine is loaded afterwards, and QueuePackageSwitch pops 16.
__attribute__((naked, noipa))
void OnlineLoginScreenManager::PublishAndQueue(
    OnlineLoginScreenManager*, LoginScreenFlowDescriptor*, const char*) {
    asm volatile(
        "movl 4(%%esp), %%edx\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 12(%%esp), %%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%eax, 0x158(%%edx)\n\t"
        "movl %%ecx, %%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %%ecx\n\t" // 0x91CADC
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " "nfs_screen_stack_switch" "\n\t" // 0x525940, ret 16
        ".cfi_adjust_cfa_offset -16\n\tret"
        : : : "memory");
}

void OnlineLoginScreenManager::SwitchPackage(const char* package) {
    auto* const selected = static_cast<LoginScreenFlowDescriptor*>(FindByName_520260(this, package));
    PublishAndQueue(this, selected, package);
}

void OnlineLoginScreenManager::ReleaseCurrentManager() {
    void* const manager = NFS_OBJ(bss_0091CA68);
    if (manager != nullptr) {
        auto* const table = *static_cast<ManagerReleaseTable**>(manager);
        table->release(manager, 1);
    }
    // The release callback may replace the holder; the native code still clears it.
    NFS_OBJ(bss_0091CA68) = nullptr;
}

void OnlineLoginScreenManager::FinishPrevious() {
    net::NetworkLinkRuntime::Shutdown(reinterpret_cast<::nfs::net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress()));
    ReleaseCurrentManager();
}

void NFS_THISCALL OnlineLoginScreenManager::MoveNext(OnlineLoginScreenManager* manager) {
    const char* const package = manager->flow->nextPackage(manager);
    if (package == nullptr) {
        return;
    }
    manager->SwitchPackage(package);
    // Queue callbacks may change the stop name: read it only after the switch.
    if (str::CompareNoCase(package, manager->nextStopPackage) == 0) {
        ReleaseCurrentManager();
    }
}

void NFS_THISCALL OnlineLoginScreenManager::MovePrevious(OnlineLoginScreenManager* manager) {
    const char* const package = manager->flow->previousPackage(manager);
    // The previous direction deliberately has no null-name guard.
    manager->SwitchPackage(package);
    if (str::CompareNoCase(package, manager->previousStopPackage) == 0) {
        FinishPrevious();
    }
}

// Retain the established address names for consumers outside this finite slice.
__attribute__((naked, noipa)) void NFS_THISCALL ChangeToNextScreen_533560(void*) {
    asm volatile("jmp %P[body]" : : [body] "i"(&OnlineLoginScreenManager::MoveNext));
}
__attribute__((naked, noipa)) void NFS_THISCALL ChangeToPrevScreen_5335d0(void*) {
    asm volatile("jmp %P[body]" : : [body] "i"(&OnlineLoginScreenManager::MovePrevious));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00533560, nfs::frontend::ChangeToNextScreen_533560);
NFS_DIAGNOSTIC_CODE(0x00533560, nfs::frontend::ChangeToNextScreen_533560);
NFS_BIND_CODE(0x005335d0, nfs::frontend::ChangeToPrevScreen_5335d0);
NFS_DIAGNOSTIC_CODE(0x005335d0, nfs::frontend::ChangeToPrevScreen_5335d0);

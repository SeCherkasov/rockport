#include "game/sim/cinematic_storage.h"
#include "game/race/activities/gameplay_task_handler.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

// Native 6EAAE0: ECX receiver, two stack words, AL result, RET8.
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL GameplayTaskHandler::OnTask(GameplayTaskHandler* handler,
                                            void* kind, void* payload) {
    if (kind != handler->taskKind) {
        return false;
    }
    // Keep the native 0x18-byte object alive through the final manager call.
    alignas(4) unsigned char scratch[0x18];
    DispatchGameplayNotification(scratch);
    attrib::GameplayManager::Current()->UpdateEncoded(
        reinterpret_cast<unsigned>(payload));
    return true;
}

void GameplayTaskHandler::DispatchGameplayNotification(void* scratch) {
    void* const source = *OpaqueAt<void*>(NFS_AT(bss_009885E0));
    void* const stamp = source != nullptr
        ? *reinterpret_cast<void**>(static_cast<unsigned char*>(source) + 0x1c)
        : nullptr;

    using Build = void* NFS_THISCALL(void*, void*, void*);
    void* const built = CodeAt<Build>(0x006eaa90u)(
        scratch, *OpaqueAt<void*>(::nfs::sim::CinematicClockAddress()), stamp);
    using Dispatch = void NFS_THISCALL(void*, unsigned);
    // 6EAB13 pushes the value itself, not an address of a key cell.
    CodeAt<Dispatch>(0x00654af0u)(built, 0x20d60dbfu);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x006eaae0, nfs::race::GameplayTaskHandler::OnTask);
NFS_DIAGNOSTIC_CODE(0x006eaae0, nfs::race::GameplayTaskHandler::OnTask);

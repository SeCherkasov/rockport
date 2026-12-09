#include "game/frontend/online/lobby_chat_dialog.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {

struct LobbyChatDialog::Creation {
    void* const volatile* owner;
    LobbyChatDialog* volatile allocation;
    volatile bool armed;
    LobbyChatDialog* result;

    static void AllocateAndConstruct(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        auto* const storage = static_cast<LobbyChatDialog*>(
            memory::runtime::Allocate(0x1370));
        creation.allocation = storage;
        // Native state zero follows the allocation store, including null.
        creation.armed = true;
        if (storage != nullptr) {
            // Read the original public argument cell only on this path.
            void* const owner = *creation.owner;
            creation.result = LobbyChatDialog::Construct(storage, owner);
        }
        creation.armed = false;
    }

    static void ReleaseUnfinished(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        if (creation.armed) {
            creation.armed = false;
            // Native action870C30 releases only the held allocation via652B40.
            memory::runtime::Release(creation.allocation);
        }
    }
};

LobbyChatDialog* LobbyChatDialog::CreateBorrowed(void* const volatile* owner) {
    Creation creation{owner, nullptr, false, nullptr};
    platform::RunWithRuntimeCleanup(
        Creation::AllocateAndConstruct, Creation::ReleaseUnfinished, &creation);
    return creation.result;
}

// 0x557DC0 cdecl1/full pointer. Borrow the public argument cell through
// allocation; its late address must also be checked in the emitted entry.
LobbyChatDialog* LobbyChatDialog::Create(void* owner) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&owner));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00557dc0, nfs::frontend::LobbyChatDialog::Create);
NFS_DIAGNOSTIC_CODE(0x00557dc0, nfs::frontend::LobbyChatDialog::Create);

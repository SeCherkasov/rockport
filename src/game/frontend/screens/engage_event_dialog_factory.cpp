#include "game/frontend/screens/engage_event_dialog.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {

namespace {
class EngageEventDialogCreation {
public:
    explicit EngageEventDialogCreation(void* const volatile& setup)
        : setup_(setup), storage_(nullptr), armed_(false), result_(nullptr) {}

    void* Run() {
        platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseUnfinished, this);
        return result_;
    }

private:
    static void AllocateAndConstruct(void* payload) {
        auto& creation = *static_cast<EngageEventDialogCreation*>(payload);
        auto* const storage = static_cast<EngageEventDialog*>(
            ::nfs::memory::runtime::Allocate(0x38));
        creation.storage_ = storage;
        // Native credit zero follows the allocation store, including null.
        creation.armed_ = true;
        if (storage != nullptr) {
            // Read the original public setup cell after allocation and credit.
            void* const setup = creation.setup_;
            creation.result_ = EngageEventDialog::Construct(storage, setup);
        }
        // Storage belongs to the caller after a completed construction.
        creation.armed_ = false;
    }

    static void ReleaseUnfinished(void* payload) {
        auto& creation = *static_cast<EngageEventDialogCreation*>(payload);
        if (creation.armed_) {
            creation.armed_ = false;
            // Native action872DE0 uses block-only CRT release652B40.
            ::nfs::memory::runtime::Release(creation.storage_);
        }
    }

    void* const volatile& setup_;
    EngageEventDialog* volatile storage_;
    volatile bool armed_;
    void* result_;
};
}  // namespace

void* EngageEventDialog::CreateBorrowed(void* const volatile& setup) {
    return EngageEventDialogCreation(setup).Run();
}

// 0x0059AB20..0x0059AB7A, 91 bytes; cdecl1, full constructor pointer reply.
// Only the original public argument cell is retained by this ABI front.
void* EngageEventDialog::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059ab20, nfs::frontend::EngageEventDialog::Create);
NFS_DIAGNOSTIC_CODE(0x0059ab20, nfs::frontend::EngageEventDialog::Create);

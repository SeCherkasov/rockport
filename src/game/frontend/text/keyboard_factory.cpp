#include "game/frontend/text/fekeyboard.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
class KeyboardCreation {
public:
    explicit KeyboardCreation(void* const volatile& setup)
        : setup_(setup), storage_(nullptr), armed_(false), result_(nullptr) {}

    void* Run() {
        platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseUnfinished, this);
        return result_;
    }

private:
    static void AllocateAndConstruct(void* payload) {
        auto& creation = *static_cast<KeyboardCreation*>(payload);
        FEKeyboard* const storage = static_cast<FEKeyboard*>(
            ::nfs::memory::runtime::Allocate(0x354));
        creation.storage_ = storage;
        // Native state0 follows the allocation store even when it is null.
        creation.armed_ = true;
        if (storage != nullptr) {
            // Allocation can change this original incoming setup cell.
            void* const setup = creation.setup_;
            creation.result_ = FEKeyboard::Construct(storage, setup);
        }
        // The cleanup framework also runs on normal return. The completed
        // factory has transferred storage to its caller, including null.
        creation.armed_ = false;
    }

    static void ReleaseUnfinished(void* payload) {
        auto& creation = *static_cast<KeyboardCreation*>(payload);
        if (creation.armed_) {
            creation.armed_ = false;
            // Native action8739C0 uses652B40; its debug words are unread.
            ::nfs::memory::runtime::Release(creation.storage_);
        }
    }

    void* const volatile& setup_;
    FEKeyboard* volatile storage_;
    volatile bool armed_;
    void* result_;
};
}  // namespace

void* FEKeyboard::CreateBorrowed(void* const volatile& setup) {
    return KeyboardCreation(setup).Run();
}

// 0x005A6E20..0x005A6E7D, 94 bytes in the original; cdecl1/full pointer EAX.
// Only this actual argument cell and caller cleanup belong to the ABI front.
void* FEKeyboard::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a6e20, nfs::frontend::FEKeyboard::Create);
NFS_DIAGNOSTIC_CODE(0x005a6e20, nfs::frontend::FEKeyboard::Create);

#include "game/runtime/exit_registry.h"
#include "game/thread/runtime_locks.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {
namespace {
using Callback = ExitRegistry::Callback;
using Cursor = Callback**;
constexpr unsigned kSlotBytes = sizeof(Callback*);
static_assert(kSlotBytes == 4);

struct ExitTable {
    // Lock 8 protects the table; volatile keeps separate cursor and slot
    // accesses in the same order during allocation and callback re-entry.
    Cursor volatile next;
    Cursor volatile first;
};
constinit ExitTable exitTable{};

inline ExitTable& ExitStorage() {
    return exitTable;
}

Callback* volatile& CallbackAt(Cursor cursor) { return *cursor; }

unsigned UsedBytes() {
    const unsigned next = reinterpret_cast<unsigned>(ExitStorage().next);
    const unsigned first = reinterpret_cast<unsigned>(ExitStorage().first);
    return next - first;
}

struct Registration { void* callback; void* result = nullptr; };
void AppendLocked(void* context) {
    auto& operation = *static_cast<Registration*>(context);
    operation.result = ExitRegistry::Append(operation.callback);
}
void UnlockRegistration(void*) { ExitRegistry::Unlock(); }
}

void ExitRegistry::Lock() { thread::ThreadRuntimeLocks::Lock(8); }
void ExitRegistry::Unlock() { thread::ThreadRuntimeLocks::Unlock(8); }

int ExitRegistry::Initialize() {
    ExitStorage().first = static_cast<Cursor>(memory::runtime::Allocate(0x80));
    if (ExitStorage().first == nullptr) return 0x18;
    CallbackAt(ExitStorage().first) = nullptr;
    ExitStorage().next = ExitStorage().first;
    return 0;
}
void* ExitRegistry::Append(void* callback) {
    const unsigned room = memory::runtime::Size(ExitStorage().first);
    const unsigned needed = UsedBytes() + kSlotBytes;
    if (room < needed) {
        const unsigned step = room < 0x800u ? room : 0x800u;
        void* grown = memory::runtime::Resize(ExitStorage().first, room + step, true);
        if (grown == nullptr) {
            grown = memory::runtime::Resize(ExitStorage().first, room + 0x10u, true);
            if (grown == nullptr) return nullptr;
        }
        // Resize may invoke the allocation handler: reread both cursors after
        // it returns, matching the original publication order.
        // SAR by two followed by LEA *4 clears the low two bits of the
        // wrapped byte distance, including a cursor before the allocation.
        const unsigned filledBytes = UsedBytes() & ~(kSlotBytes - 1u);
        ExitStorage().next = reinterpret_cast<Cursor>(
            reinterpret_cast<unsigned>(grown) + filledBytes);
        ExitStorage().first = static_cast<Cursor>(grown);
    }
    CallbackAt(ExitStorage().next) = reinterpret_cast<Callback*>(callback);
    ExitStorage().next = ExitStorage().next + 1;
    return callback;
}
void* ExitRegistry::Register(void* callback) {
    Lock();
    Registration operation{callback};
    // EH3 state 0 begins after lock acquisition; its sole finally unlocks.
    platform::RunWithRuntimeCleanup(AppendLocked, UnlockRegistration, &operation);
    return operation.result;
}
ExitRegistry::Callback* ExitRegistry::RegisterCallback(Callback* callback) {
    return reinterpret_cast<Callback*>(Register(reinterpret_cast<void*>(callback)));
}
int ExitRegistry::RegisterAtExit(Callback* callback) {
    return RegisterCallback(callback) != nullptr ? 0 : -1;
}
template <Address CallbackAddress>
int RegisterStartupCleanup() {
    return ExitRegistry::RegisterAtExit(
        CodeAddress<ExitRegistry::Callback*>(CallbackAddress));
}

void ExitRegistry::Drain() {
    if (ExitStorage().first == nullptr) return;
    for (;;) {
        // The exhausted cursor is one word before first; keep x86 address
        // arithmetic rather than forming an out-of-bounds C++ array pointer.
        ExitStorage().next = reinterpret_cast<Cursor>(
            reinterpret_cast<unsigned>(ExitStorage().next) - kSlotBytes);
        const unsigned next = reinterpret_cast<unsigned>(ExitStorage().next);
        const unsigned first = reinterpret_cast<unsigned>(ExitStorage().first);
        if (next < first) return;
        if (CallbackAt(ExitStorage().next) != nullptr) CallbackAt(ExitStorage().next)();
    }
}
}

NFS_BIND_CODE(0x007c5c90, nfs::runtime::ExitRegistry::Register);
NFS_DIAGNOSTIC_CODE(0x007c5c90, nfs::runtime::ExitRegistry::Register);
NFS_BIND_CODE(0x007c5d00, nfs::runtime::ExitRegistry::Append);
NFS_DIAGNOSTIC_CODE(0x007c5d00, nfs::runtime::ExitRegistry::Append);
NFS_BIND_CODE(0x007c5e10, nfs::runtime::ExitRegistry::Initialize);
NFS_DIAGNOSTIC_CODE(0x007c5e10, nfs::runtime::ExitRegistry::Initialize);
NFS_BIND_CODE(0x007ca520, nfs::runtime::ExitRegistry::Lock);
NFS_DIAGNOSTIC_CODE(0x007ca520, nfs::runtime::ExitRegistry::Lock);
NFS_BIND_CODE(0x007ca530, nfs::runtime::ExitRegistry::Unlock);
NFS_DIAGNOSTIC_CODE(0x007ca530, nfs::runtime::ExitRegistry::Unlock);
NFS_BIND_CODE(0x007c5df0, nfs::runtime::ExitRegistry::RegisterAtExit);
NFS_DIAGNOSTIC_CODE(0x007c5df0, nfs::runtime::ExitRegistry::RegisterAtExit);

// Each original initializer-table slot retains its position and callback.
NFS_BIND_CODE(0x00884930, nfs::runtime::RegisterStartupCleanup<0x0088df50u>);
NFS_DIAGNOSTIC_CODE(0x00884930, nfs::runtime::RegisterStartupCleanup<0x0088df50u>);
NFS_BIND_CODE(0x00884c90, nfs::runtime::RegisterStartupCleanup<0x0088e010u>);
NFS_DIAGNOSTIC_CODE(0x00884c90, nfs::runtime::RegisterStartupCleanup<0x0088e010u>);
NFS_BIND_CODE(0x008852a0, nfs::runtime::RegisterStartupCleanup<0x0088e140u>);
NFS_DIAGNOSTIC_CODE(0x008852a0, nfs::runtime::RegisterStartupCleanup<0x0088e140u>);
NFS_BIND_CODE(0x00886150, nfs::runtime::RegisterStartupCleanup<0x0088e340u>);
NFS_DIAGNOSTIC_CODE(0x00886150, nfs::runtime::RegisterStartupCleanup<0x0088e340u>);
NFS_BIND_CODE(0x00886420, nfs::runtime::RegisterStartupCleanup<0x0088e4b0u>);
NFS_DIAGNOSTIC_CODE(0x00886420, nfs::runtime::RegisterStartupCleanup<0x0088e4b0u>);
NFS_BIND_CODE(0x008867c0, nfs::runtime::RegisterStartupCleanup<0x0088e560u>);
NFS_DIAGNOSTIC_CODE(0x008867c0, nfs::runtime::RegisterStartupCleanup<0x0088e560u>);
NFS_BIND_CODE(0x00886db0, nfs::runtime::RegisterStartupCleanup<0x0088e640u>);
NFS_DIAGNOSTIC_CODE(0x00886db0, nfs::runtime::RegisterStartupCleanup<0x0088e640u>);
NFS_BIND_CODE(0x00886dc0, nfs::runtime::RegisterStartupCleanup<0x0088e650u>);
NFS_DIAGNOSTIC_CODE(0x00886dc0, nfs::runtime::RegisterStartupCleanup<0x0088e650u>);
NFS_BIND_CODE(0x00886dd0, nfs::runtime::RegisterStartupCleanup<0x0088e660u>);
NFS_DIAGNOSTIC_CODE(0x00886dd0, nfs::runtime::RegisterStartupCleanup<0x0088e660u>);
NFS_BIND_CODE(0x00886de0, nfs::runtime::RegisterStartupCleanup<0x0088e670u>);
NFS_DIAGNOSTIC_CODE(0x00886de0, nfs::runtime::RegisterStartupCleanup<0x0088e670u>);
NFS_BIND_CODE(0x00886df0, nfs::runtime::RegisterStartupCleanup<0x0088e680u>);
NFS_DIAGNOSTIC_CODE(0x00886df0, nfs::runtime::RegisterStartupCleanup<0x0088e680u>);
NFS_BIND_CODE(0x00886e00, nfs::runtime::RegisterStartupCleanup<0x0088e690u>);
NFS_DIAGNOSTIC_CODE(0x00886e00, nfs::runtime::RegisterStartupCleanup<0x0088e690u>);
NFS_BIND_CODE(0x00886e10, nfs::runtime::RegisterStartupCleanup<0x0088e6a0u>);
NFS_DIAGNOSTIC_CODE(0x00886e10, nfs::runtime::RegisterStartupCleanup<0x0088e6a0u>);
NFS_BIND_CODE(0x00886e20, nfs::runtime::RegisterStartupCleanup<0x0088e6b0u>);
NFS_DIAGNOSTIC_CODE(0x00886e20, nfs::runtime::RegisterStartupCleanup<0x0088e6b0u>);
NFS_BIND_CODE(0x00886e30, nfs::runtime::RegisterStartupCleanup<0x0088e6c0u>);
NFS_DIAGNOSTIC_CODE(0x00886e30, nfs::runtime::RegisterStartupCleanup<0x0088e6c0u>);
NFS_BIND_CODE(0x00886e40, nfs::runtime::RegisterStartupCleanup<0x0088e6d0u>);
NFS_DIAGNOSTIC_CODE(0x00886e40, nfs::runtime::RegisterStartupCleanup<0x0088e6d0u>);
NFS_BIND_CODE(0x00886e50, nfs::runtime::RegisterStartupCleanup<0x0088e6e0u>);
NFS_DIAGNOSTIC_CODE(0x00886e50, nfs::runtime::RegisterStartupCleanup<0x0088e6e0u>);
NFS_BIND_CODE(0x00886e60, nfs::runtime::RegisterStartupCleanup<0x0088e6f0u>);
NFS_DIAGNOSTIC_CODE(0x00886e60, nfs::runtime::RegisterStartupCleanup<0x0088e6f0u>);
NFS_BIND_CODE(0x00886e70, nfs::runtime::RegisterStartupCleanup<0x0088e700u>);
NFS_DIAGNOSTIC_CODE(0x00886e70, nfs::runtime::RegisterStartupCleanup<0x0088e700u>);
NFS_BIND_CODE(0x00886e80, nfs::runtime::RegisterStartupCleanup<0x0088e710u>);
NFS_DIAGNOSTIC_CODE(0x00886e80, nfs::runtime::RegisterStartupCleanup<0x0088e710u>);
NFS_BIND_CODE(0x00886e90, nfs::runtime::RegisterStartupCleanup<0x0088e720u>);
NFS_DIAGNOSTIC_CODE(0x00886e90, nfs::runtime::RegisterStartupCleanup<0x0088e720u>);
NFS_BIND_CODE(0x00886ea0, nfs::runtime::RegisterStartupCleanup<0x0088e730u>);
NFS_DIAGNOSTIC_CODE(0x00886ea0, nfs::runtime::RegisterStartupCleanup<0x0088e730u>);
NFS_BIND_CODE(0x00888db0, nfs::runtime::RegisterStartupCleanup<0x0088e9e0u>);
NFS_DIAGNOSTIC_CODE(0x00888db0, nfs::runtime::RegisterStartupCleanup<0x0088e9e0u>);
NFS_BIND_CODE(0x00888dc0, nfs::runtime::RegisterStartupCleanup<0x0088e9f0u>);
NFS_DIAGNOSTIC_CODE(0x00888dc0, nfs::runtime::RegisterStartupCleanup<0x0088e9f0u>);
NFS_BIND_CODE(0x00888e10, nfs::runtime::RegisterStartupCleanup<0x0088ea70u>);
NFS_DIAGNOSTIC_CODE(0x00888e10, nfs::runtime::RegisterStartupCleanup<0x0088ea70u>);
NFS_BIND_CODE(0x0088b740, nfs::runtime::RegisterStartupCleanup<0x0088ece0u>);
NFS_DIAGNOSTIC_CODE(0x0088b740, nfs::runtime::RegisterStartupCleanup<0x0088ece0u>);
NFS_BIND_CODE(0x0088da60, nfs::runtime::RegisterStartupCleanup<0x0088efb0u>);
NFS_DIAGNOSTIC_CODE(0x0088da60, nfs::runtime::RegisterStartupCleanup<0x0088efb0u>);

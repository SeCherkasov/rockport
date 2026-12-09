#include "game/thread/runtime_locks.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/thread_errors.h"
#include "game/runtime/failure_policy.h"
#include "platform/runtime_cleanup.h"
#include "platform/threads.h"
#include "core/opaque.h"

#include <array>

namespace nfs::thread {
namespace {
constexpr int kLockCount = 36;
constexpr int kInitializationLock = 10;
constexpr unsigned kBuiltinSection = 1;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constexpr std::array<unsigned, 14> kBuiltinLockIndices{
    0, 1, 3, 4, 6, 7, 8, 10, 12, 13, 14, 16, 17, 18,
};

consteval auto InitialEntries() {
    std::array<RuntimeLockEntry, kLockCount> entries{};
    for (const unsigned index : kBuiltinLockIndices) {
        entries[index].kind = kBuiltinSection;
    }
    return entries;
}
alignas(16) constinit auto lockEntries = InitialEntries();
alignas(32) constinit copy::NfsCriticalSection32 builtinSections[kBuiltinLockIndices.size()]{};
static_assert(sizeof(lockEntries) == 0x120);
static_assert(sizeof(builtinSections) == 0x150);
#endif

RuntimeLockEntry* Entries() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return lockEntries.data();
#else
    return OpaqueAt<RuntimeLockEntry>(0x00906990u);
#endif
}

copy::NfsCriticalSection32* BuiltinSections() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return builtinSections;
#else
    return OpaqueAt<copy::NfsCriticalSection32>(0x009bac20u);
#endif
}
struct Initialization {
    int index;
    copy::NfsCriticalSection32* section;
    int result = 1;
};
void InitializeLocked(void* payload) {
    auto& operation = *static_cast<Initialization*>(payload);
    if (Entries()[operation.index].section == nullptr) {
        if (ThreadRuntimeLocks::InitializeSection(operation.section, 0xfa0) == 0) {
            memory::runtime::Release(operation.section);
            runtime::ThreadErrors::Number() = 12;
            operation.result = 0;
            return;
        }
        Entries()[operation.index].section = operation.section;
    } else {
        memory::runtime::Release(operation.section);
    }
}
void UnlockInitialization(void*) {
    ThreadRuntimeLocks::Unlock(kInitializationLock);
}
}

int ThreadRuntimeLocks::InitializeSection(void* section, unsigned spin) {
    return platform::InitializeCriticalSectionWithSpin(section, spin);
}
int ThreadRuntimeLocks::Initialize() {
    RuntimeLockEntry* const entries = Entries();
    auto* const sections = BuiltinSections();
    unsigned used = 0;
    for (int index = 0; index < kLockCount; ++index) {
        volatile RuntimeLockEntry& entry = entries[index];
        if (entry.kind != kBuiltinSection) continue;
        entry.section = &sections[used];
        ++used;
        if (InitializeSection(entry.section, 0xfa0) == 0) {
            entry.section = nullptr;
            return 0;
        }
    }
    return 1;
}
void ThreadRuntimeLocks::Shutdown() {
    RuntimeLockEntry* const entries = Entries();
    for (int index = 0; index < kLockCount; ++index) {
        auto* const section = entries[index].section;
        if (section != nullptr && entries[index].kind != kBuiltinSection) {
            platform::DeleteCriticalSection(section);
            memory::runtime::Release(section);
            entries[index].section = nullptr;
        }
    }
    for (int index = 0; index < kLockCount; ++index) {
        if (entries[index].section != nullptr && entries[index].kind == kBuiltinSection)
            platform::DeleteCriticalSection(entries[index].section);
    }
}
int ThreadRuntimeLocks::Ensure(int index) {
    if (Entries()[index].section != nullptr) return 1;
    auto* const section = static_cast<copy::NfsCriticalSection32*>(
        memory::runtime::Allocate(sizeof(copy::NfsCriticalSection32)));
    if (section == nullptr) {
        runtime::ThreadErrors::Number() = 12;
        return 0;
    }
    Lock(kInitializationLock);
    Initialization operation{index, section};
    // 8bcc10 level 0 starts only after Lock(10). Its sole cleanup is unlock;
    // the original does not release the raw section when a callback unwinds.
    platform::RunWithRuntimeCleanup(InitializeLocked, UnlockInitialization, &operation);
    return operation.result;
}
void ThreadRuntimeLocks::Lock(int index) {
    if (Entries()[index].section == nullptr && Ensure(index) == 0)
        runtime::FailurePolicy::ReportAndExit(0x11);
    platform::EnterCriticalSection(Entries()[index].section);
}
void ThreadRuntimeLocks::Unlock(int index) {
    platform::LeaveCriticalSection(Entries()[index].section);
}
}  // namespace nfs::thread

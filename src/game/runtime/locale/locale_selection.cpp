#include "game/runtime/locale/state.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/runtime/locale/locale_category_registry.h"
#include "game/runtime/locale/locale_request.h"
#include "game/runtime/locale/time_category.h"
#include "game/thread/runtime_locks.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/world/original_data/objects.h"
#include <cstdint>

namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleSelectionArguments {
    int category;
    const char* wanted;
};
static_assert(sizeof(LocaleSelectionArguments) == 8);
static_assert(offsetof(LocaleSelectionArguments, wanted) == 4);
namespace {
// Publication layout at 7D3284..7D3358; unknown slot meanings stay unnamed.
struct __attribute__((may_alias)) PublicationPrefix {
    unsigned referenceCount;
    unsigned codePage;
    unsigned collationCodePage;
    unsigned categoryStates[6];
    unsigned unk_24;
    unsigned unk_28;
};
static_assert(sizeof(PublicationPrefix) == 0x2c);
static_assert(offsetof(PublicationPrefix, categoryStates) == 0xc);
using Word = unsigned __attribute__((may_alias));
constexpr int kLocaleLock = 12;
template <class T> T Read(std::uintptr_t address) {
    return *reinterpret_cast<T volatile*>(address);
}
void CaptureGlobals(LocaleRecord* target) {
    auto& prefix = *reinterpret_cast<volatile PublicationPrefix*>(target);
    prefix.referenceCount = 0;
    prefix.codePage = Read<Word>(NFS_AT(bss_009BADB0));
    prefix.collationCodePage = Read<Word>(NFS_AT(bss_009BADB4));
    for (unsigned i = 0; i < kLocaleCategoryCount; ++i)
        prefix.categoryStates[i] = LocaleCategoryHandleAt(i);
    prefix.unk_24 = Read<Word>(NFS_AT(data_00906FF0));
    prefix.unk_28 = Read<Word>(NFS_AT(data_00907258));
    volatile LocaleRecord& record = *target;
    record.sharedDataReferences = Read<LocaleSharedReference*>(NFS_AT(bss_009C5098));
    record.sharedStringsReferences = Read<LocaleSharedReference*>(NFS_AT(bss_009C509C));
    record.sharedSlotsReferences = Read<LocaleSharedReference*>(NFS_AT(bss_009C5094));
    record.conversion = LocaleConversionCategory::CurrentTable();
    record.sharedData = Read<void*>(NFS_AT(bss_009BAEF8));
    record.characterReferences = Read<LocaleSharedReference*>(NFS_AT(bss_009C5090));
    record.characterAllocationInterior = Read<char*>(NFS_AT(bss_009C508C));
    record.characterClasses = Read<const unsigned short*>(NFS_AT(data_00907294));
    record.tableReferences = TimeLocaleCategory::CurrentTable();
    record.tableStorage =
        reinterpret_cast<LocaleTableReference*>(TimeLocaleCategory::AllocatedTable());
}
struct Selection {
    const volatile LocaleSelectionArguments& input;
    char* result = nullptr;
};
void SelectAndPublish(void* payload) {
    auto& selection = *static_cast<Selection*>(payload);
    const auto& input = selection.input;
    if (input.wanted == nullptr) {
        selection.result = LocaleRequest::ApplyLocked(input.category, nullptr);
        return;
    }
    auto* record = static_cast<LocaleRecord*>(::nfs::memory::runtime::Allocate(sizeof(LocaleRecord)));
    if (record == nullptr)
        return;
    // The allocator may change the original argument cells. The worker loads
    // the requested name first, then the category, after that callback.
    const char* wanted = input.wanted;
    const int category = input.category;
    selection.result = LocaleRequest::ApplyLocked(category, wanted);
    if (selection.result != nullptr) {
        CaptureGlobals(record);
        if (static_cast<volatile LocaleRecord*>(LocaleState::Published())->referenceCount == 0 &&
            LocaleState::Published() != LocaleState::Invariant()) {
            LocaleState::Release(LocaleState::Published());
        }
        LocaleState::PublishUnlocked(record);
        LocaleState::ResetThreadSnapshotUnlocked();
    } else {
        memory::runtime::Release(record);
    }
}
void Unlock(void*) {
    thread::ThreadRuntimeLocks::Unlock(kLocaleLock);
}
} // namespace

char* LocaleState::SelectIncoming(const volatile LocaleSelectionArguments& arguments) {
    if (arguments.category < 0 || arguments.category > 5)
        return nullptr;
    thread::ThreadRuntimeLocks::Lock(kLocaleLock);
    Selection selection{arguments};
    // Native scope 8BD0D8 becomes active only after lock12 succeeds. Both the
    // query path and publication unlock; exceptional exit only unlocks.
    platform::RunWithRuntimeCleanup(SelectAndPublish, Unlock, &selection);
    return selection.result;
}
} // namespace nfs::runtime

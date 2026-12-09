#include "game/runtime/locale/state.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/runtime/locale/time_category.h"
#include "game/runtime/thread_record.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/runtime_locks.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace locale_state_data {
char invariantName[8] = {'C'};
extern const unsigned short invariantClassTable[] __asm__("rdata_008BD9E0");
}  // namespace locale_state_data
namespace {
constinit LocaleRecord invariantLocale = [] {
    LocaleRecord record{};
    record.referenceCount = 1;
    record.unk_18[0x0c] = 1;
    record.unk_18[0x10] = 1;
    record.conversion = &builtinLocaleConversion;
    record.characterClasses = locale_state_data::invariantClassTable;
    record.tableReferences = &builtinTimeLocale.table;
    return record;
}();
constinit LocaleRecord* publishedLocale = &invariantLocale;
LocaleRecord** PublishedAddress() {
    return &publishedLocale;
}
template <class T>
T SharedPointer(unsigned address) {
    return *OpaqueAt<T volatile>(address);
}
volatile LocaleRecord& SharedLocale() { return *LocaleState::Published(); }
volatile unsigned& Count(LocaleSharedReference* record) {
    return static_cast<volatile LocaleSharedReference*>(record)->referenceCount;
}
volatile unsigned& Count(LocaleTableReference* record) {
    return static_cast<volatile LocaleTableReference*>(record)->referenceCount;
}
volatile unsigned long& Count(TimeLocale* record) {
    return static_cast<volatile TimeLocale*>(record)->reserved;
}
struct LocaleRefresh {
    LocaleRecord* result;
};
void RefreshThreadLocale(void* payload) {
    static_cast<LocaleRefresh*>(payload)->result =
        LocaleState::ResetThreadSnapshotUnlocked();
}
void UnlockLocale(void*) { thread::ThreadRuntimeLocks::Unlock(12); }
struct CodePageRefresh {
    CodePageRecord* result;
};
void RefreshThreadCodePage(void* payload) {
    volatile ThreadLocaleSnapshot& snapshot = LocaleState::ThreadSnapshot();
    CodePageRecord* info = snapshot.codePage;
    if (info != MultibyteState::PublishedCodePage()) {
        if (info != nullptr) {
            volatile CodePageRecord& previous = *info;
            previous.referenceCount = previous.referenceCount - 1u;
            if (previous.referenceCount == 0) memory::runtime::Release(info);
        }
        snapshot.codePage = MultibyteState::PublishedCodePage();
        info = MultibyteState::PublishedCodePage();
        volatile CodePageRecord& current = *info;
        current.referenceCount = current.referenceCount + 1u;
    }
    static_cast<CodePageRefresh*>(payload)->result = info;
}
void UnlockCodePage(void*) { thread::ThreadRuntimeLocks::Unlock(13); }
}  // namespace

LocaleRecord* LocaleState::Invariant() {
    return &invariantLocale;
}

char* LocaleState::InvariantName() {
    return locale_state_data::invariantName;
}

LocaleRecord* LocaleState::Published() {
    return *static_cast<LocaleRecord* volatile*>(PublishedAddress());
}

LocaleRecord* LocaleState::PublishedSnapshot() {
    return *Opaque(PublishedAddress());
}

void LocaleState::PublishUnlocked(LocaleRecord* record) {
    *static_cast<LocaleRecord* volatile*>(PublishedAddress()) = record;
}

volatile ThreadLocaleSnapshot& LocaleState::ThreadSnapshot() {
    return static_cast<volatile ThreadRecord*>(ThreadRecord::Current())->localeSnapshot;
}

LocaleRecord* LocaleState::Current() {
    LocaleRecord* locale = ThreadSnapshot().locale;
    return locale == Published() ? locale : Refresh();
}

void LocaleState::Release(LocaleRecord* locale) {
    volatile LocaleRecord& data = *locale;
    if (data.sharedData != SharedPointer<void*>(NFS_AT(bss_009BAEF8)) &&
        data.sharedData != nullptr && Count(data.sharedDataReferences) == 0) {
        if (data.sharedSlotsReferences != nullptr &&
            Count(data.sharedSlotsReferences) == 0 &&
            data.sharedSlotsReferences !=
                SharedPointer<void*>(NFS_AT(bss_009C5094))) {
            memory::runtime::Release(data.sharedSlotsReferences);
            LocaleSharedData::ReleaseMonetaryStrings(
                static_cast<LocaleSharedData*>(data.sharedData));
        }
        if (data.sharedStringsReferences != nullptr &&
            Count(data.sharedStringsReferences) == 0 &&
            data.sharedStringsReferences !=
                SharedPointer<void*>(NFS_AT(bss_009C509C))) {
            memory::runtime::Release(data.sharedStringsReferences);
            LocaleSharedData::ReleaseNumericStrings(
                static_cast<LocaleSharedData*>(data.sharedData));
        }
        memory::runtime::Release(data.sharedDataReferences);
        memory::runtime::Release(data.sharedData);
    }
    if (data.characterReferences != SharedPointer<void*>(NFS_AT(bss_009C5090)) &&
        data.characterReferences != nullptr && Count(data.characterReferences) == 0) {
        memory::runtime::Release(data.characterReferences);
        memory::runtime::Release(data.characterAllocationInterior - 0xfe);
    }
    const auto* const storedTime = data.tableStorage;
    const auto* const allocatedTime =
        reinterpret_cast<LocaleTableReference*>(TimeLocaleCategory::AllocatedTable());
    if (storedTime != allocatedTime &&
        data.tableStorage != nullptr && Count(data.tableStorage) == 0) {
        LocaleTableReference::ReleaseTexts(data.tableStorage);
        memory::runtime::Release(data.tableStorage);
    }
    memory::runtime::Release(locale);
}

LocaleRecord* LocaleState::ResetThreadSnapshotUnlocked() {
    volatile ThreadLocaleSnapshot& snapshot = ThreadSnapshot();
    LocaleRecord* const previous = snapshot.locale;
    if (previous == Published()) return snapshot.locale;
    if (previous != nullptr) {
        volatile LocaleRecord& old = *previous;
        old.referenceCount = old.referenceCount - 1u;
        if (old.sharedDataReferences != nullptr) {
            const unsigned count = Count(old.sharedDataReferences) - 1u;
            Count(old.sharedDataReferences) = count;
        }
        if (old.sharedSlotsReferences != nullptr) {
            const unsigned count = Count(old.sharedSlotsReferences) - 1u;
            Count(old.sharedSlotsReferences) = count;
        }
        if (old.sharedStringsReferences != nullptr) {
            const unsigned count = Count(old.sharedStringsReferences) - 1u;
            Count(old.sharedStringsReferences) = count;
        }
        if (old.characterReferences != nullptr) {
            const unsigned count = Count(old.characterReferences) - 1u;
            Count(old.characterReferences) = count;
        }
        const unsigned count = Count(old.tableReferences) - 1u;
        Count(old.tableReferences) = count;
    }
    snapshot.locale = Published();
    // The original refetches the global and each child for both load and store.
    const unsigned references = SharedLocale().referenceCount + 1u;
    SharedLocale().referenceCount = references;
    if (SharedLocale().sharedDataReferences != nullptr) {
        const unsigned count = Count(SharedLocale().sharedDataReferences) + 1u;
        Count(SharedLocale().sharedDataReferences) = count;
    }
    if (SharedLocale().sharedSlotsReferences != nullptr) {
        const unsigned count = Count(SharedLocale().sharedSlotsReferences) + 1u;
        Count(SharedLocale().sharedSlotsReferences) = count;
    }
    if (SharedLocale().sharedStringsReferences != nullptr) {
        const unsigned count = Count(SharedLocale().sharedStringsReferences) + 1u;
        Count(SharedLocale().sharedStringsReferences) = count;
    }
    if (SharedLocale().characterReferences != nullptr) {
        const unsigned count = Count(SharedLocale().characterReferences) + 1u;
        Count(SharedLocale().characterReferences) = count;
    }
    const unsigned tables = Count(SharedLocale().tableReferences) + 1u;
    Count(SharedLocale().tableReferences) = tables;
    if (previous != nullptr &&
        static_cast<volatile LocaleRecord*>(previous)->referenceCount == 0 &&
        previous != Invariant()) {
        Release(previous);
    }
    return snapshot.locale;
}

LocaleRecord* LocaleState::Refresh() {
    thread::ThreadRuntimeLocks::Lock(12);
    LocaleRefresh payload;
    platform::RunWithRuntimeCleanup(RefreshThreadLocale, UnlockLocale, &payload);
    return payload.result;
}

CodePageRecord* LocaleState::RefreshCodePage() {
    thread::ThreadRuntimeLocks::Lock(13);
    CodePageRefresh payload;
    platform::RunWithRuntimeCleanup(RefreshThreadCodePage, UnlockCodePage, &payload);
    return payload.result;
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007d2e00, nfs::runtime::LocaleState::Release);
NFS_DIAGNOSTIC_CODE(0x007d2e00, nfs::runtime::LocaleState::Release);
NFS_BIND_CODE(0x007d2f80, nfs::runtime::LocaleState::Refresh);
NFS_DIAGNOSTIC_CODE(0x007d2f80, nfs::runtime::LocaleState::Refresh);
NFS_BIND_CODE(0x007d2ff0, nfs::runtime::LocaleState::ResetThreadSnapshotUnlocked);
NFS_DIAGNOSTIC_CODE(0x007d2ff0, nfs::runtime::LocaleState::ResetThreadSnapshotUnlocked);
NFS_BIND_CODE(0x007dd1d0, nfs::runtime::LocaleState::RefreshCodePage);
NFS_DIAGNOSTIC_CODE(0x007dd1d0, nfs::runtime::LocaleState::RefreshCodePage);

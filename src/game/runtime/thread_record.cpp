#include "game/runtime/thread_record.h"
#include "game/runtime/signal_actions_detail.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/runtime_locks.h"
#include "platform/runtime_cleanup.h"
#include "platform/threads.h"
#include "platform/thread_runtime.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace {
template<class T> void ReleaseOptional(T* volatile& slot) {
    if (slot != nullptr) memory::runtime::Release(slot);
}
void DropSharedReference(LocaleSharedReference* volatile& slot) {
    if (slot != nullptr) {
        const unsigned value = static_cast<volatile LocaleSharedReference*>(slot)->referenceCount - 1u;
        // A shared slot can alias the counter; reload it for the publication.
        static_cast<volatile LocaleSharedReference*>(slot)->referenceCount = value;
    }
}
void ReleaseCodePage(void* record) {
    static_cast<ThreadRecord*>(record)->ReleaseCodePageUnlocked();
}
void ReleaseLocale(void* record) {
    static_cast<ThreadRecord*>(record)->ReleaseLocaleUnlocked();
}
void UnlockCodePage(void*) { thread::ThreadRuntimeLocks::Unlock(13); }
void UnlockLocale(void*) { thread::ThreadRuntimeLocks::Unlock(12); }
}  // namespace

ThreadRecord* ThreadRecord::Current() {
    return static_cast<ThreadRecord*>(platform::ThreadRuntimeRecord());
}

// 0x007CD0E0 initializes only these two fields of the zeroed record.
void ThreadRecord::InitializeDefaults() {
    signalActions = signal_detail::DefaultTable();
    randomSeed = 1;
}

ThreadRecord* ThreadRecord::Create() {
    auto* record = static_cast<ThreadRecord*>(memory::runtime::AllocateZeroed(1, sizeof(ThreadRecord)));
    if (record != nullptr) {
        record->InitializeDefaults();
        record->threadId = platform::CurrentThreadId();
        record->unk_04 = -1;
    }
    return record;
}

void ThreadRecord::ReleaseBuffers() {
    volatile ThreadRecord& record = *this;
    ReleaseOptional(record.errorText);
    ReleaseOptional(record.unk_2c);
    ReleaseOptional(record.unk_34);
    ReleaseOptional(record.unk_3c);
    ReleaseOptional(record.calendar);
    ReleaseOptional(record.unk_48);
    if (record.signalActions != signal_detail::DefaultTable())
        memory::runtime::Release(record.signalActions);
}

void ThreadRecord::ReleaseCodePageUnlocked() {
    CodePageRecord* const pointer = static_cast<volatile ThreadRecord*>(this)->localeSnapshot.codePage;
    if (pointer == nullptr) return;
    volatile CodePageRecord& codePage = *pointer;
    codePage.referenceCount = codePage.referenceCount - 1u;
    if (codePage.referenceCount == 0 &&
        pointer != MultibyteState::PublishedCodePage())
        memory::runtime::Release(pointer);
}

void ThreadRecord::ReleaseLocaleUnlocked() {
    LocaleRecord* const pointer = static_cast<volatile ThreadRecord*>(this)->localeSnapshot.locale;
    if (pointer == nullptr) return;
    volatile LocaleRecord& locale = *pointer;
    locale.referenceCount = locale.referenceCount - 1u;
    // Native order is 2c, 34, 30, 40, then the table's separate count at b4.
    DropSharedReference(locale.sharedDataReferences);
    DropSharedReference(locale.sharedSlotsReferences);
    DropSharedReference(locale.sharedStringsReferences);
    DropSharedReference(locale.characterReferences);
    const unsigned value = static_cast<volatile TimeLocale*>(locale.tableReferences)->reserved - 1u;
    static_cast<volatile TimeLocale*>(locale.tableReferences)->reserved = value;
    if (pointer != LocaleState::PublishedSnapshot() &&
        pointer != LocaleState::Invariant() &&
        locale.referenceCount == 0)
        LocaleState::Release(pointer);
}

void ThreadRecord::Release(ThreadRecord* record) {
    if (record == nullptr) return;
    record->ReleaseBuffers();
    thread::ThreadRuntimeLocks::Lock(13);
    platform::RunWithRuntimeCleanup(ReleaseCodePage, UnlockCodePage, record);
    thread::ThreadRuntimeLocks::Lock(12);
    platform::RunWithRuntimeCleanup(ReleaseLocale, UnlockLocale, record);
    memory::runtime::Release(record);
}

}  // namespace nfs::runtime

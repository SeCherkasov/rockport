#include "game/runtime/locale/multibyte_state.h"
#include "game/runtime/locale/multibyte_tables.h"
#include "game/runtime/locale/code_page_selection.h"
#include "game/thread/runtime_locks.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::runtime {
namespace {
constexpr int kPublicationLock = 13;
constinit CodePageRecord* volatile gPublishedCodePage = nullptr;

struct Selection {
    volatile int& page;
    int result = -1;
};
void SelectAndPublish(void* payload) {
    auto& selection = *static_cast<Selection*>(payload);
    selection.page = __builtin_bit_cast(int,
        CodePageSelection::Resolve(static_cast<unsigned>(selection.page)));
    if (selection.page == MultibyteTables::CurrentCodePage()) {
        selection.result = 0;
        return;
    }
    CodePageRecord* snapshot = gPublishedCodePage;
    if (snapshot == nullptr || static_cast<volatile CodePageRecord*>(snapshot)->referenceCount != 0) {
        snapshot = static_cast<CodePageRecord*>(::nfs::memory::runtime::Allocate(sizeof(CodePageRecord)));
    }
    if (snapshot != nullptr) {
        selection.result = MultibyteTables::Select(selection.page);
        if (selection.result == 0) {
            MultibyteTables::PopulateSnapshot(*snapshot);
            gPublishedCodePage = snapshot;
        }
    }
    if (selection.result == -1 && snapshot != gPublishedCodePage)
        memory::runtime::Release(snapshot);
}
void Unlock(void*) {
    thread::ThreadRuntimeLocks::Unlock(kPublicationLock);
}
} // namespace

CodePageRecord* MultibyteState::PublishedCodePage() {
    return gPublishedCodePage;
}

int MultibyteState::Apply(volatile int& codePage) {
    Selection selection{codePage};
    thread::ThreadRuntimeLocks::Lock(kPublicationLock);
    // Native scope8BD838 becomes active only after acquiring lock13. On an
    // exceptional exit it unlocks; it does not reclaim an unpublished record.
    platform::RunWithRuntimeCleanup(SelectAndPublish, Unlock, &selection);
    return selection.result;
}
} // namespace nfs::runtime

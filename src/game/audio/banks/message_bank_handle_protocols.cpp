#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/banks/message_bank_runtime.h"
#include <cstddef>

namespace nfs::audio {
int WaitRegistryMutex();
int ReleaseRegistryMutex();
namespace {
struct __attribute__((may_alias)) WatchedHandle {
    void* volatile entry;
    volatile int id;
};
struct __attribute__((may_alias)) WatchedObjectPrefix {
    unsigned char unk_00[12];
    volatile int id;
};
static_assert(sizeof(WatchedHandle) == 8);
static_assert(offsetof(WatchedHandle, entry) == 0 && offsetof(WatchedHandle, id) == 4);
static_assert(offsetof(WatchedObjectPrefix, id) == 12);
} // namespace

int MessageBankDirectoryLookup::CheckWatchedHandle(void* handle) {
    auto* const watched = static_cast<WatchedHandle*>(handle);
    const int id = watched->id;
    if (id < 0) return id;
    void* const entry = watched->entry;
    if (entry == nullptr) return -6;
    if (id == static_cast<WatchedObjectPrefix*>(entry)->id) return 0;
    watched->entry = nullptr;
    watched->id = -3;
    return -3;
}

void* NFS_STDCALL MessageBankRuntime::AllocateNodeWithUnusedWord(unsigned bytes, unsigned) {
    // The independent stdcall entry consumes two words; only the size is used.
    return AllocateNode(bytes);
}

__attribute__((noipa)) int MessageBankNodeLists::HandleIncoming(
    volatile Word* input, HandleOperation operation) {
    WaitRegistryMutex();
    // Native pushes the current second word, then the current first word.
    void* const item = reinterpret_cast<void*>(input[1]);
    void* const handle = reinterpret_cast<void*>(input[0]);
    int reply;
    // Each owned checked operation retains its own borrowed-word ABI front.
    switch (operation) {
    case HandleOperation::Push:
        reply = PushHandle(handle, item);
        break;
    case HandleOperation::Remove:
        reply = RemoveHandle(handle, item);
        break;
    case HandleOperation::RemoveAlternate:
        reply = RemoveAlternateHandle(handle, item);
        break;
    case HandleOperation::SetWatched:
        reply = SetWatched(handle, static_cast<const unsigned*>(item));
        break;
    case HandleOperation::RemoveWatcher:
        reply = RemoveWatcher(handle, item);
        break;
    default:
        __builtin_unreachable();
    }
    ReleaseRegistryMutex();
    return reply;
}
} // namespace nfs::audio

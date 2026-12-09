#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include <cstddef>

namespace nfs::audio {
namespace {
typedef void* Pointer __attribute__((may_alias));
typedef unsigned Value __attribute__((may_alias));
using WatcherNotification = void(void* cell, void* context);
struct __attribute__((may_alias)) Watcher {
    Watcher* volatile next;
    unsigned unk_04;
    WatcherNotification* volatile notify;
    void* volatile context;
};
struct __attribute__((may_alias)) WatchedHead {
    Watcher* volatile first;
    volatile Value value;
};
static_assert(offsetof(Watcher, next) == 0 && offsetof(Watcher, notify) == 8);
static_assert(offsetof(Watcher, context) == 12 && sizeof(Watcher) == 16);
static_assert(offsetof(WatchedHead, first) == 0 && offsetof(WatchedHead, value) == 4);
static_assert(sizeof(WatchedHead) == 8);
void* CurrentEntry(void* handle) {
    return *static_cast<volatile Pointer*>(handle);
}
} // namespace

__attribute__((noipa)) int MessageBankNodeLists::CheckedIncoming(
    void* handle, volatile Word* input, CheckedOperation operation) {
    // The duplicate native entry validators share the same cached-handle
    // contract; retain their original unused second word.
    int status;
    if (operation == CheckedOperation::RemoveWatcher) {
        status = MessageBankDirectoryLookup::CheckWatchedHandle(handle);
    } else if (operation == CheckedOperation::RemoveAlternate ||
               operation == CheckedOperation::PushSecondary) {
        status = MessageBankDirectoryLookup::CheckEntryHandle(handle, 0u);
    } else {
        status = MessageBankDirectoryLookup::CheckEntryHandle(handle, 0u);
    }
    if (status < 0) return status;
    // The receiver itself is held across Check, but its entry and the original
    // second argument are read only on successful return, in native order.
    void* const item = reinterpret_cast<void*>(input[1]);
    void* const head = CurrentEntry(handle);
    if (operation == CheckedOperation::Push || operation == CheckedOperation::PushSecondary) {
        ::nfs::audio::AudioNodeList::PushFront(head, item);
    } else {
        ::nfs::audio::AudioNodeList::Unlink(head, item);
    }
    return 0;
}

__attribute__((noipa)) int MessageBankNodeLists::SetWatchedIncoming(
    void* handle, volatile Word* input) {
    const int status = MessageBankDirectoryLookup::CheckWatchedHandle(handle);
    if (status < 0) return status;
    auto* const head = static_cast<WatchedHead*>(CurrentEntry(handle));
    auto* const source = reinterpret_cast<volatile Value*>(input[1]);
    const unsigned wanted = *source;
    if (wanted == head->value) return 0;
    Watcher* watcher = head->first;
    head->value = wanted;
    while (watcher != nullptr) {
        void* const context = watcher->context;
        WatcherNotification* const notify = watcher->notify;
        notify(const_cast<Value*>(&head->value), context);
        watcher = watcher->next;
    }
    return status;
}

__attribute__((noipa)) int MessageBankNodeLists::AddWatcherIncoming(
    void* handle, volatile Word* input) {
    const int status = MessageBankDirectoryLookup::CheckWatchedHandle(handle);
    if (status < 0) return status;
    auto* const head = static_cast<WatchedHead*>(CurrentEntry(handle));
    auto* const watcher = reinterpret_cast<Watcher*>(input[1]);
    ::nfs::audio::AudioNodeList::PushFront(head, watcher);
    void* const context = watcher->context;
    WatcherNotification* const notify = watcher->notify;
    notify(const_cast<Value*>(&head->value), context);
    return 0;
}
} // namespace nfs::audio

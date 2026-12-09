#pragma once
#include "core/original.h"

namespace nfs::audio {
// Two intrusive node lists share the bank object's reference count at +4.
// Their distinct roles remain unknown; their proven heads are at +08/+0c.
class MessageBankNodeLists final {
public:
    static void NFS_THISCALL SendAll(void* owner, unsigned value);
    static int ForwardLocked(void* handle, void* item);
    // Checked handle operations hold the receiver while borrowing the item word.
    static int PushHandle(void* handle, void* item);
    static int PushSecondaryHandle(void* handle, void* item);
    static int RemoveHandle(void* handle, void* item);
    static int RemoveAlternateHandle(void* handle, void* item);
    static int SetWatched(void* handle, const unsigned* value);
    static int AddWatcher(void* handle, void* watcher);
    static int RemoveWatcher(void* handle, void* watcher);
    static int PushHandleLocked(void* handle, void* item);
    static int RemoveHandleLocked(void* handle, void* item);
    static int RemoveAlternateHandleLocked(void* handle, void* item);
    static int SetWatchedLocked(void* handle, void* value);
    static int RemoveWatcherLocked(void* handle, void* watcher);
    static int NFS_THISCALL ReadReferenceCount(void* owner, volatile void* output);
    static int NFS_THISCALL Notify(void* owner, void* argument);
    static unsigned NotifyFromHolder(void* holder);
    static int NFS_THISCALL Register0c(void* owner, void* node);
    static int NFS_THISCALL Remove0c(void* owner, void* node);
    static int NFS_THISCALL Register08(void* owner, void* node);
    static int NFS_THISCALL Remove08(void* owner, void* node);
    static int NFS_THISCALL Register0cLocked(void* owner, void* node);
    static int NFS_THISCALL Remove0cLocked(void* owner, void* node);
    static int NFS_THISCALL Register08Locked(void* owner, void* node);
    static int NFS_THISCALL Remove08Locked(void* owner, void* node);
private:
    enum class List : unsigned { At08 = 8, At0c = 12 };
    typedef unsigned Word __attribute__((may_alias));
    static void SendIncoming(void* owner, volatile Word* input);
    static int ForwardIncoming(volatile Word* input);
    enum class HandleOperation : unsigned { Push, Remove, RemoveAlternate, SetWatched, RemoveWatcher };
    static int HandleIncoming(volatile Word* input, HandleOperation operation);
    enum class CheckedOperation : unsigned { Push, Remove, RemoveAlternate, RemoveWatcher, PushSecondary };
    static int CheckedIncoming(void* handle, volatile Word* input, CheckedOperation operation);
    static int SetWatchedIncoming(void* handle, volatile Word* input);
    static int AddWatcherIncoming(void* handle, volatile Word* input);
    static int Register(void* owner, List list, void* node);
    static int Remove(void* owner, List list, void* node);
    __attribute__((noipa)) static int LockedIncoming(void* owner, volatile Word* nodeCell,
                              unsigned offset, unsigned remove);
};
} // namespace nfs::audio

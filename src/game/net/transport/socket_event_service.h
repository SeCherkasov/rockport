#pragma once

#include "platform/legacy_abi.h"

namespace nfs::net {
struct SocketRecordPrefix;

// Shared event-thread lifecycle. The data slots retain their original storage.
class SocketEventService {
public:
    __attribute__((noipa, force_align_arg_pointer)) static void Start(int priority);
    __attribute__((noipa, force_align_arg_pointer)) static void Pump();
    __attribute__((noipa, force_align_arg_pointer)) static int Stop();
private:
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned NFS_PLATFORM_CALL ThreadEntry(void*);
    static void PollRecord(SocketRecordPrefix* record, void* volatile* slots,
                           unsigned& filled);
    static void ResetKnownEvent(void* volatile* slots, int index);
    static void DrainLiveRecords(SocketRecordPrefix* record);
};
}  // namespace nfs::net

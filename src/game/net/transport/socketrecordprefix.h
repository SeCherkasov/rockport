#pragma once

#include <cstddef>
#include <cstdint>

#include "core/original_data/copy.h"

namespace nfs::net {

struct SocketRecordPrefix;
// Both notification dispatchers push three words and the caller cleans them.
using SocketRecordNotification = void(SocketRecordPrefix*, unsigned, unsigned);

// The timer sweep (0x0084AA40) reads +0x40 through +0x4C; the socket
// constructor (0x0084A8C0) writes +0x00, +0x08..+0x10, and +0x18.
// This is only the witnessed prefix, not the full 0x2EC-byte allocation.
struct __attribute__((may_alias)) SocketRecordCreationArguments {
    volatile int family;
    volatile int type;
    volatile int protocol;
};
static_assert(sizeof(SocketRecordCreationArguments) == 12);
static_assert(offsetof(SocketRecordCreationArguments, family) == 0);
static_assert(offsetof(SocketRecordCreationArguments, type) == 4);
static_assert(offsetof(SocketRecordCreationArguments, protocol) == 8);

struct SocketRecordConstructionEntry;
struct SocketPacketArguments;
struct SocketAcceptArguments;
struct SocketQueryArguments;
struct SocketQueryScratch;
struct SocketNotificationArguments;
struct SocketReopenArguments;
struct __attribute__((packed, may_alias)) SocketRecordPrefix {
    // cdecl1; the physical incoming head cell becomes the null unlock record.
    __attribute__((naked)) static unsigned SweepTimers(void** listHead);
    static SocketRecordPrefix* Create(unsigned socket,
                                      const SocketRecordCreationArguments& arguments);

    // Open a fresh platform socket and publish its record; arguments remain borrowed.
    __attribute__((naked))
    static SocketRecordPrefix* Open(int family, int type, int protocol);
    __attribute__((naked))
    static int ReopenBound(SocketRecordPrefix** slot, const void* address, int length);

    // Null/missing records fail without dereference; destruction is deferred.
    __attribute__((noipa, force_align_arg_pointer))
    static int Retire(SocketRecordPrefix* record);
    // Cdecl1: a disabled owned flag changes only AL, retaining incoming EAX's
    // upper bytes. Enabled records return Retire's complete physical reply.
    __attribute__((naked)) static int RetireIfOwned(SocketRecordPrefix* record);

    __attribute__((naked))
    static int BindLocal(SocketRecordPrefix* record, const void* address, int length);
    static int Listen(SocketRecordPrefix* record, int backlog);

    __attribute__((naked))
    static int Connect(SocketRecordPrefix* record, const void* address, int length);
    __attribute__((noipa, force_align_arg_pointer))
    static int ShutdownDirections(SocketRecordPrefix* record, int how);
    __attribute__((noipa, force_align_arg_pointer))
    static int Close(SocketRecordPrefix* record);

    __attribute__((naked))
    static int SendPacket(SocketRecordPrefix* record, const void* payload, int length,
                          int flags, const void* address, int addressLength);
    __attribute__((naked))
    static int ReceiveDatagram(SocketRecordPrefix* record, void* payload, int room,
                               int flags, void* sender, int* senderLength);

    // Native cdecl entries borrow their physical argument cells locally.
    __attribute__((naked))
    static SocketRecordPrefix* Accept(SocketRecordPrefix* listener, void* address, int* length);
    __attribute__((naked))
    static SocketRecordPrefix* AcquireExisting(unsigned socket);

    __attribute__((noipa, force_align_arg_pointer))
    static void CompleteReceive(SocketRecordPrefix* record);
    __attribute__((noipa, force_align_arg_pointer))
    static void PostReceive(SocketRecordPrefix* record);

    __attribute__((naked))
    static int Query(SocketRecordPrefix* record, unsigned question, void* answer, int room);

    // Publish period, event mask, payload and opaque callback in native store order.
    __attribute__((naked))
    static unsigned ConfigureNotifications(SocketRecordPrefix* record, unsigned eventMask,
                                            unsigned period, void* context, NfsCodePtr callback);

    NfsPtr link;
    NfsPtr freeLink;
    int32_t family;
    int32_t type;
    int32_t protocol;
    uint8_t unk_14[4];
    uint32_t socket;
    uint8_t unk_1C[0x20];
    uint32_t eventMask;
    uint32_t stamp;
    uint32_t period;
    uint32_t payload;
    NfsCodePtr callback;

private:
    __attribute__((noipa, force_align_arg_pointer))
    static SocketRecordPrefix* OpenBorrowed(const SocketRecordCreationArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static SocketRecordPrefix* ReopenBorrowed(SocketReopenArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned ConfigureNotificationsBorrowed(SocketNotificationArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static int QueryBorrowed(SocketQueryArguments* arguments);
    static int PollConnectionState(SocketRecordPrefix* record, unsigned socket,
                                   volatile int* room, SocketQueryScratch& frame);
    __attribute__((noipa, force_align_arg_pointer))
    static SocketRecordPrefix* AcceptBorrowed(SocketAcceptArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static SocketRecordPrefix* AcquireBorrowed(const volatile unsigned* socketCell);
    __attribute__((noipa, force_align_arg_pointer))
    static int SendPacketBorrowed(SocketPacketArguments* arguments, unsigned cookie);
    __attribute__((noipa, force_align_arg_pointer))
    static int ReceiveDatagramBorrowed(SocketPacketArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static int ConnectHeld(const void* address, SocketRecordPrefix* record,
                           int length, unsigned cookie);
    __attribute__((noipa, force_align_arg_pointer))
    static int BindHeld(SocketRecordPrefix* record, const void* address, int length);
    static int MapOperationReply(int result);
    static void SignalBoundSocket(SocketRecordPrefix* record);
    static bool UnlinkLiveRecord(SocketRecordPrefix* record);
    static void ReleaseRecordResources(SocketRecordPrefix* record);
    static void DeferRecordRelease(SocketRecordPrefix* record);
    static void SweepBorrowedHead(void** const volatile* listHeadCell);
    void FireTimerIfDue(unsigned& now);
    static void ReleaseDeferredRecords();
    friend struct SocketRecordConstructionEntry;
    static SocketRecordPrefix* CreateArguments(unsigned socket,
        const SocketRecordCreationArguments& arguments, volatile unsigned& option);
    static unsigned ResolveSocket(unsigned socket,
        const SocketRecordCreationArguments& arguments, int heldType);
    static SocketRecordPrefix* AllocateRecord(unsigned socket);
    static void ConfigureSocket(unsigned socket, int heldType, volatile unsigned& option);
    void InitializeIdentity(const SocketRecordCreationArguments& arguments, int heldType);
    void InitializeRuntimeState();
    void Publish();
};

static_assert(sizeof(SocketRecordPrefix) == 0x50);
static_assert(offsetof(SocketRecordPrefix, link) == 0x00);
static_assert(offsetof(SocketRecordPrefix, freeLink) == 0x04);
static_assert(offsetof(SocketRecordPrefix, family) == 0x08);
static_assert(offsetof(SocketRecordPrefix, type) == 0x0C);
static_assert(offsetof(SocketRecordPrefix, protocol) == 0x10);
static_assert(offsetof(SocketRecordPrefix, unk_14) == 0x14);
static_assert(offsetof(SocketRecordPrefix, socket) == 0x18);
static_assert(offsetof(SocketRecordPrefix, unk_1C) == 0x1C);
static_assert(offsetof(SocketRecordPrefix, eventMask) == 0x3C);
static_assert(offsetof(SocketRecordPrefix, stamp) == 0x40);
static_assert(offsetof(SocketRecordPrefix, period) == 0x44);
static_assert(offsetof(SocketRecordPrefix, payload) == 0x48);
static_assert(offsetof(SocketRecordPrefix, callback) == 0x4C);

}  // namespace nfs::net

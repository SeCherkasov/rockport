#pragma once

#include <cstddef>

namespace nfs::net {
class BroadcastRegistry;

struct SessionTransportAttachment;
using SessionTransportRelease = void(SessionTransportAttachment*);

// Only the witnessed two-word prefix of an attached provider is described.
struct __attribute__((may_alias)) SessionTransportAttachment {
    unsigned unk_00;
    SessionTransportRelease* release;
};
struct __attribute__((may_alias)) SessionTransportSlot {
    SessionTransportAttachment* object;
    unsigned char unk_04[8];
};
struct __attribute__((may_alias)) SessionTransportPrefix {
    unsigned char unk_00[0xa4];
    BroadcastRegistry* registry;
    void* unk_a8;
    unsigned char unk_ac[0x18];
    unsigned unk_c4;
    int field_c8;
    int field_cc;
    int field_d0;
    unsigned char unk_d4[4];
    SessionTransportSlot attachments[4];
};
static_assert(offsetof(SessionTransportAttachment, release) == 4);
static_assert(sizeof(SessionTransportSlot) == 0xc);
static_assert(offsetof(SessionTransportPrefix, registry) == 0xa4);
static_assert(offsetof(SessionTransportPrefix, unk_a8) == 0xa8);
static_assert(offsetof(SessionTransportPrefix, unk_c4) == 0xc4);
static_assert(offsetof(SessionTransportPrefix, field_c8) == 0xc8);
static_assert(offsetof(SessionTransportPrefix, field_cc) == 0xcc);
static_assert(offsetof(SessionTransportPrefix, field_d0) == 0xd0);
static_assert(offsetof(SessionTransportPrefix, attachments) == 0xd8);
static_assert(sizeof(SessionTransportPrefix) == 0x108);

class SessionTransport final {
public:
    static SessionTransportPrefix* Create() __attribute__((naked, noipa));
    // The unsigned replies preserve physical provider EAX, not a new status meaning.
    static unsigned DetachAttachments(SessionTransportPrefix*) __attribute__((naked, noipa));
    static unsigned Destroy(SessionTransportPrefix*) __attribute__((naked, noipa));

private:
    static SessionTransportPrefix* CreateIncoming()
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DetachIncoming(SessionTransportPrefix*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DestroyIncoming(SessionTransportPrefix*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ReleaseRegistryReply(void*) __attribute__((naked, noipa));
    static unsigned FreeStorageReply(void*) __attribute__((naked, noipa));
};
} // namespace nfs::net

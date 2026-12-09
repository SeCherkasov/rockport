#include "game/net/transport/session_transport.h"
#include "game/memory/allocation/network_heap.h"
#include "game/memory/allocation/heap.h"
#include "core/fill.h"
#include "core/hook.h"

namespace nfs::net {
void ReleaseSession_84d340(void*);

SessionTransportPrefix* SessionTransport::CreateIncoming() {
    auto* self = static_cast<SessionTransportPrefix*>(memory::AllocateNetworkBlock(0x108));
    if (self != nullptr) FillWords(self, 0, 0x42);
    // Native default stores also execute after a failed allocation.
    self = Opaque(self);
    auto* const fields = static_cast<volatile SessionTransportPrefix*>(self);
    fields->field_d0 = 0x20;
    fields->field_cc = 0x20;
    fields->field_c8 = 0xfe;
    return self;
}

unsigned SessionTransport::DetachIncoming(SessionTransportPrefix* self) {
    auto* const fields = static_cast<volatile SessionTransportPrefix*>(self);
    for (unsigned index = 0; index != 4; ++index) {
        auto* const object = fields->attachments[index].object;
        if (object != nullptr) {
            auto* const release = static_cast<volatile SessionTransportAttachment*>(object)->release;
            release(object);
        }
        fields->attachments[index].object = nullptr;
    }
    void* const first = fields->unk_a8;
    if (first != nullptr) {
        ReleaseRegistryReply(first);
        fields->unk_a8 = nullptr;
    }
    auto* const second = fields->registry;
    unsigned reply = 0;
    if (second != nullptr) {
        reply = ReleaseRegistryReply(second);
        fields->registry = nullptr;
    }
    fields->unk_c4 = 0;
    return reply;
}

unsigned SessionTransport::DestroyIncoming(SessionTransportPrefix* self) {
    DetachAttachments(self);
    return FreeStorageReply(self);
}

// These proven cdecl1 providers have void public APIs. Tail bridges retain
// their physical full EAX without changing either provider or inventing status.
unsigned SessionTransport::ReleaseRegistryReply(void*) {
    asm volatile("jmp %c[provider]" : : [provider] "i"(&ReleaseSession_84d340) : "memory");
}
unsigned SessionTransport::FreeStorageReply(void*) {
    asm volatile("jmp %c[provider]" : : [provider] "i"(&memory::HeapFree) : "memory");
}

SessionTransportPrefix* SessionTransport::Create() {
    asm volatile("call %c[body]\n\tmov %%eax,%%edx\n\txor %%ecx,%%ecx\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory");
}
unsigned SessionTransport::DetachAttachments(SessionTransportPrefix*) {
    // Copy only the initially read self; callbacks may change original S4.
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&DetachIncoming) : "memory");
}
unsigned SessionTransport::Destroy(SessionTransportPrefix*) {
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&DestroyIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0083ed50, nfs::net::SessionTransport::Create);
NFS_DIAGNOSTIC_CODE(0x0083ed50, nfs::net::SessionTransport::Create);
NFS_BIND_CODE(0x0083e570, nfs::net::SessionTransport::DetachAttachments);
NFS_DIAGNOSTIC_CODE(0x0083e570, nfs::net::SessionTransport::DetachAttachments);
NFS_BIND_CODE(0x0083ed90, nfs::net::SessionTransport::Destroy);
NFS_DIAGNOSTIC_CODE(0x0083ed90, nfs::net::SessionTransport::Destroy);

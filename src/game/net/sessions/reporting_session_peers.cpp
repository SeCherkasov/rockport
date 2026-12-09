#include "game/net/sessions/reporting_session.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {
bool SameText(const char* left, const char* right) {
    for (;;) {
        if (left[0] != right[0]) return false;
        if (left[0] == 0) return true;
        if (left[1] != right[1]) return false;
        if (left[1] == 0) return true;
        left += 2;
        right += 2;
    }
}
}

unsigned long long ReportingSession::PublishIncoming(ReportingSession* self, unsigned cursor) {
    auto* const live = static_cast<volatile ReportingSession*>(self);
    int count = live->peerCount;
    if (count > 0) {
        cursor = reinterpret_cast<unsigned>(self) + 0x244u;
        unsigned index = 0;
        do {
            auto* const slot = reinterpret_cast<volatile unsigned short*>(cursor);
            unsigned value = live->kind;
            *slot = static_cast<unsigned short>(value);
            if (index != 0 && live->peerMode != 1) {
                value &= 0xfffeu;
                *slot = static_cast<unsigned short>(value);
            }
            count = live->peerCount;
            ++index;
            cursor += 0xb0u;
            if (static_cast<int>(index) >= count) break;
        } while (true);
    }
    return static_cast<unsigned>(count) | (static_cast<unsigned long long>(cursor) << 32);
}

unsigned long long ReportingSession::PrepareIncoming(volatile unsigned* input) {
    auto* const self = reinterpret_cast<ReportingSession*>(input[0]);
    auto* const live = static_cast<volatile ReportingSession*>(self);
    const int requested = static_cast<int>(input[2]);
    const int capacity = live->peerCapacity;
    if (requested > capacity) input[2] = static_cast<unsigned>(capacity);
    const int initialCount = static_cast<int>(input[2]);
    live->localPeerIndex = -1;
    input[0] = 0;
    if (initialCount > 0) {
        auto* source = reinterpret_cast<const unsigned char*>(input[1]);
        auto* slot = self->Peer(0);
        for (;;) {
            FillWords(slot, 0, 0x2c);
            CopyWords(slot, source, 0x22);
            const unsigned second = slot->identity.second;
            slot->unk_a8 = -1;
            slot->unk_8c = live->unk_28;
            const unsigned first = slot->identity.first;
            slot->unk_94 = 0x1770;
            using Format = int(char*, int, const char*, ...);
            CodeAt<Format>(0x00846010u)(slot->EndpointText(), 0x20,
                reinterpret_cast<const char*>(NFS_AT(rdata_008C7AAC)), first, second);
            if (SameText(slot->identity.name, self->localName)) {
                const unsigned index = input[0];
                CopyWords(self->localBlock, slot->identity.block, 0x10);
                live->localPeerIndex = static_cast<int>(index);
            }
            const unsigned next = input[0] + 1u;
            const int count = static_cast<int>(input[2]);
            source += 0x88;
            slot = reinterpret_cast<ReportingSessionPeer*>(reinterpret_cast<unsigned char*>(slot) + 0xb0);
            input[0] = next;
            if (static_cast<int>(next) >= count) break;
        }
    }
    const unsigned count = input[2];
    live->peerCount = static_cast<int>(count);
    return reinterpret_cast<unsigned>(self) | (static_cast<unsigned long long>(count) << 32);
}

void NFS_REGPARM3 ReportingSession::Publish(unsigned, ReportingSession*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov %%edx,%%ecx\n\tpop %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&PublishIncoming) : "memory");
}
void ReportingSession::PreparePeers(ReportingSession*, const ReportingPeerRecord*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "mov %%edx,%%ecx\n\tmov %%eax,%%edx\n\tjmp %c[publish]"
        : : [body] "i"(&PrepareIncoming), [publish] "i"(&Publish) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x0085bc10, nfs::net::ReportingSession::Publish);
NFS_DIAGNOSTIC_CODE(0x0085bc10, nfs::net::ReportingSession::Publish);
NFS_BIND_CODE(0x0085bc60, nfs::net::ReportingSession::PreparePeers);
NFS_DIAGNOSTIC_CODE(0x0085bc60, nfs::net::ReportingSession::PreparePeers);

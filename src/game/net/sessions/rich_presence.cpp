#include "game/net/legacy/richpresence.h"
#include "core/hook.h"
#include "game/net/stats/presence_record.h"

namespace nfs::frontend { void* SingletonAt9b4c08(); }

namespace nfs::net {
unsigned RichPresence::Report(unsigned heldTag) {
    // Keep the tag private before copying or calling the singleton. Native
    // argument homes must not become late callback-visible tag sources.
    const volatile unsigned capturedTag = heldTag;
    PresenceRecord snapshot;
    typedef unsigned Word __attribute__((may_alias));
    const auto* const source = reinterpret_cast<const volatile Word*>(this);
    auto* const destination = reinterpret_cast<volatile Word*>(&snapshot);
    // REP MOVSD copies forward before the singleton can mutate the live object.
    for (unsigned index = 0; index != 0x1c; ++index)
        destination[index] = source[index];
    void* const sink = frontend::SingletonAt9b4c08();
    // Only the tag entry exposes these physical bits to its proven ASM client.
    const int reply = PublishRecordLine_78cea0(
        sink, snapshot, __builtin_bit_cast(int, static_cast<unsigned>(capturedTag)));
    return __builtin_bit_cast(unsigned, reply);
}

void RichPresence::SetEventHash(unsigned value) {
    if (eventHash == value) return;
    eventHash = value;
    const unsigned heldTag = tag;
    Report(heldTag);
}

unsigned RichPresence::StoreTagAndReport(unsigned value) {
    tag = value;
    return Report(value);
}

void RichPresence::SetTag(unsigned value) {
    StoreTagAndReport(value);
}

void RichPresence::SetRacing(unsigned value) {
    const unsigned normalized = static_cast<unsigned char>(value) != 0 ? 1u : 0u;
    const unsigned heldTag = tag;
    racing = normalized;
    Report(heldTag);
}

void RichPresence::SetPrivacy(unsigned value) {
    const unsigned normalized = static_cast<unsigned char>(value) != 0 ? 1u : 0u;
    const unsigned heldTag = tag;
    privacy = normalized;
    Report(heldTag);
}

void RichPresence::SetSessionFlag(unsigned value) {
    const unsigned normalized = static_cast<unsigned char>(value) != 0 ? 1u : 0u;
    const unsigned heldTag = tag;
    sessionFlag = normalized;
    Report(heldTag);
}

void NFS_THISCALL RichPresence::SetEventHashEntry(RichPresence* self, unsigned value) {
    self->SetEventHash(value);
}
unsigned NFS_THISCALL RichPresence::SetTagEntry(RichPresence* self, unsigned value) {
    return self->StoreTagAndReport(value);
}
void NFS_THISCALL RichPresence::SetRacingEntry(RichPresence* self, unsigned char value) {
    self->SetRacing(value);
}
void NFS_THISCALL RichPresence::SetPrivacyEntry(RichPresence* self, unsigned char value) {
    self->SetPrivacy(value);
}
void NFS_THISCALL RichPresence::SetSessionFlagEntry(RichPresence* self, unsigned char value) {
    self->SetSessionFlag(value);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00791500, nfs::net::RichPresence::SetEventHashEntry);
NFS_DIAGNOSTIC_CODE(0x00791500, nfs::net::RichPresence::SetEventHashEntry);
NFS_BIND_CODE(0x00791590, nfs::net::RichPresence::SetTagEntry);
NFS_DIAGNOSTIC_CODE(0x00791590, nfs::net::RichPresence::SetTagEntry);
NFS_BIND_CODE(0x007915c0, nfs::net::RichPresence::SetRacingEntry);
NFS_DIAGNOSTIC_CODE(0x007915c0, nfs::net::RichPresence::SetRacingEntry);
NFS_BIND_CODE(0x00791600, nfs::net::RichPresence::SetPrivacyEntry);
NFS_DIAGNOSTIC_CODE(0x00791600, nfs::net::RichPresence::SetPrivacyEntry);
NFS_BIND_CODE(0x00791690, nfs::net::RichPresence::SetSessionFlagEntry);
NFS_DIAGNOSTIC_CODE(0x00791690, nfs::net::RichPresence::SetSessionFlagEntry);

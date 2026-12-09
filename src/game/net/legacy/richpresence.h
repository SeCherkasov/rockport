#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::net {

// Borrowed prefix read and copied by 791500/791590/7915C0/791600/791690.
// Its 0x74 bytes do not establish an allocation extent.
struct RichPresence {
    unsigned char unknown00[0x20];
    volatile unsigned eventHash;
    volatile unsigned racing;
    unsigned char unknown28[0x20];
    volatile unsigned privacy;
    unsigned char unknown4c[0x20];
    volatile unsigned sessionFlag;
    volatile unsigned tag;

    __attribute__((noipa)) void SetEventHash(unsigned value);
    __attribute__((noipa)) void SetTag(unsigned value);
    __attribute__((noipa)) void SetRacing(unsigned value);
    __attribute__((noipa)) void SetPrivacy(unsigned value);
    __attribute__((noipa)) void SetSessionFlag(unsigned value);

    static __attribute__((force_align_arg_pointer, noipa,
                          optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL SetEventHashEntry(RichPresence*, unsigned);
    // Physical publisher reply is consumed by ProcessLobbyLogin. The ordinary
    // setter has no domain result; this entry preserves that native handoff.
    static __attribute__((force_align_arg_pointer, noipa,
                          optimize("no-optimize-sibling-calls")))
    unsigned NFS_THISCALL SetTagEntry(RichPresence*, unsigned);
    static __attribute__((force_align_arg_pointer, noipa,
                          optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL SetRacingEntry(RichPresence*, unsigned char);
    static __attribute__((force_align_arg_pointer, noipa,
                          optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL SetPrivacyEntry(RichPresence*, unsigned char);
    static __attribute__((force_align_arg_pointer, noipa,
                          optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL SetSessionFlagEntry(RichPresence*, unsigned char);

private:
    __attribute__((noipa)) unsigned Report(unsigned heldTag);
    __attribute__((noipa)) unsigned StoreTagAndReport(unsigned value);
};

static_assert(offsetof(RichPresence, eventHash) == 0x20);
static_assert(offsetof(RichPresence, racing) == 0x24);
static_assert(offsetof(RichPresence, privacy) == 0x48);
static_assert(offsetof(RichPresence, sessionFlag) == 0x6c);
static_assert(offsetof(RichPresence, tag) == 0x70);

}  // namespace nfs::net

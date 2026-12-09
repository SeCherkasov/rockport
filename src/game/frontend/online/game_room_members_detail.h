#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/game_room_screen.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend::game_room_members {
template<class T> volatile T& At(void* object, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}
inline void* Settings() { return Global<void*>(NFS_AT_INT(bss_0091CF90)); }
inline void* MessageHub() { return Global<void*>(NFS_AT_INT(publishedFrontendController)); }
inline void* Field(void* object, unsigned offset) { return static_cast<unsigned char*>(object) + offset; }
inline const char* EmptyText() { return reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel)); }

// The member-row datum, not the screen or a network-owned roster entry.
struct __attribute__((may_alias)) MemberRow {
    unsigned table;
    unsigned unk_04, unk_08;
    void* next;
    void* previous;
    unsigned char enabled, unk_15[3];
    unsigned firstPeerValue, secondPeerValue, thirdPeerValue, fourthPeerValue;
    unsigned char selected, forcedReady;
    char name[16];
    unsigned char unk_3a[2];
    int latency;
    unsigned char peerDataReady, unk_41[3];
};
// Shared initialization for both occupied member rows and empty ready rows.
MemberRow* __attribute__((noipa, force_align_arg_pointer)) CreateMemberRow();

static_assert(sizeof(MemberRow) == 0x44);
static_assert(offsetof(MemberRow, next) == 0xc);
static_assert(offsetof(MemberRow, firstPeerValue) == 0x18);
static_assert(offsetof(MemberRow, name) == 0x2a);
static_assert(offsetof(MemberRow, latency) == 0x3c);
static_assert(offsetof(MemberRow, peerDataReady) == 0x40);
} // namespace nfs::frontend::game_room_members

#pragma once

#include <cstddef>

namespace nfs::net {

struct NetworkNameTable;
struct FilteredList;
struct LobbyRosterRecord;

// Public wire-reply argument cells, copied by value at the cdecl boundary.
// HandleUserRecord lends this exact block to the presence reader.
struct LobbyReplyWords {
    unsigned word[6];
};
static_assert(sizeof(LobbyReplyWords) == 0x18);

// Borrowed messaging session, not the separate session-request queue or the
// frontend LobbyCore. Only fields witnessed by the reply handlers are named.
struct __attribute__((may_alias)) LobbySession {
    using Allocate = void*(unsigned bytes);
    using FreeRecord = void(void* record);
    using RetireNotice = void(LobbySession*, void* record, void* context);
    using ConnectionNotice = void(LobbySession*, unsigned* notice, void* context);
    using MemberNotice = void(LobbySession*, void* record, unsigned tag,
                              int value, void* context);
    struct UserResourceSlot {
        char name[0x11];
        unsigned char unk_11[5];
        unsigned char unk_16[0x11];
    };

    Allocate* volatile allocate;
    FreeRecord* volatile freeRecord;
    unsigned char unk_08[8];
    volatile int connectionState;
    unsigned char unk_14[0x0c];
    volatile int allowDottedNames;
    unsigned char unk_24[0x18c];
    volatile int presenceWord;
    unsigned char unk_1b4[0x374];
    volatile int presenceCodeCount;
    char presenceCodes[8];
    unsigned char unk_534[0x394];
    NetworkNameTable* volatile names;
    FilteredList* volatile roster;
    unsigned char unk_8d0[0x14];
    void* volatile connectionContext;
    ConnectionNotice* volatile connectionNotice;
    RetireNotice* volatile retireNotice;
    void* volatile retireContext;
    MemberNotice* volatile memberNotice;
    void* volatile memberContext;
    char pendingName[0x14];
    unsigned char unk_910[0xc0];
    // The native search probes slot 20 too, but only writes slots 0..19.
    UserResourceSlot userResources[21];

    // Cdecl service operations. Their raw entries borrow late public cells and
    // native text/cookie homes; ordinary clients supply their own argument block.
    static FilteredList* RequestRosterLists(LobbySession*, void* callback, void* context)
        __attribute__((noipa, force_align_arg_pointer));
    static int PublishRosterAddition(LobbySession*, const void* record,
        void* callback, void* context, int timeout) __attribute__((noipa, force_align_arg_pointer));
    static int PublishRosterRemoval(LobbySession*, const void* record,
        void* callback, void* context, int timeout) __attribute__((noipa, force_align_arg_pointer));
    static int PublishOwnAddress(LobbySession*, unsigned mode, const char* address,
        void* callback, void* context, int timeout) __attribute__((noipa, force_align_arg_pointer));
    static FilteredList* RequestRosterListsEntry(LobbySession*, void*, void*)
        __attribute__((naked, noipa));
    static int PublishRosterAdditionEntry(LobbySession*, const void*, void*, void*, int)
        __attribute__((naked, noipa));
    static int PublishRosterRemovalEntry(LobbySession*, const void*, void*, void*, int)
        __attribute__((naked, noipa));
    static int PublishOwnAddressEntry(LobbySession*, unsigned, const char*, void*, void*, int)
        __attribute__((naked, noipa));

    static LobbySession* Borrow(void* self) {
        return static_cast<LobbySession*>(self);
    }

    static int __attribute__((noipa, force_align_arg_pointer))
        Announce(LobbySession*, LobbyReplyWords words);
    static int __attribute__((noipa, force_align_arg_pointer))
        Reconcile(LobbySession*, LobbyReplyWords words);
    static void __attribute__((noipa, force_align_arg_pointer))
        HandleUserRecord(LobbySession*, LobbyReplyWords words);
    static int __attribute__((noipa, force_align_arg_pointer))
        HandleTypeRecord(LobbySession*, LobbyReplyWords words);
    static int __attribute__((noipa, force_align_arg_pointer))
        ParseUserResource(LobbySession*, LobbyReplyWords words);
    static void __attribute__((noipa, force_align_arg_pointer))
        SetConnectionState(LobbySession*, int state);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ReadRosterFlags(LobbySession*, LobbyReplyWords words);
    // Complete native EAX: borrowed record pointer, not a boolean result.
    static LobbyRosterRecord* __attribute__((noipa, force_align_arg_pointer))
        MergeRosterRecord(LobbySession*, const LobbyRosterRecord* record);
    // Complete native EAX: the flags actually removed by the requested mask.
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        RetireRosterFlags(LobbySession*, const char* name, unsigned mask);
    // Borrow the same six words whose address HandleUserRecord takes.
    static int __attribute__((noipa, force_align_arg_pointer))
        ReadPresence(LobbySession*, const LobbyReplyWords*, LobbyRosterRecord*);
};

static_assert(sizeof(LobbySession::UserResourceSlot) == 0x27);
static_assert(offsetof(LobbySession::UserResourceSlot, unk_16) == 0x16);
static_assert(offsetof(LobbySession, connectionState) == 0x10);
static_assert(offsetof(LobbySession, freeRecord) == 4);
static_assert(offsetof(LobbySession, allowDottedNames) == 0x20);
static_assert(offsetof(LobbySession, presenceWord) == 0x1b0);
static_assert(offsetof(LobbySession, presenceCodeCount) == 0x528);
static_assert(offsetof(LobbySession, presenceCodes) == 0x52c);
static_assert(offsetof(LobbySession, names) == 0x8c8);
static_assert(offsetof(LobbySession, roster) == 0x8cc);
static_assert(offsetof(LobbySession, connectionContext) == 0x8e4);
static_assert(offsetof(LobbySession, connectionNotice) == 0x8e8);
static_assert(offsetof(LobbySession, retireNotice) == 0x8ec);
static_assert(offsetof(LobbySession, retireContext) == 0x8f0);
static_assert(offsetof(LobbySession, memberNotice) == 0x8f4);
static_assert(offsetof(LobbySession, memberContext) == 0x8f8);
static_assert(offsetof(LobbySession, pendingName) == 0x8fc);
static_assert(offsetof(LobbySession, userResources) == 0x9d0);

} // namespace nfs::net

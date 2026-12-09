#pragma once
#include "core/original.h"
#include <cstddef>
#include "game/net/accounts/personarecord.h"
#include "game/stl/lists/listlink.h"

namespace nfs::net {
// The singleton's ring and embedded reply share their established storage.
class PersonaRecordCache final {
public:
    // Fixed receiver accesses observed in 0x00792920/0x007946A0.
    struct Storage {
        ::nfs::stl::ListLinkPrefix links_00;
        union {
            PersonaRecord member_08;
            struct {
                unsigned char field_08;
                unsigned char unk_09[0x21f];
                unsigned field_228;
            };
        };
        unsigned char field_22c;
        unsigned char unk_22d[3];
        // 0x00799D60 builds text here; 0x007970B0 posts it.
        char* field_230;
        // 0x00799D79..0x00799D9C compare the stored value as signed.
        int field_234;
        unsigned field_238;
        unsigned field_23c;
    };

    // 79A020: publish the session-change status; incoming ECX is unused.
    static void NFS_THISCALL BeginSessionChanges(void* unusedReceiver)
        __attribute__((noipa, force_align_arg_pointer));

    // Null text returns zero; publication returns the full request identifier.
    static unsigned NFS_THISCALL PostStatusText(Storage*)
        __attribute__((noipa, force_align_arg_pointer));
    // SCF=0; incoming ECX is unused, as for BeginSessionChanges.
    static void NFS_THISCALL FinishSessionChanges(void* unusedReceiver)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL SetStatus(Storage*, int value)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL PublishCarParameters(Storage*)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL PublishCeField(Storage*)
        __attribute__((naked, noipa));

    static void NFS_THISCALL PruneUnlisted(Storage* self, const void* table);
    static void NFS_THISCALL Reset(Storage* self);
    // The "LT" reporting field: retain the last published signed latency.
    static unsigned PublishLatency(Storage* self, int latency);
    static unsigned PublishLatencyLocked(int latency);
    static unsigned NFS_THISCALL PublishLatencyEntry(Storage*, int)
        __attribute__((naked, noipa));
    static unsigned NFS_STDCALL PublishLatencyLockedEntry(int)
        __attribute__((naked, noipa));
    // Native thiscall3: full request identifier, zero for own name, -1 on refusal.
    static int NFS_THISCALL FindOrRequest(
        Storage* self, const char* name, void* first, void* second);

    // Native thiscall3, full request identifier; cached local reply answers zero.
    static int NFS_THISCALL RequestSelfReply(
        Storage* self, void* out, void* first, void* second);
    // The identifier is freshly read after unlocking, including the sentinel case.
    static int NFS_THISCALL RefreshMember(
        Storage* self, const char* name, void* first, void* second);
    // Native cdecl3 callbacks; the first incoming word is unused.
    static void HandleMemberReply(int kind, void* message, void* ring);
    static void HandleSelfReply(int kind, void* message, char* context);

private:
    struct CarPublication;
    static void PublishCeFieldIncoming(Storage*, volatile unsigned* frame)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned PublishLatencyArgument(Storage*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned PublishLatencyLockedArgument(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Pruning;
    struct Request;
    struct SelfReplyRequest;
    struct NamedReplyRequest;
    struct MemberReply;
};
static_assert(offsetof(PersonaRecordCache::Storage, field_08) == 8);
static_assert(sizeof(PersonaRecordCache::Storage) == 0x240);
static_assert(offsetof(PersonaRecordCache::Storage, field_228) == 0x228);
static_assert(offsetof(PersonaRecordCache::Storage, field_22c) == 0x22c);
static_assert(offsetof(PersonaRecordCache::Storage, field_230) == 0x230);
static_assert(offsetof(PersonaRecordCache::Storage, field_234) == 0x234);
static_assert(offsetof(PersonaRecordCache::Storage, field_238) == 0x238);
static_assert(offsetof(PersonaRecordCache::Storage, field_23c) == 0x23c);
} // namespace nfs::net

#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/membership_records.h"
#include "game/net/sessions/pending_request.h"
#include "game/string/string.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/accounts/personarecord.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// AnswerCount, AnswerJoin, AnswerMember, AnswerName and others, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A thiscall body with no stack words and a bare `ret`.
// 0x0083A670: cdecl, two words -- the named field of a text record.
// 0x00460C70 bStrCpy: cdecl, two words.
// 0x00460D20 bStrCmp: cdecl, two words.
using Compare7906b0Fn = int(const char* left, const char* right);

}  // namespace
// 0x00652B00: cdecl, one word -- operator delete.
using Delete793000Fn = void* (void* block);
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.
// The request's own callback at +0x18: cdecl, two words.
using Done7950f0Fn = void(void* message, void* context);

// The close every answer callback shares: the lobby's request in flight
// (+0x40), when present -- and, with a non-zero `tag`, only when its +0x08
// is that tag -- gets its own callback (+0x18, context +0x1C) when set, is
// destroyed (0x0078FBC0) and freed (0x00652B00), and +0x40 is cleared.
[[gnu::always_inline]] inline void Finish_7962e0(void* message,
                                                 unsigned tag) {
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    void* const request = At<void*>(lobby, 0x40);
    if (request == nullptr) {
        return;
    }
    if (tag != 0u && At<unsigned>(request, 0x08) != tag) {
        return;
    }
    Done7950f0Fn* const done = At<Done7950f0Fn*>(request, 0x18);
    if (done != nullptr) {
        done(message, At<void*>(request, 0x1c));
    }
    void* const node = At<void*>(lobby, 0x40);
    if (node != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(node);
        ::nfs::memory::runtime::Release(node);
    }
    At<void*>(lobby, 0x40) = nullptr;
}

// The caller's own notice at context +0x14: cdecl, three words.
using Notice7962e0Fn = void(int kind, int zero, void* context);

// 0x007962E0, 153 bytes. The answer callback of a user lookup. With a
// notice set (context +0x14): unless an expected id is kept (+0x1C, -1
// for none) and the answer's "IDENT" field (fallback -2) equals it -- in
// which case nothing else happens -- the notice gets (2, 0, context
// +0x18). Then a 'usea' request in flight is closed. The first word is
// not read. Cdecl, bare `ret`.
void AnswerUser_7962e0(int /*kind*/, void* message, void* context) {
    if (At<Notice7962e0Fn*>(context, 0x14) != nullptr) {
        if (At<int>(context, 0x1c) != -1) {
            const char* const field = ::nfs::net::ParameterLookup::Find(
                reinterpret_cast<const char*>(At<void*>(message, 0x10)),
                reinterpret_cast<const char*>(NFS_AT(rdata_008B6EB0)));
            if (::nfs::str::ParseInt(field, -2) ==
                At<int>(context, 0x1c)) {
                return;
            }
        }
        Notice7962e0Fn* const notice = At<Notice7962e0Fn*>(context, 0x14);
        if (notice != nullptr) {
            notice(2, 0, At<void*>(context, 0x18));
        }
    }
    Finish_7962e0(message, 0x75736561u);
}

// 0x00796380, 135 bytes. The answer callback of a join: sets context
// +0x108, +0x100 and +0x104 to -1 and clears byte +0x10C; an answer whose
// +0x0C is zero or 'join' clears the 0x35 words at +0x1C and sets the
// first to -1. Then the request in flight is closed. The first word is
// not read. Cdecl, bare `ret`.
void AnswerJoin_796380(int /*kind*/, void* message, void* context) {
    At<int>(context, 0x108) = -1;
    At<int>(context, 0x100) = -1;
    At<int>(context, 0x104) = -1;
    At<unsigned char>(context, 0x10c) = 0u;
    const unsigned tag = At<unsigned>(message, 0x0c);
    if (tag == 0u || tag == 0x6a6f696eu) {
        char* const block = static_cast<char*>(context) + 0x1c;
        ::nfs::FillWords(block, 0u, 0x35u);
        At<int>(block, 0x00) = -1;
    }
    Finish_7962e0(message, 0u);
}

// 0x00796410, 190 bytes. The answer callback of a count query, only while
// a request is in flight. A zero +0x0C (success) stores the answer's
// field 0x008B6EB8 (fallback 0) at context +0xF4 and runs the notice
// (+0x14) with (2, 0, +0x18); a non-zero count then leaves the request
// open (`ja` at 0x00796470). Otherwise the request is closed. The first
// word is not read. Cdecl, bare `ret`.
void AnswerCount_796410(int /*kind*/, void* message, void* context) {
    if (At<void*>(::nfs::net::LobbyCore::Global(), 0x40) ==
        nullptr) {
        return;
    }
    if (At<unsigned>(message, 0x0c) == 0u) {
        const char* const field = ::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(At<void*>(message, 0x10)),
            reinterpret_cast<const char*>(NFS_AT(rdata_008B6EB8)));
        At<int>(context, 0xf4) =
            ::nfs::str::ParseInt(field, 0);
        Notice7962e0Fn* const notice = At<Notice7962e0Fn*>(context, 0x14);
        if (notice != nullptr) {
            notice(2, 0, At<void*>(context, 0x18));
        }
        if (At<unsigned>(context, 0xf4) != 0u) {
            return;
        }
    }
    Finish_7962e0(message, 0u);
}
// 0x0083B210: cdecl, four words -- copies a field's text, or the fallback.

// 0x007965E0, 149 bytes. The answer callback of a profile query: on
// success (+0x0C zero) and with no 0x008B6ECC field in the answer's text
// (+0x10), copies its 0x008B4CBC field into context +0x0C (0x24 bytes,
// fallback 0x00890978); with that field present, empties context +0x0C.
// Then the request in flight is closed. The first word is not read.
// Cdecl, bare `ret`.
void AnswerProfile_7965e0(int /*kind*/, void* message, char* context) {
    if (At<unsigned>(message, 0x0c) == 0u) {
        if (static_cast<void*>(const_cast<char*>(::nfs::net::ParameterLookup::Find(
                reinterpret_cast<const char*>(At<void*>(message, 0x10)),
                reinterpret_cast<const char*>(NFS_AT(rdata_008B6ECC))))) == nullptr) {
            void* const field = static_cast<void*>(const_cast<char*>(::nfs::net::ParameterLookup::Find(
                reinterpret_cast<const char*>(At<void*>(message, 0x10)),
                reinterpret_cast<const char*>(NFS_AT(nameFieldToken)))));
            ::nfs::net::ParameterValueReader::Read(
                static_cast<const char*>(field),
                context + 0x0c,
                0x24,
                reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        } else {
            context[0x0c] = 0;
        }
    }
    Finish_7962e0(message, 0u);
}

// 0x00794790: cdecl, no words -- the session singleton.
using Session796c20Fn = char*();

// 0x00796C20, 148 bytes. The answer callback of a name lookup: on success
// (+0x0C zero), when the session (0x00794790) is live (first word), the
// name is non-empty and fewer than four names are kept (+0x84), copies it
// into the next 0x20-byte slot at +0x04 and counts it. Empties the name
// either way, then closes the request in flight. The first word is not
// read. Cdecl, bare `ret`.
void AnswerName_796c20(int /*kind*/, void* message, char* name) {
    if (At<unsigned>(message, 0x0c) == 0u) {
        char* const session =
            ::nfs::CodeAt<Session796c20Fn>(0x00794790u)();
        if (At<unsigned>(session, 0x00) != 0u && name != nullptr &&
            name[0] != 0 && At<int>(session, 0x84) < 4) {
            ::nfs::str::Copy(
                session + At<int>(session, 0x84) * 0x20 + 0x4, name);
            At<int>(session, 0x84) = At<int>(session, 0x84) + 1;
        }
    }
    name[0] = 0;
    Finish_7962e0(message, 0u);
}

// 0x00845BF0: cdecl, two words -- rebuilds a member from an answer text.

// 0x00797140, 220 bytes. The answer callback of a member update: on
// success (+0x0C zero) copies the answer's 0x008B6F0C field into a zeroed
// 16-byte name (0x0083B210, fallback 0x00890978) and, for the first node of
// the ring given as context whose name (+0x10) equals it, rebuilds the
// member at +0x08 from the answer's text (0x00845BF0) and clears +0x24C.
// Then the request in flight is closed. The first word is not read. Cdecl,
// bare `ret`.
struct PersonaRecordCache::MemberReply {
    void* message;
    void* ring;
    char* name;

    void ReadName() {
        void* const field = static_cast<void*>(const_cast<char*>(::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(At<void*>(message, 0x10)),
            reinterpret_cast<const char*>(NFS_AT(rdata_008B6F04, 0x8)))));
        ::nfs::net::ParameterValueReader::Read(
            static_cast<const char*>(field),
            name,
            0x10,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    }

    void Apply() {
        for (char* node = At<char*>(ring, 0x0); node != ring;
             node = At<char*>(node, 0x0)) {
            if (::nfs::Named<Compare7906b0Fn>(&::nfs::str::Compare)(node + 0x10,
                                                            name) == 0) {
                LobbyMemberRecord::Read(
                    reinterpret_cast<LobbyMemberRecord*>(node + 0x08),
                    At<const char*>(message, 0x10));
                At<unsigned>(node, 0x24c) = 0u;
                break;
            }
        }
    }
};

__attribute__((force_align_arg_pointer))
void PersonaRecordCache::HandleMemberReply(int /*kind*/, void* message, void* ring) {
    if (At<unsigned>(message, 0x0c) == 0u) {
        char name[0x10] = {};
        MemberReply reply{message, ring, name};
        reply.ReadName();
        reply.Apply();
    }
    Finish_7962e0(message, 0u);
}

// 0x00797220, 102 bytes. The answer callback of our own profile: on
// success (+0x0C zero) loads the context's member at +0x08 from the
// answer's text (0x007939E0) and sets byte +0x22C. Then the request in
// flight is closed. The first word is not read. Cdecl, bare `ret`.
__attribute__((force_align_arg_pointer))
void PersonaRecordCache::HandleSelfReply(int /*kind*/, void* message, char* context) {
    if (At<unsigned>(message, 0x0c) == 0u) {
        PersonaRecord::LoadReply(
            reinterpret_cast<PersonaRecord*>(context + 0x08),
            static_cast<const char*>(At<void*>(message, 0x10)));
        At<unsigned char>(context, 0x22c) = 1u;
    }
    Finish_7962e0(message, 0u);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007962e0, nfs::net::AnswerUser_7962e0);
NFS_DIAGNOSTIC_CODE(0x007962e0, nfs::net::AnswerUser_7962e0);
NFS_BIND_CODE(0x00796380, nfs::net::AnswerJoin_796380);
NFS_DIAGNOSTIC_CODE(0x00796380, nfs::net::AnswerJoin_796380);
NFS_BIND_CODE(0x00796410, nfs::net::AnswerCount_796410);
NFS_DIAGNOSTIC_CODE(0x00796410, nfs::net::AnswerCount_796410);
NFS_BIND_CODE(0x007965e0, nfs::net::AnswerProfile_7965e0);
NFS_DIAGNOSTIC_CODE(0x007965e0, nfs::net::AnswerProfile_7965e0);
NFS_BIND_CODE(0x00796c20, nfs::net::AnswerName_796c20);
NFS_DIAGNOSTIC_CODE(0x00796c20, nfs::net::AnswerName_796c20);
NFS_BIND_CODE(0x00797140, nfs::net::PersonaRecordCache::HandleMemberReply);
NFS_DIAGNOSTIC_CODE(0x00797140, nfs::net::PersonaRecordCache::HandleMemberReply);
NFS_BIND_CODE(0x00797220, nfs::net::PersonaRecordCache::HandleSelfReply);
NFS_DIAGNOSTIC_CODE(0x00797220, nfs::net::PersonaRecordCache::HandleSelfReply);

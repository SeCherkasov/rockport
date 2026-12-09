#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SubmitRequest, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

}  // namespace

// 0x0079B0E0. thiscall with four stack arguments and `ret 0x10`.
//
// It refuses -- with -1 -- an empty name, an object whose word at +8 is not
// -1, and either of the two settings named 'iojg' and 'ercg' held by the object
// 0x00794F80 answers with, when that setting is anything but -1. The lookup is
// the same both times: the cached entry at +0x40 first, then the ring at +0x30
// walked until it comes back to its own head.
//
// What it sends is a kilobyte of text built by four calls that each append a
// key and a value: the name, the byte at 0x0089F6FC as MAXSIZE, the byte at
// +4 of the second argument as MINSIZE, and 0x40000 as SYSFLAGS when the byte
// at +0xD of that argument is one -- nothing otherwise.
//
// The buffer is a thousand and twenty-four bytes cleared by `rep stos` and it
// is written out here as the same instructions: a loop would become a call to
// `memset`, and there is no C library beside the game.
int NFS_THISCALL SubmitRequest_79b0e0(void* self, const char* name,
                                      void* record, int first, int second) {
    unsigned char* const object = static_cast<unsigned char*>(self);

    if (name == nullptr || *name == '\0') {
        return -1;
    }
    if (Read<int>(object, 8) != -1) {
        return -1;
    }

    for (int pass = 0; pass < 2; ++pass) {
        const unsigned tag = pass == 0 ? 0x676a6f69u : 0x67637265u;
        unsigned char* const owner =
            reinterpret_cast<unsigned char*>(::nfs::net::LobbyCore::Global());

        int held = -1;
        bool found = false;

        unsigned char* const cached = Read<unsigned char*>(owner, 0x40);
        if (cached != nullptr && Read<unsigned>(cached, 8) == tag) {
            held = Read<int>(cached, 0x20);
            found = true;
        } else {
            unsigned char* const head = owner + 0x30;
            unsigned char* step = Read<unsigned char*>(head, 0);
            while (step != head) {
                if (Read<unsigned>(step, 8) == tag) {
                    held = Read<int>(step, 0x20);
                    found = true;
                    break;
                }
                step = Read<unsigned char*>(step, 0);
            }
        }

        if (found && held != -1) {
            return -1;
        }
    }

    char text[0x400];
    text[0] = '\0';
    {
        void* tail = text + 1;
        unsigned words = 0xff;
        __asm__ volatile("rep stosl\n\t"
                         "stosw\n\t"
                         "stosb"
                         : "+D"(tail), "+c"(words)
                         : "a"(0)
                         : "memory");
    }

    using PutString = int(char*, int, const char*, const char*);
    using PutInteger = int (char*, int, const char*, int);

    ::nfs::net::PutEscapedParameter(
        text, 0x400, reinterpret_cast<const char*>(NFS_AT(nameFieldToken)), name);
    ::nfs::net::ParameterTextEditor::PutInteger(
        text, 0x400, reinterpret_cast<const char*>(NFS_AT(rdata_008B6FE0)),
        ReadAt<unsigned char>(NFS_AT(lobbySharedLimits)));
    ::nfs::net::ParameterTextEditor::PutInteger(
        text, 0x400, reinterpret_cast<const char*>(NFS_AT(rdata_008B6E88)),
        Read<unsigned char>(record, 4));
    ::nfs::net::ParameterTextEditor::PutInteger(
        text, 0x400, reinterpret_cast<const char*>(NFS_AT(rdata_008B6E9C)),
        Read<unsigned char>(record, 0x0d) == 1 ? 0x40000 : 0);

    void* const owner = ::nfs::net::LobbyCore::Global();
    return ::nfs::net::PendingRequestList::AllocateAndLink(owner, 0x67637265u, text,
        reinterpret_cast<unsigned>(&RosterOwnerPrefix::RoomJoinReplyEntry), self,
        static_cast<unsigned>(first), static_cast<unsigned>(second), 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079b0e0, nfs::net::SubmitRequest_79b0e0);
NFS_DIAGNOSTIC_CODE(0x0079b0e0, nfs::net::SubmitRequest_79b0e0);

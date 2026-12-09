#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/legacy/documentparserprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void DigestRanges_845f00(const char* text, int length, void* into, int room);;
using DigestRanges_845f00Fn = void(const char* text, int length, void* into, int room);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net



// Batch 15, thirty-ninth file.

// 0x008359A0 is entered with three registers at once and two stack arguments:
// esi is the object it reads through (`mov ecx,[esi]`), edi the buffer it
// writes into (`push edi` to 0x0083C880) and ebx the tag it compares against
// 0x70657273 -- none of the three written before it is read. preserve.h carries
// one register per thunk, so this shape is written out here. eax is free: the
// first instruction of the target is a call, and what that one reaches opens on
// `mov al,ds:0x9C36D4`.
#define LOCAL_PASS_ESI_EDI_EBX_CDECL2(returns, name, params, target) \
    __attribute__((naked)) returns name params {                      \
        __asm__ volatile("push %%esi\n\t"                             \
                         "push %%edi\n\t"                             \
                         "push %%ebx\n\t"                             \
                         "mov 0x18(%%esp), %%esi\n\t"                 \
                         "mov 0x1c(%%esp), %%edi\n\t"                 \
                         "mov 0x20(%%esp), %%ebx\n\t"                 \
                         "push 0x14(%%esp)\n\t"                       \
                         "push 0x14(%%esp)\n\t"                       \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"          \
                         "call *%%eax\n\t"                            \
                         "lea 0x8(%%esp), %%esp\n\t"                  \
                         "pop %%ebx\n\t"                              \
                         "pop %%edi\n\t"                              \
                         "pop %%esi\n\t"                              \
                         "ret" ::"i"(target));                        \
        __builtin_unreachable();                                      \
    }

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

using CopyTextFn = int (char*, int, const char*);
using SplitFn = void(char*, int, void*, int);

}  // namespace

// The line the fields are read out of arrives in ebx; the two on the stack are
// the run of four rooms and the name to read.
NFS_PASS_EBX_CDECL_R(2, void, ReadRooms,
                     (char*, const char*, const char*), 0x00835920u)

LOCAL_PASS_ESI_EDI_EBX_CDECL2(void, Post,
                               (int, const void*, void*, char*, unsigned),
                               0x008359a0u)

// ---------------------------------------------------------------------------
// 0x00835E00 -- the handler that answers the authentication exchange.
//
// It is never called by name: 0x008360C0 and 0x00836260 hand its address to
// 0x008406C0 along with the session, so its shape is the shape of that
// registration -- three stack arguments, of which the first is never read, the
// second the message and the third the session. Nothing is answered; every one
// of its five ways out leaves eax as the cookie check found it.
//
// The message carries its text at +0x10 and a tag at +0xC. A tag at all means
// something went wrong: 'asot' and 'shar' each write their own number into the
// run at +0x18 and stop the session, and any other tag puts it into state 2.
//
// With no tag the message is an answer: the name is read out of NAME, the four
// rooms out of PERSONAS, and CPAT, when it is there, is split into the list at
// +0x8C8. What happens next is the count at +0xFC -- no personas at all is the
// end of the exchange, and one or more sends the INIT and PERS fields back.
void Answer_835e00([[maybe_unused]] void* unused, void* message,
                   void* session) {
    const char* const text = At<const char*>(message, 0x10);
    if (text != nullptr) {
        ::nfs::str::bytes::CopyTerminated(&At<char>(session, 0x190),
                                               0x200, text);
    } else {
        At<char>(session, 0x190) = 0;
    }
    At<int>(session, 0x18c) = At<int>(message, 0xc);

    const int tag = At<int>(message, 0xc);
    if (tag != 0) {
        if (tag == 0x746f7361 || tag == 0x73686172) {
            const int slot = At<int>(session, 0x58);
            if (slot < 0xf) {
                At<int>(session, 0x18u + static_cast<unsigned>(slot) * 4u) =
                    tag == 0x746f7361 ? 3 : 4;
            }
            At<int>(session, 0x5c) = 0;
            At<char>(session, 0x8e9) = 0;
            return;
        }
        At<char>(session, 0x8e9) = 0;
        At<int>(session, 0x5c) = 2;
        At<int>(session, 0x60) = -1;
        return;
    }

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(At<const char*>(message, 0x10),
                                                Text(NFS_AT(nameFieldToken))),
        &At<char>(session, 0x390), 0x14, Text(NFS_AT(sharedZeroSentinel)));

    char* const rooms = &At<char>(session, 0x7c);
    ReadRooms(rooms, Text(NFS_AT(rdata_008C6270)), At<const char*>(message, 0x10));

    const char* const pattern = ::nfs::net::ParameterLookup::Find(
        At<const char*>(message, 0x10), Text(NFS_AT(rdata_008C6268)));
    if (pattern != nullptr) {
        char held[0x100];
        ::nfs::net::ParameterValueReader::Read(pattern, held, 0x100,
                                               Text(NFS_AT(sharedZeroSentinel)));
        ::nfs::Named<::nfs::net::DigestRanges_845f00Fn>(&::nfs::net::DigestRanges_845f00)(held, -1,
                                            &At<char>(session, 0x8c8), 0x21);
    }

    if (At<int>(session, 0xfc) > 1 && At<char>(session, 0x8ea) == 0) {
        At<int>(session, 0xfc) = 1;
    }

    if (At<int>(session, 0xfc) == 0) {
        At<char>(session, 0x8e9) = 0;
        At<int>(session, 0x5c) = 2;
        At<int>(session, 0x60) = -1;
        At<int>(message, 0xc) = 0x64617368;
        At<int>(session, 0x18c) = 0x64617368;
        return;
    }

    const bool ready = (At<int>(session, 0xfc) == 1 &&
                        At<char>(session, 0x8ea) == 0) ||
                       At<char>(session, 0x8e9) == 1;
    if (!ready) {
        const int slot = At<int>(session, 0x58);
        if (slot < 0xf) {
            At<int>(session, 0x18u + static_cast<unsigned>(slot) * 4u) = 5;
        }
        At<int>(session, 0x5c) = 0;
        return;
    }

    char* const out = &At<char>(session, 0x5c8);
    char carried[0x20];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(out, Text(NFS_AT(initFieldToken))),
        carried, 0x20, Text(NFS_AT(sharedZeroSentinel)));
    const char first = carried[0];
    out[0] = 0;
    if (first != 0) {
        ::nfs::net::PutEscapedParameter(out, 0x300, Text(NFS_AT(initFieldToken)),
                                               carried);
    }

    const char* const persona =
        At<int>(session, 0xfc) == 1 ? rooms : &At<char>(session, 0x140);
    ::nfs::net::PutEscapedParameter(out, 0x300, Text(NFS_AT(rdata_008B6D40)),
                                           persona);

    Post(0x300, reinterpret_cast<const void*>(&DocumentParserRuntimePrefix::LoadDescription),
         session, out,
         0x70657273u);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00835e00, nfs::net::Answer_835e00);
NFS_DIAGNOSTIC_CODE(0x00835e00, nfs::net::Answer_835e00);

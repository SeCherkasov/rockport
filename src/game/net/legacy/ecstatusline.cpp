#include "game/net/original_data/presence_text_records.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net



// 0x00846A70 -- publish the session's own status line, and remember what was
// published so that the next turn can say whether anything moved.
//
// The subsystem is `net`: the object is the lobby session of
// src/game/net/rooms/roomrequests.cpp -- its live connection is at +0x0C and the
// message goes out through 0x008521B0, the same sender every builder in that
// file ends with -- and every field written here is a `\name\value` pair of the
// EA online protocol.
//
// The object, so far as this body touches it:
//   +0x000C  void*      the live connection
//   +0x01B0  unsigned   a word published as "P" when it is not zero
//   +0x01D4  char[]     the product name, published as "PROD"
//   +0x02D4  char[0x100] the status text this body appends "EX" and "P" to
//   +0x03D4  char[]     the extra text, published as "EXTR" when it is not empty
//   +0x0454  char[]     the line the message is built out of
//   +0x04D4  int        set means "ATTR J"
//   +0x04D8  int        one means "ATTR D"
//   +0x04DC  int        the value of "EX"
//   +0x04E0  int        cleared once the message has gone out
//   +0x0D6C  char[0x200] the snapshot of what went out last time
//
// The comparison at the end is against that snapshot, and the field it adds --
// "NXBL", one -- is added when the two AGREE. Read the branch and not the
// shape: `test eax,eax` on the inlined compare at 0x00846C82 is followed by
// `jne` around the write, so an answer of zero, which is what the compare gives
// for two equal strings, is the one that reaches it.
//
// What is compared is not the message itself but a normalised copy of it: the
// "STAT" field is pulled out, its own "EX" entry -- the counter, which moves on
// every turn -- is dropped from it, and the remainder is put back. Without that
// the two would never agree.
//
// The four-character code 0x50534554 is written here as the bytes lie, which
// is how the disassembler shows it; read the other way round it is the request
// name PSET.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before the return. We do
// not reproduce it, the same choice as src/game/net/rooms/roomrequests.cpp.

// ---------------------------------------------------------------------------
// The call shape.
//
// The body takes nothing on the stack: `sub esp,0x604` and two pushes account
// for the whole frame, the cookie sits at the top of it, and the first
// meaningful instruction is `mov eax,[edi+0x4dc]` with edi never written. Both
// callers hold the object there across the call -- 0x0084870B reads
// `[edi+0x4e0]` two instructions before `call 0x846a70` and 0x00849776 reads
// the same field -- so edi is the one argument and the convention is cdecl
// with none on the stack.
//
// No calling convention C++ knows delivers edi, so the replacement is a naked
// thunk: push the register as the body's first stack argument, call, drop the
// copy, return. It is the shape of the NFS_TAKE_ family in
// src/core/preserve.h, written out here because that header carries no
// single-edi form yet. The marker below is what `make livein` reads off the
// head to learn that this replacement does receive edi; it expands to nothing.
#ifndef NFS_TAKES_EDI_CDECL
#define NFS_TAKES_EDI_CDECL
#endif

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The addresses of .rdata literals, taken through a barrier so that GCC does
// not fold one into a neighbour it happens to abut.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A980 -- cdecl, four stack words. Ours: nfs::net::ParameterTextEditor::PutInteger.

// 0x0083AFB0 -- cdecl, four stack words. Ours:
// nfs::net::BinaryParameter::WriteEscapedWord.

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x0083A630 -- cdecl, three stack words. Ours:
// nfs::str::bytes::CopyTerminated; the size is the whole destination.

// 0x007C64E0 -- cdecl, three stack words. Ours:
// ::nfs::str::bytes::CopyPadded; note the reversed argument order against the
// one above.
// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.


// 0x008521B0 -- cdecl, five stack words, plain `ret`. Ours:
// nfs::net::OutgoingMessageStream::Append. A length of -1 means "measure it".

constexpr unsigned kLink = 0x000cu;
constexpr unsigned kEscaped = 0x01b0u;
constexpr unsigned kProduct = 0x01d4u;
constexpr unsigned kStatus = 0x02d4u;
constexpr unsigned kExtra = 0x03d4u;
constexpr unsigned kLine = 0x0454u;
constexpr unsigned kJoinable = 0x04d4u;
constexpr unsigned kDetached = 0x04d8u;
constexpr unsigned kCounter = 0x04dcu;
constexpr unsigned kDue = 0x04e0u;
constexpr unsigned kSnapshot = 0x0d6cu;

constexpr unsigned kCodePSET = 0x50534554u;

constexpr int kTextBytes = 0x200;
constexpr int kFieldBytes = 0x100;

// The compare the original has inline at 0x00846C55, kept inline here: a
// library call where the original makes none is what `make calls` counts. The
// barrier on each cursor is what stops GCC recognising the loop as `strcmp`.
bool SameText(const char* left, const char* right) {
    for (;;) {
        left = ::nfs::Opaque(left);
        right = ::nfs::Opaque(right);
        if (*left != *right) {
            return false;
        }
        if (*left == '\0') {
            return true;
        }
        ++left;
        ++right;
    }
}

void PublishStatusLineBody(void* session) {
    char* const status = &At<char>(session, kStatus);

    ::nfs::net::ParameterTextEditor::PutInteger(status, kFieldBytes,
                                             Text(NFS_AT(rdata_008C6E9C, 0x8)),
                                             At<int>(session, kCounter));
    if (At<unsigned>(session, kEscaped) != 0u) {
        ::nfs::net::BinaryParameter::WriteEscapedWord(
            status, kFieldBytes, Text(NFS_AT(presencePKey)),
            At<unsigned>(session, kEscaped));
    }

    char text[kTextBytes];
    ::nfs::str::bytes::CopyTerminated(text, kTextBytes,
                                           &At<char>(session, kLine));

    if (status[0] != '\0') {
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Text(NFS_AT(rdata_008B6D8C)), status);
    }

    // A single blank is what the product field carries when the session has no
    // name of its own. The original writes the two bytes of it as one word at
    // 0x00846B07 and leaves the rest of the buffer as the frame had it.
    char product[kFieldBytes];
    product[0] = ' ';
    product[1] = '\0';
    if (At<char>(session, kProduct) != '\0') {
        ::nfs::str::bytes::CopyPadded(
            product, &At<char>(session, kProduct), kFieldBytes);
    }
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Text(NFS_AT(rdata_008B6DC0)), product);

    if (At<char>(session, kExtra) != '\0') {
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Text(NFS_AT(rdata_008C6EA8)),
                                                &At<char>(session, kExtra));
    }
    if (At<int>(session, kDetached) == 1) {
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Text(NFS_AT(rdata_008B6E64)),
                                                Text(NFS_AT(rdata_008C6CE4, 0x14)));
    }
    if (At<int>(session, kJoinable) != 0) {
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Text(NFS_AT(rdata_008B6E64)),
                                                Text(NFS_AT(rdata_008C6EC0, 0x8)));
    }

    // The normalised copy: the counter inside "STAT" is what moves every turn,
    // so it is dropped before the two are held against each other.
    char copy[kTextBytes];
    ::nfs::str::bytes::CopyTerminated(copy, kTextBytes, text);

    char pulled[kFieldBytes];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6D8C))),
        pulled, kFieldBytes, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterTextEditor::Remove(pulled, Text(NFS_AT(rdata_008C6E9C, 0x8)));
    ::nfs::net::ParameterTextEditor::Remove(copy, Text(NFS_AT(rdata_008B6D8C)));
    ::nfs::net::PutEscapedParameter(copy, kTextBytes,
                                            Text(NFS_AT(rdata_008B6D8C)), pulled);

    if (SameText(copy, &At<char>(session, kSnapshot))) {
        ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                                 Text(NFS_AT(rdata_008C6EC0)), 1);
    }
    ::nfs::str::bytes::CopyTerminated(&At<char>(session, kSnapshot),
                                           kTextBytes, copy);

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, kLink)),
                                           kCodePSET, 0, text, -1);
    At<int>(session, kDue) = 0;
}

}  // namespace

NFS_TAKES_EDI_CDECL __attribute__((naked)) void PublishStatusLine_846a70(
    void* /*session*/) {
    __asm__ volatile("push %%edi\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0x4(%%esp), %%esp\n\t"
                     "ret" ::"i"(&PublishStatusLineBody));
    __builtin_unreachable();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00846a70, nfs::net::PublishStatusLine_846a70);
NFS_DIAGNOSTIC_CODE(0x00846a70, nfs::net::PublishStatusLine_846a70);

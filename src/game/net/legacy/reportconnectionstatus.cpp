#include "game/net/transport/ipv4_socket_address.h"
#include "game/string/formatting/formatter.h"
#include "game/net/http/http_fetch.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::sweep53 {
}  // namespace nfs::sweep53



namespace nfs::net {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// One byte read through inline asm. The walks below are the strlen and strcat
// MSVC spelled out inside 0x00864730; written as plain C loops GCC at -O3
// recognises them and emits calls to `strlen` and `memcpy`, and the original makes
// no call there. Reading through the asm hides the shape of the loop
// from that recogniser while reaching exactly the same byte.
inline unsigned ReadByte(const char* at) {
    unsigned value;
    __asm__ volatile("movzbl (%1), %0" : "=r"(value) : "r"(at) : "memory");
    return value;
}

unsigned TextLength(const char* text) {
    const char* cursor = text;
    while (ReadByte(cursor) != 0u) {
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text);
}

// The tail of 0x00864730: walk `text` to its terminator, then copy `extra`
// over it, terminator included. The original counts `strlen(extra) + 1` bytes
// -- the pointer it subtracts has already stepped past the NUL -- and moves
// them with `rep movsd` plus a `rep movsb` remainder. One `rep movsb` reaches
// the same bytes.
void AppendText(char* text, const char* extra) {
    void* out = text + TextLength(text);
    const void* in = extra;
    unsigned left = TextLength(extra) + 1u;
    __asm__ volatile("rep movsb" : "+D"(out), "+S"(in), "+c"(left) : : "memory");
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00864730 -- posts the session's connection status to the lobby server.
//
// cdecl, `ret` with no operand, three stack arguments, and the answer in eax
// is read: 0 when the request went out, -1 when the status index is out of
// range. Both callers (0x0085C070 and 0x0085C510) sit right on that answer.
//
// The status index selects a string from the two-entry table at 0x0090D4F0.
// The original guards it with `cmp eax,1; jle` -- a *signed* test, so a
// negative index reads in front of the table. That is reproduced as written:
// it is the original's bound, and narrowing it here would change which
// callers get an answer.
//
// Session layout as this body reads it:
//   +0x008  the address 0x0083FAF0 turns into the dotted text of %s
//   +0x014  the port, %d
//   +0x058  the game feature id, a string in place, %s
//   +0x0B8  handed to 0x00863AA0 in edx
//   +0x0D8  handed to 0x00863AA0 as its second stack argument
//   +0x0E0  handed to 0x00863AA0 as its first stack argument
//   +0x018  handed to 0x00863AA0 as its fourth stack argument
//   +0x238  set to 4 on the way out -- the state the answer leaves behind
//
// Two frame buffers, and their sizes are the ones the original's frame gives
// them: 0x20 bytes at ebp-0xA4 for the latency clause and 0x80 bytes at
// ebp-0x84 for the request line the clause is appended to.
//
// The odd shape in the middle is MSVC's, not ours: three of the four varargs
// of the `sprintf` are pushed *before* the call to 0x0083FAF0, that call gets
// its single argument pushed on top, and only that one word is popped after
// it. So 0x0083FAF0 takes one argument, not four, and the six words the
// `add esp,0x18` removes are the whole `sprintf` frame.
//
int ReportConnectionStatus_864730(void* session, int status, int latency) {
    if (status > 1) {
        return -1;
    }

    const char** table = reinterpret_cast<const char**>(NFS_AT(data_0090D4F0));
    __asm__("" : "+r"(table));
    const char* statusText = table[status];

    char detail[0x20];
    char text[0x80];

    const char* addressText = IPv4SocketAddress::FormatHostWord(At<unsigned>(session, 0x08));

    using FormatFn = int(char*, const char*, ...);
    FormatFn* format = &::nfs::str::format::PrintfFormatter::PrintBuffer;
    format(text, reinterpret_cast<const char*>(NFS_AT(rdata_008C8404)), addressText,
           At<int>(session, 0x14), statusText,
           static_cast<unsigned char*>(session) + 0x58);

    if (latency >= 0) {
        format(detail, reinterpret_cast<const char*>(NFS_AT(rdata_008C83F8)), latency);
        AppendText(text, detail);
    }

    HttpFetch::PostForm(static_cast<unsigned char*>(session) + 0xe0,
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0xb8),
        At<int>(session, 0xd8), reinterpret_cast<const char*>(NFS_AT(rdata_008C83E4)),
        reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0x18), text);

    At<int>(session, 0x238) = 4;
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00864730, nfs::net::ReportConnectionStatus_864730);
NFS_DIAGNOSTIC_CODE(0x00864730, nfs::net::ReportConnectionStatus_864730);

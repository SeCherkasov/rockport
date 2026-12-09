#include "game/video/subtitles/subtitle_shared_text.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/network_word_order.h"
#include "game/net/transport/stream_cipher_pair.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Batch 15, seventh file. Three bodies out of the session band: the reset of a
// session's working store, the opening of a query, and the assembly of a
// status line.
//
// The last two open with the /GS cookie -- `mov eax,ds:0x906980` into the top
// of the frame and `call 0x007D6CB0` before every `ret`. That is a check on
// our own frame and nothing the game can observe, so it is dropped.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The zero fills the originals do with `rep stos`. Written as a C loop or as
// a run of stores GCC at -O3 turns them into `memset`, and the original makes
// no call there; the instruction the original uses reaches the same bytes.
void ClearWords(void* start, unsigned words) {
    void* cursor = start;
    unsigned left = words;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(left)
                     : "a"(0u)
                     : "memory");
}

// One byte read through inline asm, so that GCC cannot recognise the walk and
// emit a call to `strlen`.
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

}  // namespace

// ---------------------------------------------------------------------------
// 0x00852440 -- opens a query on a socket object and, when the object already
// carries an address, sends the first packet.
//
// cdecl, `ret` with no operand, four stack arguments, and the answer is read:
// -1 when the object is already in use, 0 otherwise.
//
// Object layout as this body writes it:
//   +0x00  non-zero means already in use
//   +0x04  a word set to two; the three words after it and +0x10 cleared
//   +0x06  a word: the port, byte-swapped by 0x0083FA50
//   +0x08  the address, byte-swapped by 0x0083FA70
//   +0x1C  0x40 bytes: the name, copied with a limit of 0x3F, or cleared
//   +0x5B  cleared when a name was copied -- the terminator of the 0x3F copy
//   +0x5C  set to two
//   +0x60  cleared
//   +0x8C  a word, cleared
//   +0x8E  a word: non-zero means the address at +0x90 is worth sending to
//   +0xE4  the send state 0x0085A9D0 is given
//
// The four zero words at +0x04 and the word 2 written over the first of them
// are folded here into a half-word 2 at +0x04 and a half-word 0 at +0x06: the
// bytes are the ones the original leaves, and writing the word and then the
// half-word through two different types is exactly what strict aliasing lets
// GCC reorder.
int OpenQuery_852440(void* object, const char* name, unsigned address,
                     unsigned port) {
    if (At<int>(object, 0x00) != 0) {
        return -1;
    }

    if (At<void*>(object, 0x7c) != nullptr) {
        ::nfs::memory::HeapFree(At<void*>(object, 0x7c));
        At<void*>(object, 0x7c) = nullptr;
    }

    At<unsigned short>(object, 0x04) = 2;
    At<unsigned short>(object, 0x06) = 0;
    At<unsigned>(object, 0x08) = 0;
    At<unsigned>(object, 0x0c) = 0;
    At<unsigned>(object, 0x10) = 0;

    At<unsigned>(object, 0x08) = NetworkWordOrder::Reverse32(address);
    At<unsigned short>(object, 0x06) =
        NetworkWordOrder::Reverse16(static_cast<unsigned short>(port));

    if (name != nullptr) {
        using CopyTextFn = void(char*, const char*, unsigned);
        ::nfs::str::bytes::CopyPadded(
            static_cast<char*>(object) + 0x1c, name, 0x3f);
        At<char>(object, 0x5b) = 0;
    } else {
        ClearWords(static_cast<unsigned char*>(object) + 0x1c, 0x10u);
    }

    At<int>(object, 0x5c) = 2;
    At<int>(object, 0x60) = 0;
    At<unsigned short>(object, 0x8c) = 0;

    if (At<unsigned short>(object, 0x8e) == 0) {
        return 0;
    }

    char state[0x20];
    char packet[0x34];

    using PrepareFn = int(void*, char*, char*);
    if (::nfs::CodeAt<PrepareFn>(0x0085a990u)(
            static_cast<unsigned char*>(object) + 0x90, state, packet) <= 0) {
        At<unsigned short>(object, 0x8e) = 0;
        return 0;
    }

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(object), 0x3f746963u, 0, packet, 0x34);

    StreamCipherPair::Initialize(
        static_cast<unsigned char*>(object) + 0xe4, state);
    return 0;
}

// ---------------------------------------------------------------------------
// 0x00847320 -- builds the status line of a session and stamps it into the
// session's outgoing packet.
//
// cdecl, `ret` with no operand, six stack arguments, and the answer is a
// constant zero. The line is assembled in a frame buffer of 0x100 bytes, and
// every append is given a limit of 0xFA rather than the buffer's own size --
// that margin is the original's and is kept.
//
// The arguments, in the order the body reads them:
//   +0x04  the session
//   +0x08  a name appended under the key at 0x008B68C4
//   +0x0C  a four-character code; when it is 'PRSG' a second block of the
//          session is appended under the key at 0x008C6E94
//   +0x10  a string appended under the key at 0x008C6EDC, but only when it is
//          not empty
//   +0x14  when it is exactly one, the constant text at 0x008C2774 is appended
//          under the key at 0x008C6ED4
//   +0x18  formatted into the line through 0x0083A980
//
// The buffer is emptied by writing its first byte before the first append,
// which is what makes every append after it grow one line rather than several.
int BuildStatusLine_847320(void* session, void* name, unsigned code,
                           const char* answer, int present, unsigned detail) {

    char text[0x100];
    text[0] = 0;


    ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0xfa)), reinterpret_cast<const char*>(NFS_AT(rdata_008C6EE4)),
           reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0x6b4));

    if (code == 0x47525350u) {
        ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0xfa)), reinterpret_cast<const char*>(NFS_AT(rdata_008C6E94)),
               reinterpret_cast<const char*>(static_cast<unsigned char*>(session) + 0x128));
    }

    ::nfs::net::ParameterTextEditor::PutInteger(
        text, __builtin_bit_cast(int, static_cast<unsigned>(0xfa)), reinterpret_cast<const char*>(NFS_AT(rdata_008C6CE4, 0x10)), __builtin_bit_cast(int, detail));

    ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0xfa)), reinterpret_cast<const char*>(NFS_AT(rdata_008B68C4)), reinterpret_cast<const char*>(name));

    if (TextLength(answer) != 0u) {
        ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0xfa)), reinterpret_cast<const char*>(NFS_AT(rdata_008C6EDC)), answer);
    }

    if (present == 1) {
        ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0xfa)), reinterpret_cast<const char*>(NFS_AT(rdata_008C6ED4)),
               ::nfs::video::RoomFieldY());
    }

    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, 0x0c)), code, 0, text,
                                        -1);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852440, nfs::net::OpenQuery_852440);
NFS_DIAGNOSTIC_CODE(0x00852440, nfs::net::OpenQuery_852440);
NFS_BIND_CODE(0x00847320, nfs::net::BuildStatusLine_847320);
NFS_DIAGNOSTIC_CODE(0x00847320, nfs::net::BuildStatusLine_847320);

#include "game/memory/runtime_memory.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"




// 0x00794420 -- 270 bytes, cdecl, bare `ret`, two stack arguments.
//
// Callers: 0x00797390, 0x00797450, 0x007A06B0, 0x007A0D10.
//
// The first argument is a bit writer: the head resets it with four stores --
// `mov BYTE PTR [eax],0x0` at 0x00794431, two zero words at 0x00794434 and
// 0x0079443A and `mov BYTE PTR [eax+0x408],0x1` at 0x00794440. A 0x400-byte
// payload with a position pair behind it and a flag byte at the end.
//
// The second is the sentinel of an intrusive doubly linked list: `mov ebx,
// DWORD PTR [eax]` / `cmp ebx,eax` at 0x0079444B..0x0079444D leaves the loop
// at once when the head points at itself, and the tail at 0x0079451F asks the
// same question again. Next lives at +0x00 and previous at +0x04, which is
// what the unlink at 0x00794507..0x00794511 says: `[prev] = next` and
// `[next+4] = prev`.
//
// Every node carries a bit reader of its own at +0x0C and a bit count in the
// half word at +0x0A. The body moves those bits into the writer and drops the
// node:
//
//   * 0x00794459..0x0079446F takes the half word and shifts it right by three,
//     so `whole` is how many whole bytes the node holds. Only the low byte of
//     the shifted value is kept (`movzx edi,dl`).
//   * 0x00794481..0x007944A3 pulls those bytes out one at a time --
//     `call 0x0078A3A0` with the reader at `ebx+0xc` in ecx, a zeroed scratch
//     word and a count of eight -- and parks each in a local buffer. The word
//     is zeroed before every read (`mov DWORD PTR [esp+0x1c],0x0`), so only
//     the byte the reader wrote survives.
//   * 0x007944B0..0x007944C3 pushes the same bytes into the writer through
//     `call 0x0078A310`, again eight at a time.
//   * 0x007944C9..0x007944FD is the tail. It runs only when the two bytes at
//     +0x08 and +0x09 are equal, and only when `byte[+0x0A] - whole * 8` is
//     not zero -- that is, when the count was not a whole number of bytes.
//     The leftover bits go across in one read and one write, and this read
//     takes the whole scratch word rather than its low byte
//     (`mov edx,DWORD PTR [esp+0x14]` at 0x007944F4).
//
// The local buffer is zeroed in one go at 0x0079445F..0x00794472: a byte, then
// 0x3C words through `rep stos`, then a half word. 243 bytes, and the frame
// (0x104 after `and esp,0xfffffff8`) has room for nothing else but the two
// scratch slots below it.
//
// The freeing at 0x00794512 goes through the five-byte relay 0x00652B00,
// pushed and cleaned by the caller -- one stack word, cdecl.

namespace nfs::net {
namespace {

using FreeFn = void* (void*);

// How much of the frame the fill at 0x0079445F..0x00794472 covers.
constexpr unsigned kScratchBytes = 243u;

inline unsigned char* Bytes(void* p) {
    return static_cast<unsigned char*>(p);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(Bytes(base) + offset);
}

}  // namespace

void PackQueuedBitBlocks_794420(void* writer, void* list) {
    auto* const record = static_cast<BitStreamRecord*>(writer);
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;

    void* node = At<void*>(list, 0);
    if (node == list) {
        return;
    }

    do {
        unsigned char scratch[kScratchBytes];
        // The three stores the original's fill is spelled as: a byte, 0x3C
        // words, a half word. Written as a loop GCC would hand it to memset,
        // where the original makes no call at all.
        scratch[0] = 0;
        ::nfs::FillWords(scratch + 1, 0u, 0x3cu);
        scratch[241] = 0;
        scratch[242] = 0;

        const unsigned bits = At<unsigned short>(node, 0x0a);
        const unsigned char whole = static_cast<unsigned char>(bits >> 3);
        void* reader = Bytes(node) + 0x0c;

        for (unsigned i = 0; i < whole; ++i) {
            unsigned taken = 0u;
            ::nfs::net::BitStreamRecord::Read(reader, &taken, 8);
            scratch[i] = static_cast<unsigned char>(taken);
        }

        for (unsigned i = 0; i < whole; ++i) {
            ::nfs::net::BitStreamRecord::Write(writer, scratch[i], 8);
        }

        if (Bytes(node)[8] == Bytes(node)[9]) {
            const unsigned char left = static_cast<unsigned char>(
                static_cast<unsigned char>(Bytes(node)[0x0a]) -
                static_cast<unsigned char>(whole << 3));
            if (left != 0) {
                unsigned taken = 0u;
                ::nfs::net::BitStreamRecord::Read(reader, &taken, left);
                ::nfs::net::BitStreamRecord::Write(writer, taken, left);
            }
        }

        void* const doomed = At<void*>(list, 0);
        void* const next = At<void*>(doomed, 0);
        void* const previous = At<void*>(doomed, 4);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        ::nfs::memory::runtime::Release(doomed);

        node = At<void*>(list, 0);
    } while (node != list);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00794420, nfs::net::PackQueuedBitBlocks_794420);
NFS_DIAGNOSTIC_CODE(0x00794420, nfs::net::PackQueuedBitBlocks_794420);

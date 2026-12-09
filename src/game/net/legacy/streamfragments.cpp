#include "game/memory/runtime_memory.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"



// Two bodies from the online layer, 0x00792300 and 0x00793F50. What they have
// in common is the bit stream the network code passes everything through, so
// the shape of that object is written down once here rather than three times
// below.
//
// -- the bit stream --------------------------------------------------------
//
// It is 0x409 bytes, padded to 0x40C, and the game builds it both on the stack
// and inside heap records:
//
//   +0x000  data[0x400]  the bytes
//   +0x400  written      how many bits have been put in
//   +0x404  read         how many bits have been taken out
//   +0x408  a flag byte, set to 1 by every construction in the image
//
// Construction is four stores -- data[0] = 0, written = 0, read = 0, flag = 1
// -- and never a fill of the whole array. Four thiscall entry points work on
// it, and each takes two stack arguments and cleans them itself (`ret 8`):
//
//   0x0078A310  Put(value, bit_count)
//   0x0078A3A0  Take(void* into, bit_count)
//   0x0078A510  PutBytes(const void* from, byte_count)
//   0x0078F940  TakeBytes(void* into, byte_count)
//
// -- bits to bytes ---------------------------------------------------------
//
// Both bodies turn a bit count into a byte count the same long way: multiply
// by 0.125, call the runtime's `_ftol` at 0x007C4B80 to truncate, compare the
// truncation against the float, and truncate again after adding one. That is
// `ceil`, and it is spelled here as `ceil` rather than as a call: `_ftol` takes
// its argument in st(0) and no C++ declaration says that, so calling it would
// need a thunk. A cast to int truncates towards zero exactly as `_ftol` does,
// and the product is exact for every bit count the game can hold, since 0.125
// is a power of two.
//
// The comparison keeps its polarity for a reason: `test ah,0x5` + `jp` skips
// the increment both when the truncation is already at or above the value and
// when the two are incomparable. Written as `truncated < scaled` a NaN answers
// false and the increment is skipped, which is what the original does.
//
// -- calls by address ------------------------------------------------------
//
// Every call is `CodeAt` on the address the original names. The module gives an
// address up when a neighbouring plugin has written over it, and on a given-up
// address the neighbour's code is the code that must run.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The zero fill the original writes as `rep stos DWORD` plus a trailing word.
// Two hundred and forty-three bytes are too many to write out, and spelled as
// a loop at -O3 GCC hands them to memset, a call the original does not
// make.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

// 0x00652AD0, a five byte jump into the allocator at 0x007C66D0.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

inline void PutBits(void* stream, unsigned value, int bits) {
    ::nfs::net::BitStreamRecord::Write(
        stream, value, bits);
}

inline void TakeBits(void* stream, void* into, int bits) {
    ::nfs::net::BitStreamRecord::Read(
        stream, into, bits);
}

inline void PutBytes(void* stream, const void* from, int count) {
    ::nfs::net::BitStreamRecord::WriteBytes(
        stream, from, count);
}

inline void TakeBytes(void* stream, void* into, int count) {
    ::nfs::net::BitStreamRecord::ReadBytes(
        stream, into, count);
}

// `ceil(bits / 8)`, written the way the original computes it. See the note at
// the head of the file for why the comparison reads this way round.
inline int CeilBytes(int bits) {
    const float scaled = static_cast<float>(bits) * 0.125f;
    int whole = static_cast<int>(scaled);
    if (static_cast<float>(whole) < scaled) {
        ++whole;
    }
    return whole;
}

// The four stores every construction of the stream makes. Nothing clears
// data[]; only its first byte is touched.
inline void OpenStream(void* stream) {
    auto* const record = static_cast<::nfs::net::BitStreamRecord*>(stream);
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
}

inline int BitsLeft(const void* stream) {
    const auto* const record = static_cast<const ::nfs::net::BitStreamRecord*>(stream);
    const unsigned difference = static_cast<unsigned>(record->field_400) -
                                static_cast<unsigned>(record->field_404);
    int result;
    __builtin_memcpy(&result, &difference, 4);
    return result;
}

}  // namespace

// 0x00792300 -- take one fragment of a split message off the wire and hang it
// on the tail of a list.
//
// cdecl, `ret 0`, two arguments. Four callers (0x00797390, 0x00797450,
// 0x007A06B0, 0x007A0D10) and each of them tests the answer.
//
// The record it allocates is 0x418 bytes:
//
//   +0x00  next      -- the list is circular through a sentinel
//   +0x04  prev
//   +0x08  index     -- which fragment of the message this is, from the wire
//   +0x09  count     -- how many fragments the message has, from the wire
//   +0x0a  length    -- a sixteen bit field, from the wire
//   +0x0c  stream    -- the bit stream above, holding the payload
//
// The first read off the wire has no destination that survives it: the caller
// has already taken the message id, which is `Global<int>(0x009B46D4)` bits
// wide, and this skips the rest of that byte before the header proper. The
// original reads it into the same scratch word the three header fields use and
// then overwrites it, which is why the scratch is cleared before every one of
// the four reads rather than once.
//
// The allocation is not checked before it is written through. That is the
// original's behaviour and it is kept: the module is built with
// -fno-delete-null-pointer-checks so that a path the game only takes when the
// heap is already gone stays the path it is.
//
// The answer is "this was the last fragment": index equal to count. The
// original computes it with `sub`/`neg`/`sbb`/`inc`, which leaves the whole of
// eax defined, so the answer is an int and not a byte.
int TakeFragment_792300(void* wire, void* list) {
    void* const record = Allocate(0x418u);
    if (record != nullptr) {
        OpenStream(static_cast<unsigned char*>(record) + 0x0c);
    }

    unsigned scratch = 0;
    TakeBits(wire, &scratch, 8 - NFS_OBJ(bss_009B45A8, .bit_count));

    scratch = 0;
    TakeBits(wire, &scratch, 8);
    At<unsigned char>(record, 0x08) = static_cast<unsigned char>(scratch);

    scratch = 0;
    TakeBits(wire, &scratch, 8);
    At<unsigned char>(record, 0x09) = static_cast<unsigned char>(scratch);

    scratch = 0;
    TakeBits(wire, &scratch, 16);
    At<unsigned short>(record, 0x0a) = static_cast<unsigned short>(scratch);

    // 0xf3 bytes, cleared exactly as the original clears them: one byte, sixty
    // words, one word.
    unsigned char payload[0xf3];
    payload[0] = 0;
    ZeroWords(payload + 1, 0x3c);
    payload[0xf1] = 0;
    payload[0xf2] = 0;

    void* const stream = static_cast<unsigned char*>(record) + 0x0c;

    const int whole = CeilBytes(BitsLeft(wire));
    if (whole > 0) {
        TakeBytes(wire, payload, whole);
        PutBytes(stream, payload, whole);
    }

    // Whatever is left over after the whole bytes. The original spells the
    // eight bit case out separately and moves the value through a byte rather
    // than through a word; the bits that reach the stream are the same, and
    // the two paths are kept apart because that is what the branch says.
    const int trailing = BitsLeft(wire);
    if (trailing == 8) {
        scratch = 0;
        TakeBits(wire, &scratch, trailing);
        PutBits(stream, static_cast<unsigned char>(scratch), trailing);
    } else if (trailing > 0) {
        scratch = 0;
        TakeBits(wire, &scratch, trailing);
        PutBits(stream, scratch, trailing);
    }

    void* const tail = At<void*>(list, 0x04);
    At<void*>(tail, 0x00) = record;
    At<void*>(list, 0x04) = record;
    At<void*>(record, 0x00) = list;
    At<void*>(record, 0x04) = tail;

    return (At<unsigned char>(record, 0x08) == At<unsigned char>(record, 0x09))
               ? 1
               : 0;
}

// 0x00793F50 -- put one whole bit stream back on the wire as message 5.
//
// cdecl, `ret 0`, one argument, no callers in the image; its twin at
// 0x00794020 does the same for message 0x0D with the trailing flag set, and
// the two share one over-wide body in our database -- see the note in the
// report. Only the first of them is replaced here.
//
// The message opens with the id, which is not the literal 5 but 5 clamped into
// the window the session negotiated and then made relative to its base:
//
//   base  = Global<int>(0x009B46D8)
//   limit = Global<int>(0x009B46DC)
//   id    = min(max(5, base), limit) - base
//
// and is written in `Global<int>(0x009B46D4)` bits, the same width the reader
// above skips past. What follows is the payload byte by byte, `ceil(bits / 8)`
// of them, each written as eight bits so that the stream stays byte aligned.
//
// 0x007921D0 is the send: cdecl, three arguments, and it is the one that turns
// the assembled stream into a packet.
// 0x007A0A80 is the same body against the other send, 0x0079FF50.
template <unsigned SendAt>
void PostStream(const void* payload) {
    ::nfs::net::BitStreamRecord stream;
    OpenStream(&stream);

    const int base = NFS_OBJ(bss_009B45A8, .low);
    int identifier = 5;
    if (base > identifier) {
        identifier = base;
    }
    const int limit = NFS_OBJ(bss_009B45A8, .high);
    if (identifier > limit) {
        identifier = limit;
    }
    PutBits(&stream, static_cast<unsigned>(identifier - base),
            NFS_OBJ(bss_009B45A8, .bit_count));

    const int whole = CeilBytes(reinterpret_cast<const ::nfs::net::BitStreamRecord*>(payload)->field_400);
    for (int index = 0; index < whole; ++index) {
        PutBits(&stream, static_cast<const unsigned char*>(payload)[index], 8);
    }

    ::nfs::CodeAt<void(int, void*, int)>(SendAt)(5, &stream, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00792300, nfs::net::TakeFragment_792300);
NFS_DIAGNOSTIC_CODE(0x00792300, nfs::net::TakeFragment_792300);
NFS_BIND_CODE(0x00793f50, nfs::net::PostStream<0x007921d0u>);
NFS_DIAGNOSTIC_CODE(0x00793f50, nfs::net::PostStream<0x007921d0u>);
NFS_BIND_CODE(0x007a0a80, nfs::net::PostStream<0x0079ff50u>);
NFS_DIAGNOSTIC_CODE(0x007a0a80, nfs::net::PostStream<0x0079ff50u>);

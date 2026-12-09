#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"



// 0x00794180 -- cut a bit stream into fixed-size packets, build one node per
// packet, and hang them all off the end of a circular list.
//
// cdecl, `ret`: three stack arguments reached through `ebp` because the body
// aligns its own stack with `and esp,0xFFFFFFF8`. It answers nothing.
//
//   [ebp+0x08]  a channel number, clamped and re-based below
//   [ebp+0x0C]  the source: [0x400] bits in it, [0x404] bits already taken
//   [ebp+0x10]  the list head; its +0x04 is the tail
//
// -- how many packets --------------------------------------------------------
//
// 0x00890F14 is the bits-to-bytes scale and 0xF3 -- 243 -- is how many bytes
// one packet carries:
//
//   bytes = ceil(source[0x400] * <0x00890F14>)
//   total = (unsigned char)(bytes / 243) + 1            -- byte arithmetic
//   if (bytes % 243 + total * 5 > 243) ++total          -- byte arithmetic
//   if (total == 0) return
//
// The five bytes per packet are its header -- index, count and the two of the
// length word -- so a payload that fills the last packet exactly needs one
// more. Both steps are `inc al` and `add al,cl`, and the guard is `cmp al,1 ;
// jb`, unsigned: a count that wraps past 255 leaves with nothing built rather
// than looping forever. That is written out as the byte arithmetic it is.
//
// The ceiling is spelled through the CRT's `_ftol` twice, and both spellings
// matter: `fst DWORD PTR` puts a *narrowed* copy in a slot while the
// unnarrowed value stays on the register stack for the truncation, and the
// comparison that decides whether to add one is against the narrowed copy.
// Rounding the wrong one of the two moves the packet boundary by a byte on
// exactly the inputs where it matters.
//
// -- one packet --------------------------------------------------------------
//
// 0x00652AD0 is a jump into the allocator at 0x007C66D0; 0x418 bytes come back,
// or nothing. Four fields are initialised -- +0x0C, +0x40C, +0x410, +0x414 --
// and the header at +0x08, +0x09 and +0x0A is filled as the packet is written.
//
// When the allocation fails the body carries on with a null node and writes
// through `node + 0x0C`, which is the address 0x0000000C. That is what the
// original does on that path and it is reproduced rather than guarded: a guard
// here would be a different program, and what it would hide is the allocator
// having already gone. Every such address is computed as an integer and only
// then made a pointer, so that nothing in the middle is a null pointer the
// compiler is entitled to reason about.
//
// 0x0078A310 is thiscall on the writer at node+0x0C, `ret 0x8`, `(value,
// width)`; 0x0078A3A0 is thiscall on the *source*, `ret 0x8`, `(out, width)`.
// The pair is a bit writer and a bit reader over the same protocol.
//
// -- the header --------------------------------------------------------------
//
//   channel = min(max(arg0, <0x009B46D8>), <0x009B46DC>) - <0x009B46D8>
//   write(channel, <0x009B46D4>)
//   write(0, 8 - <0x009B46D4>)
//   node[0x08] = index ; write(offset, 8)
//   node[0x09] = total ; write(total, 8)
//
// `offset` and `index` both start at one and both step by one at the bottom of
// the loop; they are separate slots in the original and stay separate here.
//
//   length = (index >= total) ? source[0x400] - source[0x404] : 0x770
//   node[0x0A] = (short)length ; write((short)length, 16)
//
// 0x770 is 1904 bits, which is 238 bytes: 243 less the five of header. Every
// packet but the last carries a full payload; the last carries what is left.
// The value written is the sign-extended register, `movsx eax,ax`, and not a
// re-read of the field -- with a null node there is no field to re-read.
//
// -- the payload -------------------------------------------------------------
//
//   chunk = (index < total) ? 0xEE : ceil((source[0x400] - source[0x404])
//                                          * <0x00890F14>)
//   if (index == total && chunk > 0) --chunk
//
// 0xEE is 238, the same full payload as the length above, and the decrement on
// the last packet is what leaves its trailing partial byte to the tail below.
//
// The 243-byte scratch is cleared with the original's own instructions -- a
// byte, then `rep stos DWORD` sixty times from one past it, then a word --
// rather than with a loop or an assignment, because at -O3 either of those
// becomes a call to memset and the original makes no call there.
//
// Then `chunk` bytes are read out of the source eight bits at a time into that
// scratch and written into the packet in a second pass. The original re-reads
// the bound out of its slot on every step of both passes; nothing writes that
// slot inside either loop, so the bound is `chunk` throughout.
//
// Finally, on the last packet only, whatever bits remain -- `source[0x400] -
// source[0x404]`, now a count under eight -- move across in one read and one
// write of that width.
//
// -- the list ----------------------------------------------------------------
//
//   tail = head[0x04]
//   tail[0x00] = node ; head[0x04] = node ; node[0x04] = tail ; node[0x00] = head
//
// in that order, which matters in that `tail[0x00]` is written before the head
// is repointed. With a null node this is where the null goes in.

namespace nfs::net {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
inline T& At(unsigned base, unsigned offset) {
    return *reinterpret_cast<T*>(base + offset);
}

// Each original DWORD SUB wraps before its signed x87/read width use.
inline int RemainingBits(const BitStreamRecord* record) {
    const unsigned difference = static_cast<unsigned>(record->field_400) -
                                static_cast<unsigned>(record->field_404);
    int result;
    __builtin_memcpy(&result, &difference, 4);
    return result;
}


// The ceiling the original spells twice: truncate, compare the answer against
// the *narrowed* copy of the input, step by one when it fell short, truncate
// again. `test ah,0x5 ; jp` skips the step on everything but strictly less, so
// an unordered comparison leaves the truncation standing.
inline int CeilThroughCrt(long double value) {
    const float narrowed = static_cast<float>(value);
    long double stepped = static_cast<long double>(::nfs::math::IntegerConversion::ToInt32(value));
    if (stepped < narrowed) {
        stepped += Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    }
    return ::nfs::math::IntegerConversion::ToInt32(stepped);
}

// `mov BYTE PTR [x],0 ; mov ecx,0x3C ; lea edi,[x+1] ; rep stos DWORD ; stos
// WORD` -- 243 bytes, written as the instructions the original uses.
inline void ClearPayload(unsigned char* payload) {
    payload[0] = 0;
    void* to = payload + 1;
    unsigned count = 0x3cu;
    __asm__ __volatile__("rep stosl\n\tstosw"
                         : "+D"(to), "+c"(count)
                         : "a"(0u)
                         : "memory");
}

inline void WriteBits(unsigned writer, int value, int width) {
    ::nfs::net::BitStreamRecord::Write(
        reinterpret_cast<void*>(writer), value, width);
}

// 0x0078A3A0 -- thiscall on the source, `ret 0x8`.
inline void ReadBits(void* source, unsigned* out, int width) {
    ::nfs::net::BitStreamRecord::Read(
        source, out, width);
}

}  // namespace

void SplitStreamIntoPackets_794180(int channel, void* source, void* list) {
    auto* const sourceRecord = static_cast<BitStreamRecord*>(source);
    const unsigned listBase = reinterpret_cast<unsigned>(list);

    const long double measured =
        static_cast<long double>(sourceRecord->field_400) *
        Global<const float>(NFS_AT(earlySharedFloatOneEighth));
    const int bytes = CeilThroughCrt(measured);

    unsigned char total = static_cast<unsigned char>(bytes / 0xf3 + 1);
    const int spare = bytes % 0xf3;
    total = static_cast<unsigned char>(
        total + ((spare + static_cast<int>(total) * 5 > 0xf3) ? 1 : 0));

    if (total < 1u) {
        return;
    }

    const unsigned totalWide = total;

    unsigned char index = 1;
    unsigned offset = 1;

    do {
        // 0x00652AD0 -- a jump into the allocator; 0x418 bytes or nothing.
        const unsigned node = reinterpret_cast<unsigned>(
            ::nfs::memory::runtime::Allocate(0x418u));
        if (node != 0) {
            auto* const record = reinterpret_cast<BitStreamRecord*>(node + 0x0cu);
            record->payload[0] = 0;
            record->field_400 = 0;
            record->field_404 = 0;
            record->field_408 = 1;
        }
        // Deliberately unguarded from here on, as the original is.
        const unsigned writer = node + 0x0cu;

        const int floorValue = NFS_OBJ(bss_009B45A8, .low);
        const int ceilValue = NFS_OBJ(bss_009B45A8, .high);
        int picked = channel;
        if (picked < floorValue) {
            picked = floorValue;
        }
        if (picked > ceilValue) {
            picked = ceilValue;
        }
        WriteBits(writer, picked - floorValue, NFS_OBJ(bss_009B45A8, .bit_count));
        WriteBits(writer, 0, 8 - NFS_OBJ(bss_009B45A8, .bit_count));

        At<unsigned char>(node, 0x08) = index;
        WriteBits(writer, static_cast<int>(offset), 8);
        At<unsigned char>(node, 0x09) = total;
        WriteBits(writer, static_cast<int>(totalWide), 8);

        int length;
        if (index >= total) {
            length = RemainingBits(sourceRecord);
        } else {
            length = 0x770;
        }
        const short packed = static_cast<short>(length);
        At<short>(node, 0x0a) = packed;
        WriteBits(writer, packed, 0x10);

        int chunk;
        if (index < total) {
            chunk = 0xee;
        } else {
            const long double left =
                static_cast<long double>(RemainingBits(sourceRecord)) *
                Global<const float>(NFS_AT(earlySharedFloatOneEighth));
            chunk = CeilThroughCrt(left);
        }
        if (index == total && chunk > 0) {
            --chunk;
        }

        unsigned char payload[0xf3];
        ClearPayload(payload);

        for (int i = 0; i < chunk; ++i) {
            unsigned slot = 0;
            ReadBits(source, &slot, 8);
            payload[i] = static_cast<unsigned char>(slot);
        }

        for (int i = 0; i < chunk; ++i) {
            WriteBits(writer, payload[i], 8);
        }

        if (index == total) {
            const int rest =
                RemainingBits(sourceRecord);
            if (rest != 0) {
                unsigned slot = 0;
                ReadBits(source, &slot, rest);
                WriteBits(writer, static_cast<int>(slot), rest);
            }
        }

        const unsigned tail = At<unsigned>(listBase, 0x04);
        At<unsigned>(tail, 0x00) = node;
        At<unsigned>(listBase, 0x04) = node;
        At<unsigned>(node, 0x04) = tail;
        At<unsigned>(node, 0x00) = listBase;

        ++index;
        ++offset;
    } while (index <= total);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00794180, nfs::net::SplitStreamIntoPackets_794180);
NFS_DIAGNOSTIC_CODE(0x00794180, nfs::net::SplitStreamIntoPackets_794180);

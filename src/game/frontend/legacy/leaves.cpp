#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/legacy/class_008a2cf0.h"
#include "game/frontend/legacy/class_008a2cf8.h"
#include "game/frontend/packages/fepackagelist.h"
#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/original_data/objects.h"

// The plain run at 0x005B2100..0x005B4130, taken as one file.
//
// What holds it together is not a subsystem -- it is that none of these bodies
// leaves its own object. They are the leaves of the block the surrounding code
// is built from: surgery on a doubly linked list, a walk over a chunked blob, a
// bitmap of thirty-two slots handed out and taken back, four-word integer
// vectors added and subtracted, four flavours of string compare, and a row of
// bounds-checked field accessors. Nothing here allocates, nothing here calls
// out into the game, and every address the code names is one the original names
// on the same instruction.
//
// The one call that leaves the file is the copy at 0x005B2CA0, which the
// original does with `rep movs`. It goes to ::nfs::memory::Copy by name and
// not through OriginalAt: our own jump already stands at 0x007C4840, so the
// address would come straight back to us.
//
// Five of the bodies sit behind a thunk out of core/preserve.h. Their originals
// leave ecx (or edx) alone and GCC does not, and the caller of 0x005B2320 is
// the plain case of what that costs: `mov ecx,esi`, `call 0x005B2320`, and then
// `call 0x005C5180`, which is a thiscall on the same object and takes `this`
// out of the ecx the first call was supposed to have left standing.


namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// Doubly linked list
// ---------------------------------------------------------------------------

// Copy one node's two links out of another. The original leaves `this` in eax.
void* NFS_THISCALL CopyLinks_5b27f0(void* self, void* source) {
    At<void*>(self, 0x4) = At<void*>(source, 0x4);
    At<void*>(self, 0x8) = At<void*>(source, 0x8);
    return self;
}

// Lay the list out end to end: each node is told where its own bytes start,
// and the running total is the size at +0x18 of everything before it. `this`
// is dead after the first turn of the loop -- the original reuses ecx for the
// size -- so nothing is written back to the list itself.
void NFS_THISCALL AssignRunningOffsets_5b2cd0(void* self) {
    void* node = At<void*>(self, 0x1c);
    unsigned running = 0;
    while (node != nullptr) {
        const unsigned size = At<unsigned>(node, 0x18);
        At<unsigned>(node, 0x1c) = running;
        node = At<void*>(node, 0x4);
        running += size;
    }
}

// The same walk without the writing: the sum of the sizes at +0x18.
unsigned NFS_THISCALL TotalSize_5b2cf0(void* self) {
    void* node = At<void*>(self, 0x1c);
    unsigned total = 0;
    while (node != nullptr) {
        total += At<unsigned>(node, 0x18);
        node = At<void*>(node, 0x4);
    }
    return total;
}

// ---------------------------------------------------------------------------
// Chunked blobs
// ---------------------------------------------------------------------------

// Copy the payload at +0x20 out, as many bytes as +0x18 says. The original
// does it with `rep movs`; a loop of our own would be turned back into a call
// to memcpy that has nowhere to go, so the copy goes through our replacement
// of the game's own memcpy instead. That call is also why the body is behind a
// thunk: `rep movs` leaves edx alone and a call does not.
void NFS_THISCALL CopyPayloadOutBody(void* self, void* destination) {
    const unsigned size = At<unsigned>(self, 0x18);
    if (size == 0) {
        return;
    }
    void* const source = At<void*>(self, 0x20);
    if (source == nullptr) {
        return;
    }
    ::nfs::memory::Copy(destination, source, size);
}

NFS_KEEP_EDX_THISCALL_R(1, void, CopyPayloadOut_5b2ca0, (void*, void*),
                        CopyPayloadOutBody)

// ---------------------------------------------------------------------------
// Four word integer vectors
// ---------------------------------------------------------------------------

// Add into a third object. Every one of the eight words is read before any of
// the four is written, which is what lets the original be called with the
// result naming one of its own operands.
unsigned* NFS_THISCALL AddFour_5b2e30(void* self, unsigned* result, const unsigned* other) {
    const unsigned sum2 = other[2] + At<unsigned>(self, 0x8);
    const unsigned sum1 = other[1] + At<unsigned>(self, 0x4);
    const unsigned sum0 = other[0] + At<unsigned>(self, 0x0);
    const unsigned sum3 = other[3] + At<unsigned>(self, 0xc);
    result[0] = sum0;
    result[1] = sum1;
    result[2] = sum2;
    result[3] = sum3;
    return result;
}

// Subtract into a third object, with the same care about reading first.
unsigned* NFS_THISCALL SubtractFour_5b2ea0(void* self, unsigned* result, const unsigned* other) {
    const unsigned difference2 = At<unsigned>(self, 0x8) - other[2];
    const unsigned difference1 = At<unsigned>(self, 0x4) - other[1];
    const unsigned difference0 = At<unsigned>(self, 0x0) - other[0];
    const unsigned difference3 = At<unsigned>(self, 0xc) - other[3];
    result[0] = difference0;
    result[1] = difference1;
    result[2] = difference2;
    result[3] = difference3;
    return result;
}

// Add in place. The order here is the original's and not a tidier one: two
// words are written before the third is read.
void NFS_THISCALL AddFourInPlace_5b2e70(void* self, const unsigned* other) {
    At<unsigned>(self, 0x8) += other[2];
    At<unsigned>(self, 0x4) += other[1];
    const unsigned sum0 = At<unsigned>(self, 0x0) + other[0];
    const unsigned old3 = At<unsigned>(self, 0xc);
    At<unsigned>(self, 0x0) = sum0;
    At<unsigned>(self, 0xc) = old3 + other[3];
}

// Subtract in place, same order.
void NFS_THISCALL SubtractFourInPlace_5b2ee0(void* self, const unsigned* other) {
    At<unsigned>(self, 0x8) -= other[2];
    At<unsigned>(self, 0x4) -= other[1];
    const unsigned difference0 = At<unsigned>(self, 0x0) - other[0];
    const unsigned old3 = At<unsigned>(self, 0xc);
    At<unsigned>(self, 0x0) = difference0;
    At<unsigned>(self, 0xc) = old3 - other[3];
}

// ---------------------------------------------------------------------------
// Strings
// ---------------------------------------------------------------------------

// Write "\<tag><number>\" and a terminator into the buffer. Three arguments in
// eax, edx and ecx and nothing on the stack: MSVC handed them out itself.
//
// The number is written most significant digit first, so the scale is found by
// multiplying ten up until it passes the value. The final store is a byte of
// zero that the original takes from the remainder register, which the loop can
// only leave at zero.
void NFS_REGPARM3 FormatTagged_5b30e0(unsigned value, char* destination, const char* tag) {
    *destination = '\\';
    ++destination;
    if (tag != nullptr) {
        char letter = *tag;
        while (letter != 0) {
            *destination = letter;
            letter = tag[1];
            ++destination;
            ++tag;
        }
    }
    unsigned scale = 1;
    if (value >= 10u) {
        unsigned probe = 10u;
        do {
            scale = probe;
            probe = scale * 10u;
        } while (value >= probe);
    }
    do {
        *destination = static_cast<char>('0' + value / scale);
        value %= scale;
        scale /= 10u;
        ++destination;
    } while (scale != 0);
    destination[0] = '\\';
    destination[1] = '\0';
}

// Does the narrow string at +0x00 agree with the wide one, as far as either
// goes? Running out of either string is a match, so this is a prefix test in
// both directions and not an equality. A null string at +0x00 matches nothing.
// The narrow character is sign extended to sixteen bits before the comparison.
bool NFS_THISCALL MatchAgainstWide_5b3150(void* self, const unsigned short* other) {
    const char* text = At<const char*>(self, 0);
    if (text == nullptr) {
        return false;
    }
    char letter = *text;
    if (letter == 0) {
        return true;
    }
    for (;;) {
        const unsigned short wide = *other;
        if (wide == 0) {
            return true;
        }
        if (static_cast<unsigned short>(static_cast<short>(static_cast<signed char>(letter))) !=
            wide) {
            return false;
        }
        letter = text[1];
        ++text;
        ++other;
        if (letter == 0) {
            return true;
        }
    }
}

// The same test between two narrow strings. Two copies of it stand side by
// side in the original, byte for byte.
bool NFS_THISCALL MatchAgainstNarrow_5b3190(void* self, const char* other) {
    const char* text = At<const char*>(self, 0);
    if (text == nullptr) {
        return false;
    }
    char letter = *text;
    if (letter == 0) {
        return true;
    }
    for (;;) {
        const char theirs = *other;
        if (theirs == 0) {
            return true;
        }
        if (letter != theirs) {
            return false;
        }
        letter = text[1];
        ++text;
        ++other;
        if (letter == 0) {
            return true;
        }
    }
}

// Equality of two wide strings, the second reached through a slot rather than
// passed directly. Two nulls are equal, one null is not; otherwise the walk
// stops at the first difference or at the end of either string, and the answer
// is a comparison of whatever the two cursors point at then. That last step is
// what makes a string running out early unequal rather than equal, which is
// where this one parts company with the two above.
bool NFS_THISCALL EqualWide_5b3240(void* self, const unsigned short* const* slot) {
    const unsigned short* ours = At<const unsigned short*>(self, 0);
    const unsigned short* theirs = *slot;
    if (ours == nullptr) {
        return theirs == nullptr;
    }
    if (theirs == nullptr) {
        return false;
    }
    unsigned short letter = *ours;
    while (letter != 0) {
        const unsigned short other = *theirs;
        if (other == 0) {
            break;
        }
        ++ours;
        ++theirs;
        if (letter != other) {
            return false;
        }
        letter = *ours;
    }
    return static_cast<unsigned short>(*ours - *theirs) == 0;
}

// The length of the wide string at +0x00, in characters; a null pointer is
// zero. The original walks it with the pointer in ecx and never touches edx;
// GCC keeps the pointer in edx instead, so the thunk stands in front.
unsigned NFS_THISCALL WideLengthBody(void* self) {
    const unsigned short* text = At<const unsigned short*>(self, 0);
    unsigned length = 0;
    if (text == nullptr) {
        return 0;
    }
    if (text[0] == 0) {
        return 0;
    }
    do {
        ++length;
    } while (text[length] != 0);
    return length;
}

NFS_KEEP_EDX_THISCALL_R(0, unsigned, WideLength_5b32a0, (void*), WideLengthBody)

// Narrow the wide string at +0x00 into the caller's buffer, one low byte per
// character and no bound at all. The terminator goes down first, so a caller
// that passes a buffer and an empty string still gets a string back. The base
// pointer is reloaded on every turn, as the original reloads it.
void NFS_THISCALL NarrowInto_5b32c0(void* self, char* destination) {
    if (destination == nullptr) {
        return;
    }
    destination[0] = '\0';
    const unsigned short* source = At<const unsigned short*>(self, 0);
    if (source == nullptr) {
        return;
    }
    unsigned index = 0;
    if (*source != 0) {
        do {
            destination[index] = static_cast<char>(*source);
            ++index;
            source = At<const unsigned short*>(self, 0) + index;
        } while (*source != 0);
    }
    destination[index] = '\0';
}

// Copy a wide string into a buffer of `count` characters, terminator included.
// Everything is a special case: no buffer does nothing, no room does nothing,
// no source writes an empty string. Cdecl -- nothing arrives in ecx.
void CopyWideBounded_5b3800(unsigned short* destination, const unsigned short* source,
                            unsigned count) {
    if (destination == nullptr) {
        return;
    }
    if (count == 0) {
        return;
    }
    if (source == nullptr) {
        *destination = 0;
        return;
    }
    const unsigned limit = count - 1;
    unsigned index = 0;
    unsigned short letter = *source;
    while (letter != 0 && limit != index) {
        *destination = letter;
        ++source;
        letter = *source;
        ++destination;
        ++index;
    }
    *destination = 0;
}

// ---------------------------------------------------------------------------
// Bounded field accessors
// ---------------------------------------------------------------------------

// Three word arrays of three entries each, all guarded the same way: an index
// of three or more is refused rather than clamped, and the read answers -1.

template <unsigned Offset>
int NFS_THISCALL LoadBounded(void* self, unsigned index) {
    if (index >= 3u) {
        return -1;
    }
    return At<int>(self, Offset + index * 4u);
}

void NFS_THISCALL StoreBounded_5b35c0(void* self, unsigned index, int value) {
    if (index >= 3u) {
        return;
    }
    At<int>(self, 0x60 + index * 4u) = value;
}

// Set or clear bits of one entry, chosen by the third argument's low byte.
// Behind a thunk as well: the original keeps the object in ecx throughout.
void NFS_THISCALL UpdateBoundedBitsBody(void* self, unsigned index, unsigned mask,
                                        unsigned char set) {
    if (index >= 3u) {
        return;
    }
    unsigned& cell = At<unsigned>(self, 0x6c + index * 4u);
    if (set != 0) {
        cell |= mask;
    } else {
        cell &= ~mask;
    }
}

NFS_KEEP_ECX_THISCALL_R(3, void, UpdateBoundedBits_5b3600,
                        (void*, unsigned, unsigned, unsigned char),
                        UpdateBoundedBitsBody)

// Read two pairs of words out of the object at +0x2C, which is reloaded before
// every one of the four reads.
void NFS_THISCALL ReadTwoPairs_5b3670(void* self, unsigned index, unsigned* first,
                                      unsigned* second) {
    if (index >= 3u) {
        return;
    }
    first[0] = At<unsigned>(At<void*>(self, 0x2c), index * 8u + 0x54);
    first[1] = At<unsigned>(At<void*>(self, 0x2c), index * 8u + 0x58);
    second[0] = At<unsigned>(At<void*>(self, 0x2c), index * 8u + 0x6c);
    second[1] = At<unsigned>(At<void*>(self, 0x2c), index * 8u + 0x70);
}

// Append a pair to the array that starts at +0x04 and keeps its count at +0x00.
// No bound: the caller is the one that knows how much room there is.
void NFS_THISCALL AppendPair_5b36c0(void* self, unsigned first, unsigned second) {
    unsigned* const count = static_cast<unsigned*>(self);
    At<unsigned>(self, *count * 8u + 0x4) = first;
    At<unsigned>(self, *count * 8u + 0x8) = second;
    ++*count;
}

// ---------------------------------------------------------------------------
// Vertex records of forty-eight bytes
// ---------------------------------------------------------------------------

// Four words into the object itself, written back to front.
void NFS_THISCALL StoreFour_5b4020(void* self, const unsigned* source) {
    At<unsigned>(self, 0xb8) = source[3];
    At<unsigned>(self, 0xb4) = source[2];
    At<unsigned>(self, 0xb0) = source[1];
    At<unsigned>(self, 0xac) = source[0];
}

// ---------------------------------------------------------------------------
// Object state
// ---------------------------------------------------------------------------

// Zero eleven words. Not a constructor: the vtable pointer at +0x00 goes down
// as zero along with the rest.
void NFS_THISCALL Clear_5b2280(void* self) {
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x4c) = 0;
    At<unsigned>(self, 0x48) = 0;
}

// Zero seven words of another object, leaving +0x00 alone.
void NFS_THISCALL Clear_5b27d0(void* self) {
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
}

// ---------------------------------------------------------------------------
// Visitors, and a wrap
// ---------------------------------------------------------------------------

// Two entries of the vtable at 0x008A2CA4, both handed one item at a time and
// both keeping their answer in al alone. Counting pass first.
bool NFS_THISCALL CountFlagged_5b3e90(void* self, void* item) {
    auto* const obj = static_cast<Class_008A2CF0*>(self);
    if ((At<unsigned>(item, 0x1c) & 0x10000000u) != 0) {
        ++obj->field_4;
    }
    return true;
}

// The gathering pass that follows it, filling the array whose pointer is held
// one indirection past +0x04 and whose fill mark is at +0x08.
bool NFS_THISCALL CollectFlagged_5b3ee0(void* self, void* item) {
    auto* const obj = static_cast<Class_008A2CF8*>(self);
    if ((At<unsigned>(item, 0x1c) & 0x10000000u) != 0) {
        void** const items = At<void**>(obj->field_4, 0);
        items[obj->field_8] = item;
        ++obj->field_8;
    }
    return true;
}


}  // namespace nfs::frontend

// Doubly linked list.
NFS_BIND_CODE(0x005b27f0, nfs::frontend::CopyLinks_5b27f0);
NFS_DIAGNOSTIC_CODE(0x005b27f0, nfs::frontend::CopyLinks_5b27f0);
NFS_BIND_CODE(0x005b2cd0, nfs::frontend::AssignRunningOffsets_5b2cd0);
NFS_DIAGNOSTIC_CODE(0x005b2cd0, nfs::frontend::AssignRunningOffsets_5b2cd0);
NFS_BIND_CODE(0x005b2cf0, nfs::frontend::TotalSize_5b2cf0);
NFS_DIAGNOSTIC_CODE(0x005b2cf0, nfs::frontend::TotalSize_5b2cf0);

// Chunked blobs. 0x005B2250 and 0x005B2260 are the same eight bytes twice.
NFS_BIND_CODE(0x005b2ca0, nfs::frontend::CopyPayloadOut_5b2ca0);
NFS_DIAGNOSTIC_CODE(0x005b2ca0, nfs::frontend::CopyPayloadOut_5b2ca0);

// Four word integer vectors.
NFS_BIND_CODE(0x005b2e30, nfs::frontend::AddFour_5b2e30);
NFS_DIAGNOSTIC_CODE(0x005b2e30, nfs::frontend::AddFour_5b2e30);
NFS_BIND_CODE(0x005b2ea0, nfs::frontend::SubtractFour_5b2ea0);
NFS_DIAGNOSTIC_CODE(0x005b2ea0, nfs::frontend::SubtractFour_5b2ea0);
NFS_BIND_CODE(0x005b2e70, nfs::frontend::AddFourInPlace_5b2e70);
NFS_DIAGNOSTIC_CODE(0x005b2e70, nfs::frontend::AddFourInPlace_5b2e70);
NFS_BIND_CODE(0x005b2ee0, nfs::frontend::SubtractFourInPlace_5b2ee0);
NFS_DIAGNOSTIC_CODE(0x005b2ee0, nfs::frontend::SubtractFourInPlace_5b2ee0);

// Strings. 0x005B3190 and 0x005B31D0 are the same sixty-three bytes twice.
NFS_BIND_CODE(0x005b30e0, nfs::frontend::FormatTagged_5b30e0);
NFS_DIAGNOSTIC_CODE(0x005b30e0, nfs::frontend::FormatTagged_5b30e0);
NFS_BIND_CODE(0x005b3150, nfs::frontend::MatchAgainstWide_5b3150);
NFS_DIAGNOSTIC_CODE(0x005b3150, nfs::frontend::MatchAgainstWide_5b3150);
NFS_BIND_CODE(0x005b3190, nfs::frontend::MatchAgainstNarrow_5b3190);
NFS_DIAGNOSTIC_CODE(0x005b3190, nfs::frontend::MatchAgainstNarrow_5b3190);
NFS_BIND_CODE(0x005b31d0, nfs::frontend::MatchAgainstNarrow_5b3190);
NFS_DIAGNOSTIC_CODE(0x005b31d0, nfs::frontend::MatchAgainstNarrow_5b3190);
NFS_BIND_CODE(0x005b3240, nfs::frontend::EqualWide_5b3240);
NFS_DIAGNOSTIC_CODE(0x005b3240, nfs::frontend::EqualWide_5b3240);
NFS_BIND_CODE(0x005b32a0, nfs::frontend::WideLength_5b32a0);
NFS_DIAGNOSTIC_CODE(0x005b32a0, nfs::frontend::WideLength_5b32a0);
NFS_BIND_CODE(0x005b32c0, nfs::frontend::NarrowInto_5b32c0);
NFS_DIAGNOSTIC_CODE(0x005b32c0, nfs::frontend::NarrowInto_5b32c0);
NFS_BIND_CODE(0x005b3800, nfs::frontend::CopyWideBounded_5b3800);
NFS_DIAGNOSTIC_CODE(0x005b3800, nfs::frontend::CopyWideBounded_5b3800);

// Bounded field accessors.
NFS_BIND_CODE(0x005b35a0, nfs::frontend::LoadBounded<0x60>);
NFS_DIAGNOSTIC_CODE(0x005b35a0, nfs::frontend::LoadBounded<0x60>);
NFS_BIND_CODE(0x005b35e0, nfs::frontend::LoadBounded<0x6c>);
NFS_DIAGNOSTIC_CODE(0x005b35e0, nfs::frontend::LoadBounded<0x6c>);
NFS_BIND_CODE(0x005b35c0, nfs::frontend::StoreBounded_5b35c0);
NFS_DIAGNOSTIC_CODE(0x005b35c0, nfs::frontend::StoreBounded_5b35c0);
NFS_BIND_CODE(0x005b3600, nfs::frontend::UpdateBoundedBits_5b3600);
NFS_DIAGNOSTIC_CODE(0x005b3600, nfs::frontend::UpdateBoundedBits_5b3600);
NFS_BIND_CODE(0x005b3670, nfs::frontend::ReadTwoPairs_5b3670);
NFS_DIAGNOSTIC_CODE(0x005b3670, nfs::frontend::ReadTwoPairs_5b3670);
NFS_BIND_CODE(0x005b36c0, nfs::frontend::AppendPair_5b36c0);
NFS_DIAGNOSTIC_CODE(0x005b36c0, nfs::frontend::AppendPair_5b36c0);

// Vertex records of forty-eight bytes.
NFS_BIND_CODE(0x005b4020, nfs::frontend::StoreFour_5b4020);
NFS_DIAGNOSTIC_CODE(0x005b4020, nfs::frontend::StoreFour_5b4020);

// Object state.
NFS_BIND_CODE(0x005b2280, nfs::frontend::Clear_5b2280);
NFS_DIAGNOSTIC_CODE(0x005b2280, nfs::frontend::Clear_5b2280);
NFS_BIND_CODE(0x005b27d0, nfs::frontend::Clear_5b27d0);
NFS_DIAGNOSTIC_CODE(0x005b27d0, nfs::frontend::Clear_5b27d0);

// Visitors, and the wrap.
NFS_BIND_CODE(0x005b3e90, nfs::frontend::CountFlagged_5b3e90);
NFS_DIAGNOSTIC_CODE(0x005b3e90, nfs::frontend::CountFlagged_5b3e90);
NFS_BIND_CODE(0x005b3ee0, nfs::frontend::CollectFlagged_5b3ee0);
NFS_DIAGNOSTIC_CODE(0x005b3ee0, nfs::frontend::CollectFlagged_5b3ee0);

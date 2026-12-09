#include "core/hook.h"
#include "core/original.h"

// One block of 0x0048e1xx..0x0048f2xx, and one subsystem: a registry of named
// records plus the 256-bit flag word that goes with it.
//
// Three shapes make up almost all of it. The first is address arithmetic over
// a descriptor -- a byte holding the element count and a pointer or a word
// holding the stride, folded into `base + n * stride`. The second is a lookup:
// a linear scan of a key array, or a binary search over an array of names with
// the string compare inlined, both answering with a pointer into a table of
// twenty-byte records. The third is a fixed 256-bit set: eight consecutive
// dwords with member-by-member and/or/xor, equality, and a fill.
//
// Nothing here allocates or calls out of the image.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// strcmp as MSVC 7.1 inlined it here: two bytes per turn, the answer narrowed
// to -1/0/1 by `sbb eax,eax; sbb eax,-1` off the carry of an UNSIGNED byte
// compare. The two-at-a-time unrolling only changes how often the loop is
// entered, so one byte per turn is the same function.
int CompareStrings(const char* left, const char* right) {
    for (;;) {
        const unsigned char a = static_cast<unsigned char>(*left);
        const unsigned char b = static_cast<unsigned char>(*right);
        if (a != b) {
            return a < b ? -1 : 1;
        }
        if (a == 0) {
            return 0;
        }
        ++left;
        ++right;
    }
}

}  // namespace

// The three compound assignments over the flag word differ in one operator
// each. Tags rather than an operator parameter so that the body stays one
// piece of code and the instantiation stays a straight line at -O3. They are
// deliberately not in the anonymous namespace above: a template argument with
// no linkage would give the instantiation internal linkage, and a replacement
// whose symbol is not in the module is one make abi cannot check.
struct AndOp {
    static unsigned Apply(unsigned left, unsigned right) { return left & right; }
};
struct OrOp {
    static unsigned Apply(unsigned left, unsigned right) { return left | right; }
};
struct XorOp {
    static unsigned Apply(unsigned left, unsigned right) { return left ^ right; }
};

// ---------------------------------------------------------------------------
// Address arithmetic over a descriptor.
// ---------------------------------------------------------------------------

// this - Delta. A cast from a member back to the object holding it.
template <unsigned Delta>
void* NFS_THISCALL Base(void* self) {
    return Bytes(self, 0u) - Delta;
}

template void* NFS_THISCALL Base<0x18>(void*);
template void* NFS_THISCALL Base<0x10>(void*);

// base + index * count * Scale, where count is the byte at CountOffset. Both
// factors are multiplied as 32-bit values, as `imul` does.
template <unsigned CountOffset, unsigned Scale>
void* NFS_THISCALL ElementAt(void* self, void* base, unsigned index) {
    const unsigned count = At<unsigned char>(self, CountOffset);
    return static_cast<unsigned char*>(base) + count * index * Scale;
}

template void* NFS_THISCALL ElementAt<0x16, 8>(void*, void*, unsigned);
template void* NFS_THISCALL ElementAt<0x12, 6>(void*, void*, unsigned);

// [this+0xc] + count * Scale, the end of a run whose length is the byte at
// CountOffset.
template <unsigned CountOffset, unsigned Scale>
void* NFS_THISCALL EndOfRun(void* self) {
    const unsigned count = At<unsigned char>(self, CountOffset);
    return At<unsigned char*>(self, 0xc) + count * Scale;
}

template void* NFS_THISCALL EndOfRun<0x16, 1>(void*);
template void* NFS_THISCALL EndOfRun<0x12, 2>(void*);

// base + rows * columns * 8: the byte at +0x16 counts one axis, the word at
// +0x14 the other.
void* NFS_THISCALL EndOfBlock_48e250(void* self, void* base) {
    const unsigned rows = At<unsigned char>(self, 0x16);
    const unsigned columns = At<unsigned short>(self, 0x14);
    return static_cast<unsigned char*>(base) + rows * columns * 8;
}

// The same with a stride of six and the answer rounded up to four:
// `lea eax,[eax+edx*2+3]; and eax,0xfffffffc`.
void* NFS_THISCALL AlignedEndOfBlock_48e310(void* self, void* base) {
    const unsigned rows = At<unsigned char>(self, 0x12);
    const unsigned columns = At<unsigned short>(self, 0x10);
    const unsigned end =
        reinterpret_cast<unsigned>(base) + rows * columns * 6 + 3;
    return reinterpret_cast<void*>(end & 0xfffffffcu);
}

// this + 0x18 + count * 32: the array that follows the header inline.
void* NFS_THISCALL EndOfInlineArray_48e2e0(void* self) {
    const unsigned count = At<unsigned char>(self, 0x12);
    return Bytes(self, 0x18) + count * 32;
}

// ---------------------------------------------------------------------------
// The named-record registry.
// ---------------------------------------------------------------------------

// Bumps the reference count at +0x04 and remembers the owner at +0x14. eax is
// only the value on its way to the field; nothing here is returned.
void NFS_THISCALL RetainWithOwner_48e160(void* self, void* owner) {
    ++At<unsigned>(self, 0x4);
    At<void*>(self, 0x14) = owner;
}

// The count at +0x10 when there is no overflow list, otherwise one past the
// last entry of the list at +0x08. MSVC writes only `ax` on the first path:
// the answer is sixteen bits wide, and the `inc eax` of the second path is
// read back through `ax` as well.
unsigned short NFS_THISCALL Count_48e2b0(void* self) {
    void* const list = At<void*>(self, 0x8);
    const unsigned used = At<unsigned short>(self, 0x10);
    if (list == nullptr) {
        return static_cast<unsigned short>(used);
    }
    // movzx eax,WORD PTR [eax+ecx*2-0x4]: the byte offset is used * 2 - 4, and
    // it is left as it stands rather than named an index.
    const int offset = static_cast<int>(used) * 2 - 4;
    const unsigned short last = *reinterpret_cast<const unsigned short*>(
        static_cast<const unsigned char*>(list) + offset);
    return static_cast<unsigned short>(last + 1);
}

// Linear scan of the key array of the object at +0x14 -- [[this+0x14]+0x10],
// [this+0x08] keys long -- answering with the twenty-byte record the found
// index names in this object's own array at +0x10. A null key array, a
// non-positive count and a miss all answer null.
void* NFS_THISCALL FindRecord_48e690(void* self, unsigned key) {
    void* const owner = At<void*>(self, 0x14);
    if (owner == nullptr) {
        return nullptr;
    }
    const int count = At<int>(self, 0x8);
    if (count <= 0) {
        return nullptr;
    }
    const unsigned* const keys = At<const unsigned*>(owner, 0x10);
    for (int index = 0; index < count; ++index) {
        if (keys[index] == key) {
            return At<unsigned char*>(self, 0x10) + index * 20;
        }
    }
    return nullptr;
}

// The same search run over every table of an array: [this] tables, pointers
// at [this+4]. The first hit wins -- and a hit whose record address comes out
// null does not count, the original tests eax before it leaves.
void* NFS_THISCALL FindRecordInAny_48e790(void* self, unsigned key) {
    const int tables = At<int>(self, 0x0);
    void* const* const tail = reinterpret_cast<void* const*>(Bytes(self, 0x4));
    for (int slot = 0; slot < tables; ++slot) {
        void* const table = tail[slot];
        void* const owner = At<void*>(table, 0x14);
        if (owner == nullptr) {
            continue;
        }
        const int count = At<int>(table, 0x8);
        if (count <= 0) {
            continue;
        }
        const unsigned* const keys = At<const unsigned*>(owner, 0x10);
        for (int index = 0; index < count; ++index) {
            if (keys[index] == key) {
                unsigned char* const record =
                    At<unsigned char*>(table, 0x10) + index * 20;
                if (record != nullptr) {
                    return record;
                }
                break;
            }
        }
    }
    return nullptr;
}

// Clears four of the five words of every twenty-byte record: +0x00, +0x04,
// +0x0c and +0x10. The word at +0x08 is left alone, and both the count at
// +0x08 of the object and the array base at +0x10 are re-read on every turn.
void NFS_THISCALL ClearRecords_48e6f0(void* self) {
    for (int index = 0; index < At<int>(self, 0x8); ++index) {
        unsigned char* const record =
            At<unsigned char*>(self, 0x10) + index * 20;
        At<unsigned>(record, 0x0) = 0;
        At<unsigned>(record, 0x4) = 0;
        At<unsigned>(record, 0xc) = 0;
        At<unsigned>(record, 0x10) = 0;
    }
}

// The same over every table of the array at +0x04.
void NFS_THISCALL ClearAllRecords_48e810(void* self) {
    void* const* const tail = reinterpret_cast<void* const*>(Bytes(self, 0x4));
    for (int slot = 0; slot < At<int>(self, 0x0); ++slot) {
        void* const table = tail[slot];
        for (int index = 0; index < At<int>(table, 0x8); ++index) {
            unsigned char* const record =
                At<unsigned char*>(table, 0x10) + index * 20;
            At<unsigned>(record, 0x0) = 0;
            At<unsigned>(record, 0x4) = 0;
            At<unsigned>(record, 0xc) = 0;
            At<unsigned>(record, 0x10) = 0;
        }
    }
}

// Binary search for a name over the sorted array of `char*` at +0x14,
// [this+0x04] names long. Answers the index, or -1. The bounds are signed and
// the midpoint is `sar edi,1`, an arithmetic shift, even though neither bound
// goes below -1 here.
int NFS_THISCALL FindName_48e420(void* self, const char* name) {
    const char* const* const names = At<const char* const*>(self, 0x14);
    int low = 0;
    int high = At<int>(self, 0x4) - 1;
    while (low <= high) {
        const int middle = (low + high) >> 1;
        const int order = CompareStrings(name, names[middle]);
        if (order > 0) {
            low = middle + 1;
        } else if (order == 0) {
            return middle;
        } else {
            high = middle - 1;
        }
    }
    return -1;
}

__attribute__((naked, noipa)) int NFS_THISCALL FindRegisteredName(void*, const char*) {
    asm volatile("mov 4(%%ecx),%%ecx\n\tjmp %P0" :: "i"(&FindName_48e420));
}

// Answers whether this record is the one asked for. With no name given the
// question is only whether the owner at +0x14 is the one passed; with a name,
// the record must have no owner, its own name at +0x00 must match, and the
// word at +0x08 must equal the caller's field at +0x04.
bool NFS_THISCALL Matches_48e610(void* self, void* owner, const char* name) {
    if (name == nullptr) {
        return At<void*>(self, 0x14) == owner;
    }
    if (At<void*>(self, 0x14) != nullptr) {
        return false;
    }
    if (CompareStrings(name, At<const char*>(self, 0x0)) != 0) {
        return false;
    }
    return At<unsigned>(self, 0x8) == At<unsigned>(owner, 0x4);
}

// ---------------------------------------------------------------------------
// A twelve-byte value: a dword, a hole at +0x04, and three words.
// ---------------------------------------------------------------------------

// Clears the word at +0x0a and answers this. Nothing else of the value is
// touched.
void* NFS_THISCALL ClearTag_48ebb0(void* self) {
    At<unsigned short>(self, 0xa) = 0;
    return self;
}

// Fills the value from four arguments and answers this. The word at +0x04 is
// not written; the four arguments take sixteen bytes of stack all the same.
void* NFS_THISCALL Construct_48ebc0(void* self, void* pointer, unsigned short first,
                                    unsigned short second, unsigned short third) {
    At<void*>(self, 0x0) = pointer;
    At<unsigned short>(self, 0x6) = first;
    At<unsigned short>(self, 0x8) = second;
    At<unsigned short>(self, 0xa) = third;
    return self;
}

// Member-by-member copy of the same twelve bytes, the hole at +0x04 included
// this time. Answers this.
void* NFS_THISCALL Copy_48ec20(void* self, const void* source) {
    void* const from = const_cast<void*>(source);
    At<unsigned>(self, 0x0) = At<unsigned>(from, 0x0);
    At<unsigned short>(self, 0x4) = At<unsigned short>(from, 0x4);
    At<unsigned short>(self, 0x6) = At<unsigned short>(from, 0x6);
    At<unsigned short>(self, 0x8) = At<unsigned short>(from, 0x8);
    At<unsigned short>(self, 0xa) = At<unsigned short>(from, 0xa);
    return self;
}

// Hands out the word at +0x0a through the caller's slot. The answer is that
// slot: both callers read `[eax]` straight after the call.
//
// The original carries the word in cx and writes edx nowhere, so the barrier
// pins the value to ecx as well. Left to itself GCC takes edx for it, and edx
// is a register a caller of a function that never wrote it is allowed to keep
// something in -- see src/core/preserve.h. Here one instruction of steering is
// cheaper than a thunk.
unsigned short* NFS_THISCALL ReadTag_48ec00(void* self, unsigned short* out) {
    unsigned short value = At<unsigned short>(self, 0xa);
    __asm__("" : "+c"(value));
    *out = value;
    return out;
}

// this + 0x10 + index * 0x70: the record array that follows the header.
void* NFS_THISCALL RecordAt_48f0d0(void* self, unsigned index) {
    return Bytes(self, 0x10) + index * 0x70;
}

// The dword at +0x04, but only for three of the type codes in the word at
// +0x00; anything else answers zero.
unsigned NFS_THISCALL ValueOfType_48f2b0(void* self) {
    const unsigned short type = At<unsigned short>(self, 0x0);
    if (type == 0xf || type == 0x16 || type == 0x17) {
        return At<unsigned>(self, 0x4);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// The 256-bit flag word: eight dwords at +0x00.
// ---------------------------------------------------------------------------

// Sets or clears one bit. The word index is `sar edx,5` -- an arithmetic
// shift of a signed index -- and the shift count is the low five bits of the
// index as it came in.
void NFS_THISCALL SetBit_48ed60(void* self, int bit, unsigned char set) {
    unsigned* const slot = static_cast<unsigned*>(self) + (bit >> 5);
    const unsigned mask = 1u << (static_cast<unsigned>(bit) & 0x1f);
    if (set != 0) {
        *slot |= mask;
    } else {
        *slot &= ~mask;
    }
}

// Fills all eight words with ones or with zeroes. The original writes out both
// runs in full rather than choosing the value first, which is the same thing.
void NFS_THISCALL Fill_48ed10(void* self, unsigned char ones) {
    unsigned* const words = static_cast<unsigned*>(self);
    const unsigned value = ones != 0 ? 0xffffffffu : 0u;
    words[0] = words[1] = words[2] = words[3] = value;
    words[4] = words[5] = words[6] = words[7] = value;
}

// Member-by-member compound assignment, answering this.
template <class Op>
void* NFS_THISCALL Combine(void* self, const void* other) {
    unsigned* const words = static_cast<unsigned*>(self);
    const unsigned* const source = static_cast<const unsigned*>(other);
    words[0] = Op::Apply(words[0], source[0]);
    words[1] = Op::Apply(words[1], source[1]);
    words[2] = Op::Apply(words[2], source[2]);
    words[3] = Op::Apply(words[3], source[3]);
    words[4] = Op::Apply(words[4], source[4]);
    words[5] = Op::Apply(words[5], source[5]);
    words[6] = Op::Apply(words[6], source[6]);
    words[7] = Op::Apply(words[7], source[7]);
    return self;
}

template void* NFS_THISCALL Combine<AndOp>(void*, const void*);
template void* NFS_THISCALL Combine<OrOp>(void*, const void*);
template void* NFS_THISCALL Combine<XorOp>(void*, const void*);

// The binary form of the same three. MSVC returns the value through a slot the
// caller passes as its first stack argument and hands that slot back in eax;
// the right-hand side follows it. The original copies this into a thirty-two
// byte temporary before it writes anything, so the result slot is allowed to
// be either operand -- hence every word is read before any is written here.
template <class Op>
void* NFS_THISCALL CombineInto(void* self, void* result, const void* other) {
    const unsigned* const left = static_cast<const unsigned*>(self);
    const unsigned* const right = static_cast<const unsigned*>(other);
    const unsigned word0 = Op::Apply(left[0], right[0]);
    const unsigned word1 = Op::Apply(left[1], right[1]);
    const unsigned word2 = Op::Apply(left[2], right[2]);
    const unsigned word3 = Op::Apply(left[3], right[3]);
    const unsigned word4 = Op::Apply(left[4], right[4]);
    const unsigned word5 = Op::Apply(left[5], right[5]);
    const unsigned word6 = Op::Apply(left[6], right[6]);
    const unsigned word7 = Op::Apply(left[7], right[7]);
    unsigned* const words = static_cast<unsigned*>(result);
    words[0] = word0;
    words[1] = word1;
    words[2] = word2;
    words[3] = word3;
    words[4] = word4;
    words[5] = word5;
    words[6] = word6;
    words[7] = word7;
    return result;
}

template void* NFS_THISCALL CombineInto<AndOp>(void*, void*, const void*);
template void* NFS_THISCALL CombineInto<OrOp>(void*, void*, const void*);
template void* NFS_THISCALL CombineInto<XorOp>(void*, void*, const void*);

// Equality of all eight words, unrolled: a loop would be handed to memcmp.
bool NFS_THISCALL Equals_48f040(void* self, const void* other) {
    const unsigned* const left = static_cast<const unsigned*>(self);
    const unsigned* const right = static_cast<const unsigned*>(other);
    if (left[0] != right[0]) return false;
    if (left[1] != right[1]) return false;
    if (left[2] != right[2]) return false;
    if (left[3] != right[3]) return false;
    if (left[4] != right[4]) return false;
    if (left[5] != right[5]) return false;
    if (left[6] != right[6]) return false;
    if (left[7] != right[7]) return false;
    return true;
}

// A hundred and one dwords -- four hundred and four bytes -- cleared from the
// start of the object, and this answered. Written out rather than looped: at
// -O3 any fill loop goes to memset, and the original makes no call there.
void* NFS_THISCALL Clear_48e720(void* self) {
    unsigned* const words = static_cast<unsigned*>(self);
    words[0] = words[1] = words[2] = words[3] = words[4] = words[5] = words[6] = words[7] = 0;
    words[8] = words[9] = words[10] = words[11] = words[12] = words[13] = words[14] = words[15] = 0;
    words[16] = words[17] = words[18] = words[19] = words[20] = words[21] = words[22] = words[23] = 0;
    words[24] = words[25] = words[26] = words[27] = words[28] = words[29] = words[30] = words[31] = 0;
    words[32] = words[33] = words[34] = words[35] = words[36] = words[37] = words[38] = words[39] = 0;
    words[40] = words[41] = words[42] = words[43] = words[44] = words[45] = words[46] = words[47] = 0;
    words[48] = words[49] = words[50] = words[51] = words[52] = words[53] = words[54] = words[55] = 0;
    words[56] = words[57] = words[58] = words[59] = words[60] = words[61] = words[62] = words[63] = 0;
    words[64] = words[65] = words[66] = words[67] = words[68] = words[69] = words[70] = words[71] = 0;
    words[72] = words[73] = words[74] = words[75] = words[76] = words[77] = words[78] = words[79] = 0;
    words[80] = words[81] = words[82] = words[83] = words[84] = words[85] = words[86] = words[87] = 0;
    words[88] = words[89] = words[90] = words[91] = words[92] = words[93] = words[94] = words[95] = 0;
    words[96] = words[97] = words[98] = words[99] = words[100] = 0;
    return self;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0048e160, nfs::anim::RetainWithOwner_48e160);
NFS_DIAGNOSTIC_CODE(0x0048e160, nfs::anim::RetainWithOwner_48e160);
NFS_BIND_CODE(0x0048e230, nfs::anim::ElementAt<0x16, 8>);
NFS_DIAGNOSTIC_CODE(0x0048e230, nfs::anim::ElementAt<0x16, 8>);
NFS_BIND_CODE(0x0048e250, nfs::anim::EndOfBlock_48e250);
NFS_DIAGNOSTIC_CODE(0x0048e250, nfs::anim::EndOfBlock_48e250);
NFS_BIND_CODE(0x0048e270, nfs::anim::EndOfRun<0x16, 1>);
NFS_DIAGNOSTIC_CODE(0x0048e270, nfs::anim::EndOfRun<0x16, 1>);
NFS_BIND_CODE(0x0048e290, nfs::anim::Base<0x18>);
NFS_DIAGNOSTIC_CODE(0x0048e290, nfs::anim::Base<0x18>);
NFS_BIND_CODE(0x0048e2b0, nfs::anim::Count_48e2b0);
NFS_DIAGNOSTIC_CODE(0x0048e2b0, nfs::anim::Count_48e2b0);
NFS_BIND_CODE(0x0048e2e0, nfs::anim::EndOfInlineArray_48e2e0);
NFS_DIAGNOSTIC_CODE(0x0048e2e0, nfs::anim::EndOfInlineArray_48e2e0);
NFS_BIND_CODE(0x0048e2f0, nfs::anim::ElementAt<0x12, 6>);
NFS_DIAGNOSTIC_CODE(0x0048e2f0, nfs::anim::ElementAt<0x12, 6>);
NFS_BIND_CODE(0x0048e310, nfs::anim::AlignedEndOfBlock_48e310);
NFS_DIAGNOSTIC_CODE(0x0048e310, nfs::anim::AlignedEndOfBlock_48e310);
NFS_BIND_CODE(0x0048e330, nfs::anim::EndOfRun<0x12, 2>);
NFS_DIAGNOSTIC_CODE(0x0048e330, nfs::anim::EndOfRun<0x12, 2>);
NFS_BIND_CODE(0x0048e3a0, nfs::anim::Base<0x18>);
NFS_DIAGNOSTIC_CODE(0x0048e3a0, nfs::anim::Base<0x18>);
NFS_BIND_CODE(0x0048e3d0, nfs::anim::Base<0x10>);
NFS_DIAGNOSTIC_CODE(0x0048e3d0, nfs::anim::Base<0x10>);
NFS_BIND_CODE(0x0048e420, nfs::anim::FindName_48e420);
NFS_DIAGNOSTIC_CODE(0x0048e420, nfs::anim::FindName_48e420);
NFS_BIND_CODE(0x00448d30, nfs::anim::FindRegisteredName);
NFS_DIAGNOSTIC_CODE(0x00448d30, nfs::anim::FindRegisteredName);
NFS_BIND_CODE(0x0048e610, nfs::anim::Matches_48e610);
NFS_DIAGNOSTIC_CODE(0x0048e610, nfs::anim::Matches_48e610);
NFS_BIND_CODE(0x0048e690, nfs::anim::FindRecord_48e690);
NFS_DIAGNOSTIC_CODE(0x0048e690, nfs::anim::FindRecord_48e690);
NFS_BIND_CODE(0x0048e6f0, nfs::anim::ClearRecords_48e6f0);
NFS_DIAGNOSTIC_CODE(0x0048e6f0, nfs::anim::ClearRecords_48e6f0);
NFS_BIND_CODE(0x0048e720, nfs::anim::Clear_48e720);
NFS_DIAGNOSTIC_CODE(0x0048e720, nfs::anim::Clear_48e720);
NFS_BIND_CODE(0x0048e790, nfs::anim::FindRecordInAny_48e790);
NFS_DIAGNOSTIC_CODE(0x0048e790, nfs::anim::FindRecordInAny_48e790);
NFS_BIND_CODE(0x0048e810, nfs::anim::ClearAllRecords_48e810);
NFS_DIAGNOSTIC_CODE(0x0048e810, nfs::anim::ClearAllRecords_48e810);
NFS_BIND_CODE(0x0048ebb0, nfs::anim::ClearTag_48ebb0);
NFS_DIAGNOSTIC_CODE(0x0048ebb0, nfs::anim::ClearTag_48ebb0);
NFS_BIND_CODE(0x0048ebc0, nfs::anim::Construct_48ebc0);
NFS_DIAGNOSTIC_CODE(0x0048ebc0, nfs::anim::Construct_48ebc0);
NFS_BIND_CODE(0x0048ec00, nfs::anim::ReadTag_48ec00);
NFS_DIAGNOSTIC_CODE(0x0048ec00, nfs::anim::ReadTag_48ec00);
NFS_BIND_CODE(0x0048ec20, nfs::anim::Copy_48ec20);
NFS_DIAGNOSTIC_CODE(0x0048ec20, nfs::anim::Copy_48ec20);
NFS_BIND_CODE(0x0048ed10, nfs::anim::Fill_48ed10);
NFS_DIAGNOSTIC_CODE(0x0048ed10, nfs::anim::Fill_48ed10);
NFS_BIND_CODE(0x0048ed60, nfs::anim::SetBit_48ed60);
NFS_DIAGNOSTIC_CODE(0x0048ed60, nfs::anim::SetBit_48ed60);
NFS_BIND_CODE(0x0048eda0, nfs::anim::Combine<nfs::anim::AndOp>);
NFS_DIAGNOSTIC_CODE(0x0048eda0, nfs::anim::Combine<nfs::anim::AndOp>);
NFS_BIND_CODE(0x0048edf0, nfs::anim::Combine<nfs::anim::OrOp>);
NFS_DIAGNOSTIC_CODE(0x0048edf0, nfs::anim::Combine<nfs::anim::OrOp>);
NFS_BIND_CODE(0x0048ee40, nfs::anim::Combine<nfs::anim::XorOp>);
NFS_DIAGNOSTIC_CODE(0x0048ee40, nfs::anim::Combine<nfs::anim::XorOp>);
NFS_BIND_CODE(0x0048ee90, nfs::anim::CombineInto<nfs::anim::AndOp>);
NFS_DIAGNOSTIC_CODE(0x0048ee90, nfs::anim::CombineInto<nfs::anim::AndOp>);
NFS_BIND_CODE(0x0048ef20, nfs::anim::CombineInto<nfs::anim::OrOp>);
NFS_DIAGNOSTIC_CODE(0x0048ef20, nfs::anim::CombineInto<nfs::anim::OrOp>);
NFS_BIND_CODE(0x0048efb0, nfs::anim::CombineInto<nfs::anim::XorOp>);
NFS_DIAGNOSTIC_CODE(0x0048efb0, nfs::anim::CombineInto<nfs::anim::XorOp>);
NFS_BIND_CODE(0x0048f040, nfs::anim::Equals_48f040);
NFS_DIAGNOSTIC_CODE(0x0048f040, nfs::anim::Equals_48f040);
NFS_BIND_CODE(0x0048f0d0, nfs::anim::RecordAt_48f0d0);
NFS_DIAGNOSTIC_CODE(0x0048f0d0, nfs::anim::RecordAt_48f0d0);
NFS_BIND_CODE(0x0048f2b0, nfs::anim::ValueOfType_48f2b0);
NFS_DIAGNOSTIC_CODE(0x0048f2b0, nfs::anim::ValueOfType_48f2b0);

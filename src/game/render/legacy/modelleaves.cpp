#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Leaf functions from the 0x004fa000-0x004fc000 stretch: nothing here calls
// anything, neither ours nor the game's, so the file has no declaration
// header at all. What holds them together is that shape -- flag tests, field
// copies, two open-coded binary searches, and three small tables that live at
// fixed addresses in .data (0x00914b60, 0x009159a0, 0x00915b70).
//
// Three habits the disassembly forces and the C++ has to keep. The field
// copies load every source field before they store the first result: the
// originals open a stack frame and read the whole record into it, which is
// what makes ChangeBasis-style aliasing (destination == source) safe, and
// writing the stores interleaved would quietly take that away. The counted
// loops re-read their signed-byte bound out of the object on every turn,
// because that is what `movsx` inside the loop says. And nothing in here is
// written as a fill or a block copy -- at -O3 GCC hands those to memset and
// memmove, where the original makes no call at all. `make calls` counts that.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The pair of parallel arrays at 0x009159a0 (keys) and 0x00915a30 (values),
// with their common length at 0x00915fa8.
unsigned* const kPairKeys = reinterpret_cast<unsigned*>(NFS_AT(bss_009159A0));
unsigned* const kPairValues = reinterpret_cast<unsigned*>(NFS_AT(bss_00915A30));

}  // namespace

// Two cursors compared: the object holds a write position at +0x2c and a read
// position at +0x24, and the answer is `setne` widened through a zeroed edx,
// so the whole of eax is the flag.
unsigned NFS_THISCALL Differs_4fa660(void* self) {
    const unsigned write_at = At<unsigned>(self, 0x2c);
    const unsigned read_at = At<unsigned>(self, 0x24);
    return write_at != read_at ? 1u : 0u;
}

// An 8 KiB ring indexed modulo 0x2000, with the payload starting four bytes
// into the object.
void* NFS_THISCALL Offset_4fa6a0(void* self, unsigned position) {
    return static_cast<unsigned char*>(self) + (position & 0x1fffu) + 4;
}

// Raise a byte flag, but only from zero: the `jne` steps over the store, so a
// value that is already set is left exactly as it was rather than rewritten.
template <unsigned Offset>
void NFS_THISCALL SetFlag(void* self) {
    if (At<unsigned char>(self, Offset) == 0) {
        At<unsigned char>(self, Offset) = 1;
    }
}

// Three fields, but not a conjunction: an empty +0x3c answers yes on its own.
// Written out as the disassembly branches, because folding it into one
// expression is where an inverted test would hide.
unsigned NFS_THISCALL Test_4fab20(void* self) {
    if (At<unsigned>(self, 0x70) == 0) {
        return 0;
    }
    if (At<unsigned>(self, 0x3c) == 0) {
        return 1;
    }
    if (At<unsigned>(self, 0x74) != 0) {
        return 1;
    }
    return 0;
}

// Reads the same pair back out: the sum of the last two spans through the
// pointer, and twice the base figure at 0x00915f7c as the answer (`add
// eax,eax`, not a shift, but the same number).
unsigned Read_4fae20(unsigned* total) {
    *total = NFS_OBJ(bss_00915124) + NFS_OBJ(bss_00915120);
    return NFS_OBJ(bss_00915F7C) * 2;
}

// A callback: 0x006de300 hands this address and the object at 0x00919960 to
// 0x00724230. It sets one bit in the record hanging off +0x08 and leaves that
// record in eax, which is why it is not declared void.
void* SetBit_4faee0(void* context) {
    void* const record = At<void*>(context, 0x8);
    At<unsigned>(record, 0x18) |= 0x10000u;
    return record;
}

// The key/value lookup. A missing key answers zero, and so does a
// key whose stored value happens to be zero -- the original draws no line
// between the two.
unsigned Lookup_4faf50(unsigned key) {
    const unsigned count = NFS_OBJ(bss_00915FA8);
    for (unsigned index = 0; index < count; ++index) {
        if (kPairKeys[index] == key) {
            return kPairValues[index];
        }
    }
    return 0;
}

// A count at +0x30 and a summed size at +0x34, moved together. The count is
// stored before the item's size field is read, and the order is kept: if the
// item ever were the object itself, reading first would give a different sum.
template <bool Add>
void NFS_THISCALL Account(void* self, void* item) {
    if (Add) {
        At<int>(self, 0x30) += 1;
        At<int>(self, 0x34) += At<int>(item, 0x8);
    } else {
        At<int>(self, 0x30) -= 1;
        At<int>(self, 0x34) -= At<int>(item, 0x8);
    }
}

// Binary search over a sorted array of records, where the caller supplies the
// stride and the byte offset of the key inside a record; the answer is the
// address of the record, not of the key. Two things about it are not the
// textbook shape.
//
// It does not stop at the first hit. Once one match is found the walk carries
// on downwards while the neighbours keep matching, so the record returned is
// the first equal one -- a lower bound reached from the middle. The exit out
// of that walk returns the element reached so far, not the one the search
// landed on: the `jne` skips the `xor eax,eax` that the miss path uses.
//
// The guard is the argument check MSVC put first: a key that would not fit
// inside one record (offset plus the width of the key past the stride)
// answers null rather than reading across the boundary. That is where the two
// instances differ, and it is why the width is `sizeof(Key)` here and not a
// separate parameter -- 0x004fb2a0 tests +2 and 0x004fb330 tests +1.
//
// The midpoint is `(low + high) / 2` written as cdq/sub/sar, C's truncation
// towards zero rather than a shift.
template <class Key>
void* FindFirst(Key key, void* base, int count, unsigned key_offset,
                unsigned stride) {
    if (base == nullptr) {
        return nullptr;
    }
    if (count <= 0) {
        return nullptr;
    }
    if (key_offset + sizeof(Key) > stride) {
        return nullptr;
    }

    int low = 0;
    int high = count - 1;
    while (low <= high) {
        const int middle = (low + high) / 2;
        unsigned char* const element = static_cast<unsigned char*>(base) +
                                       static_cast<unsigned>(middle) * stride;
        const Key probe = *reinterpret_cast<Key*>(element + key_offset);
        if (key < probe) {
            high = middle - 1;
            continue;
        }
        if (key > probe) {
            low = middle + 1;
            continue;
        }
        unsigned char* found = element;
        int remaining = middle;
        while (remaining > 0) {
            if (*reinterpret_cast<Key*>(found - stride + key_offset) != key) {
                break;
            }
            found -= stride;
            --remaining;
        }
        return found;
    }
    return nullptr;
}

void NFS_THISCALL Construct_4fb5e0(void* self) {
    unsigned* const w = static_cast<unsigned*>(self);
    w[0] = w[1] = w[2] = 0;
}

// Four words out of the record at +0x0c: the pair at +0x70 and +0x7c move
// through integer registers, the pair at +0x74 and +0x78 through the stack of
// the coprocessor. All four are loaded before the first is stored, so a
// destination overlapping the source still reads the original values.
void NFS_THISCALL Copy_4fb770(void* self, void* result) {
    void* const source = At<void*>(self, 0xc);
    if (source == nullptr) {
        return;
    }
    const unsigned first = At<unsigned>(source, 0x70);
    const float second = At<float>(source, 0x74);
    const float third = At<float>(source, 0x78);
    const unsigned fourth = At<unsigned>(source, 0x7c);
    At<unsigned>(result, 0x0) = first;
    At<float>(result, 0x4) = second;
    At<float>(result, 0x8) = third;
    At<unsigned>(result, 0xc) = fourth;
}

unsigned NFS_THISCALL TestBit_4fb7e0(void* self) {
    void* const record = At<void*>(self, 0xc);
    if (record == nullptr) {
        return 0;
    }
    return At<unsigned char>(record, 0xe) & 0x40u;
}

int NFS_THISCALL Get_4fb800(void* self) {
    void* const record = At<void*>(self, 0xc);
    if (record == nullptr) {
        return 0;
    }
    return At<short>(record, 0x16);
}

// Two three-word groups handed out separately: +0x20 to +0x28 into the first
// result, +0x30 to +0x38 into the second. The original opens twelve bytes of
// frame and reads the whole of the second group into it before it stores the
// first word of the first group; both groups are read here before anything is
// written, for the same reason.
void NFS_THISCALL Split_4fb8f0(void* self, void* first, void* second) {
    const unsigned first_x = At<unsigned>(self, 0x20);
    const float first_y = At<float>(self, 0x24);
    const float first_z = At<float>(self, 0x28);
    const float second_x = At<float>(self, 0x30);
    const unsigned second_y = At<unsigned>(self, 0x34);
    const unsigned second_z = At<unsigned>(self, 0x38);
    At<unsigned>(first, 0x0) = first_x;
    At<float>(first, 0x4) = first_y;
    At<float>(first, 0x8) = first_z;
    At<float>(second, 0x0) = second_x;
    At<unsigned>(second, 0x4) = second_y;
    At<unsigned>(second, 0x8) = second_z;
}

// The same split, with a fourth word of 1.0f appended to each result: the two
// three-word groups are being widened into homogeneous points. The constant
// is the literal 0x3f800000 the original loads into ecx once and stores
// twice.
void NFS_THISCALL SplitHomogeneous_4fb940(void* self, void* first,
                                          void* second) {
    const unsigned first_x = At<unsigned>(self, 0x20);
    const float first_y = At<float>(self, 0x24);
    const float first_z = At<float>(self, 0x28);
    const float second_x = At<float>(self, 0x30);
    const unsigned second_y = At<unsigned>(self, 0x34);
    const unsigned second_z = At<unsigned>(self, 0x38);
    At<unsigned>(first, 0x0) = first_x;
    At<float>(first, 0x4) = first_y;
    At<float>(first, 0x8) = first_z;
    At<unsigned>(first, 0xc) = 0x3f800000u;
    At<float>(second, 0x0) = second_x;
    At<unsigned>(second, 0x4) = second_y;
    At<unsigned>(second, 0x8) = second_z;
    At<unsigned>(second, 0xc) = 0x3f800000u;
}

// Relocation after the block at 0x00925860 moved: walk the eight-byte entries
// at +0x2c, and where the pointer at +0x04 leads to a record whose owner
// (+0x68) is the one named, slide that pointer by the global delta. The
// bound at +0x19 is a signed byte, re-read on every turn.
void NFS_THISCALL Relocate_4fb9d0(void* self, void* owner) {
    for (int index = 0; index < At<signed char>(self, 0x19); ++index) {
        unsigned char* const entry = At<unsigned char*>(self, 0x2c) + index * 8;
        unsigned char* const held = *reinterpret_cast<unsigned char**>(entry + 4);
        if (At<void*>(held, 0x68) == owner) {
            *reinterpret_cast<unsigned char**>(entry + 4) =
                held + NFS_OBJ(bss_00925860);
        }
    }
}

// The same sweep matching the stored pointer itself rather than its owner.
// The first of the two stack arguments is read by neither the loop nor the
// guard -- the `ret 0x8` is what says there are two of them.
void NFS_THISCALL Relocate_4fba10(void* self, void*, void* target) {
    for (int index = 0; index < At<signed char>(self, 0x19); ++index) {
        unsigned char* const entry = At<unsigned char*>(self, 0x2c) + index * 8;
        if (*reinterpret_cast<void**>(entry + 4) == target) {
            *reinterpret_cast<unsigned char**>(entry + 4) =
                static_cast<unsigned char*>(target) +
                NFS_OBJ(bss_00925860);
        }
    }
}

// A second, shorter table at +0x3c of key/value pairs, length at +0x1a: every
// pair keyed by `from` has its value replaced. Unlike the two above, the
// length is read once and counted down, and a null replacement is refused
// before the table pointer is even loaded.
void NFS_THISCALL Retarget_4fba50(void* self, void* from, void* to) {
    if (to == nullptr) {
        return;
    }
    unsigned char* pair = At<unsigned char*>(self, 0x3c);
    int remaining = At<signed char>(self, 0x1a);
    if (remaining <= 0) {
        return;
    }
    do {
        if (*reinterpret_cast<void**>(pair) == from) {
            *reinterpret_cast<void**>(pair + 4) = to;
        }
        pair += 8;
        --remaining;
    } while (remaining != 0);
}

// Step through the array of 0x50-byte records at +0x80, whose length is the
// signed byte at +0x1b. Null asks for the first record; anything at or past
// the last one answers null, so the walk ends on its own. A pointer outside
// the array answers null as well, which is what makes it safe to feed the
// result straight back in.
void* NFS_THISCALL Next_4fba80(void* self, void* current) {
    unsigned char* const base = At<unsigned char*>(self, 0x80);
    const int count = At<signed char>(self, 0x1b);
    if (base == nullptr) {
        return nullptr;
    }
    if (count == 0) {
        return nullptr;
    }
    if (current == nullptr) {
        return base;
    }
    unsigned char* const at = static_cast<unsigned char*>(current);
    if (at < base) {
        return nullptr;
    }
    if (at >= base + (count - 1) * 0x50) {
        return nullptr;
    }
    return at + 0x50;
}

// The same walk driven to completion, looking for the record whose first word
// is the given key. The stepping is the body of Next_4fba80 open-coded inside
// the loop, guards and all, which is why the two are written apart rather
// than one calling the other: the original makes no call here.
void* NFS_THISCALL Find_4fbac0(void* self, unsigned key) {
    unsigned char* const base = At<unsigned char*>(self, 0x80);
    const int count = At<signed char>(self, 0x1b);
    unsigned char* at = nullptr;
    for (;;) {
        if (base == nullptr) {
            return nullptr;
        }
        if (count == 0) {
            return nullptr;
        }
        if (at == nullptr) {
            at = base;
        } else {
            if (at < base) {
                return nullptr;
            }
            if (at >= base + (count - 1) * 0x50) {
                return nullptr;
            }
            at += 0x50;
        }
        if (at == nullptr) {
            return nullptr;
        }
        if (*reinterpret_cast<unsigned*>(at) == key) {
            return at;
        }
    }
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fa660, nfs::render::Differs_4fa660);
NFS_DIAGNOSTIC_CODE(0x004fa660, nfs::render::Differs_4fa660);
NFS_BIND_CODE(0x004fa6a0, nfs::render::Offset_4fa6a0);
NFS_DIAGNOSTIC_CODE(0x004fa6a0, nfs::render::Offset_4fa6a0);
NFS_BIND_CODE(0x004fa8d0, nfs::render::SetFlag<0xa>);
NFS_DIAGNOSTIC_CODE(0x004fa8d0, nfs::render::SetFlag<0xa>);
NFS_BIND_CODE(0x004fa930, nfs::render::SetFlag<0x52>);
NFS_DIAGNOSTIC_CODE(0x004fa930, nfs::render::SetFlag<0x52>);
NFS_BIND_CODE(0x004fab20, nfs::render::Test_4fab20);
NFS_DIAGNOSTIC_CODE(0x004fab20, nfs::render::Test_4fab20);
NFS_BIND_CODE(0x004fae20, nfs::render::Read_4fae20);
NFS_DIAGNOSTIC_CODE(0x004fae20, nfs::render::Read_4fae20);
NFS_BIND_CODE(0x004faee0, nfs::render::SetBit_4faee0);
NFS_DIAGNOSTIC_CODE(0x004faee0, nfs::render::SetBit_4faee0);
NFS_BIND_CODE(0x004faf50, nfs::render::Lookup_4faf50);
NFS_DIAGNOSTIC_CODE(0x004faf50, nfs::render::Lookup_4faf50);
NFS_BIND_CODE(0x004fb120, nfs::render::Account<true>);
NFS_DIAGNOSTIC_CODE(0x004fb120, nfs::render::Account<true>);
NFS_BIND_CODE(0x004fb140, nfs::render::Account<false>);
NFS_DIAGNOSTIC_CODE(0x004fb140, nfs::render::Account<false>);
NFS_BIND_CODE(0x004fb160, nfs::render::Account<true>);
NFS_DIAGNOSTIC_CODE(0x004fb160, nfs::render::Account<true>);
NFS_BIND_CODE(0x004fb180, nfs::render::Account<false>);
NFS_DIAGNOSTIC_CODE(0x004fb180, nfs::render::Account<false>);
NFS_BIND_CODE(0x004fb2a0, nfs::render::FindFirst<unsigned short>);
NFS_DIAGNOSTIC_CODE(0x004fb2a0, nfs::render::FindFirst<unsigned short>);
NFS_BIND_CODE(0x004fb330, nfs::render::FindFirst<unsigned char>);
NFS_DIAGNOSTIC_CODE(0x004fb330, nfs::render::FindFirst<unsigned char>);
NFS_BIND_CODE(0x004fb5e0, nfs::render::Construct_4fb5e0);
NFS_DIAGNOSTIC_CODE(0x004fb5e0, nfs::render::Construct_4fb5e0);
NFS_BIND_CODE(0x004fb770, nfs::render::Copy_4fb770);
NFS_DIAGNOSTIC_CODE(0x004fb770, nfs::render::Copy_4fb770);
NFS_BIND_CODE(0x004fb7e0, nfs::render::TestBit_4fb7e0);
NFS_DIAGNOSTIC_CODE(0x004fb7e0, nfs::render::TestBit_4fb7e0);
NFS_BIND_CODE(0x004fb800, nfs::render::Get_4fb800);
NFS_DIAGNOSTIC_CODE(0x004fb800, nfs::render::Get_4fb800);
NFS_BIND_CODE(0x004fb8f0, nfs::render::Split_4fb8f0);
NFS_DIAGNOSTIC_CODE(0x004fb8f0, nfs::render::Split_4fb8f0);
NFS_BIND_CODE(0x004fb940, nfs::render::SplitHomogeneous_4fb940);
NFS_DIAGNOSTIC_CODE(0x004fb940, nfs::render::SplitHomogeneous_4fb940);
NFS_BIND_CODE(0x004fb9d0, nfs::render::Relocate_4fb9d0);
NFS_DIAGNOSTIC_CODE(0x004fb9d0, nfs::render::Relocate_4fb9d0);
NFS_BIND_CODE(0x004fba10, nfs::render::Relocate_4fba10);
NFS_DIAGNOSTIC_CODE(0x004fba10, nfs::render::Relocate_4fba10);
NFS_BIND_CODE(0x004fba50, nfs::render::Retarget_4fba50);
NFS_DIAGNOSTIC_CODE(0x004fba50, nfs::render::Retarget_4fba50);
NFS_BIND_CODE(0x004fba80, nfs::render::Next_4fba80);
NFS_DIAGNOSTIC_CODE(0x004fba80, nfs::render::Next_4fba80);
NFS_BIND_CODE(0x004fbac0, nfs::render::Find_4fbac0);
NFS_DIAGNOSTIC_CODE(0x004fbac0, nfs::render::Find_4fbac0);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x00404000, nfs::render::Construct_4fb5e0);
NFS_DIAGNOSTIC_CODE(0x00404000, nfs::render::Construct_4fb5e0);

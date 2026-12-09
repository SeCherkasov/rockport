#include "game/egami/image_descriptor.h"
#include "game/egami/shape_elements.h"
#include "game/egami/shape_memory.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/egami/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
unsigned Measure_7e9bf0(const void* self);
}  // namespace nfs::egami
namespace nfs::render {
}  // namespace nfs::render



// The run between 0x007E88F0 and 0x007EA5EC: the "shape" library of the EAGL
// renderer -- the same one whose assertions name
// D:\env\egami\realgraph\6\source\shape\cmn\shpcreate.cpp.
//
// One record format ties the whole run together. A shape is a chain of
// elements laid out inside a single block, and every link in it is a
// SELF-RELATIVE offset rather than a pointer: the word at +0x04 is the step to
// the next element, +0x08 is the step to the element's own payload, and zero
// means "none". That is what the four bodies around 0x007E8BD0 do -- add the
// offset back to the address it was read from -- and it is why the two list
// walks here are written with byte pointers rather than with a node type.
//
// The first byte of an element is its kind code; 0x007E8CA0 maps that code to
// a one-bit class through two MSVC jump tables, and the tables are dense
// enough that the switch is a lookup and not a jump. Every jump table in this
// run was read out of the image by hand: base, byte index table and targets.
// They all turned out to be sets of constants, which is why the bodies below
// carry bit masks with the table bytes quoted above them instead of switches.
//
// A word on the seven builders at the end (0x007E9F70 and after). Each is a
// field-by-field copy from a descriptor into a freshly allocated element, and
// each carries the same dead branch: the original computes `this + 0x10` (or
// `+ 0x20`), compares it against zero and writes a zero pair if it is zero.
// It never is. The comparison is left out here; GCC folds it away in either
// spelling, so the module comes out the same whether it is written or not.
//
// 0x007EA130 is reached through a thunk that puts ecx back. Its caller at
// 0x007EABB0 does `call` and then `mov edi,ecx` fifteen bytes later, against
// the object it just handed over -- MSVC knew the original never writes ecx,
// and ours does.

namespace nfs::egami {
void NFS_THISCALL ApplyFlags_7e9ef0(void* self, const void* source);
int SizeOf_7e9d50(const void* self);
}  // namespace nfs::egami

namespace nfs::egami {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// The block allocator behind every "Created ... Element" line: name, size,
// alignment, a second alignment, the caller's tag, and the file and line of
// the assertion.

// The three bits every descriptor hands to a builder, at the same three
// offsets each time. The original reloads the word at +0x00 before each of
// them; kept that way, it costs nothing.
void ExportThreeBits(const void* self, void* out) {
    At<unsigned>(out, 0x8) = (At<unsigned>(self, 0x0) >> 10) & 1u;
    At<unsigned>(out, 0xc) = (At<unsigned>(self, 0x0) >> 11) & 1u;
    At<unsigned>(out, 0x10) = (At<unsigned>(self, 0x0) >> 9) & 1u;
}

}  // namespace

// 0x007E88F0. Halving search over records keyed by the word at offset zero.
// The step is not a midpoint between two bounds: the count itself is halved
// every round and the base is moved past the probe only when the key is
// greater, which is the same search written without a second index.
//
// The subtraction is done on the zero-extended words and tested with `jle`,
// so the ordering is signed on values that can never be negative.
//
// Not registered here: 0x007E88F0 is replaced by FindRowByWordKey in
// frontend/wordkeyrows.cpp, and frontend/hud.cpp reaches it through CodeAt.
// This copy is parked and unchecked -- nothing calls it by name.
void* Search_7e88f0(unsigned code, void* table, unsigned count,
                    unsigned stride) {
    unsigned char* base = static_cast<unsigned char*>(table);
    unsigned remaining = count;
    while (remaining != 0u) {
        unsigned char* const probe = base + (remaining >> 1) * stride;
        const int order =
            static_cast<int>(static_cast<unsigned short>(code)) -
            static_cast<int>(*reinterpret_cast<unsigned short*>(probe));
        if (order == 0) {
            return probe;
        }
        if (order > 0) {
            base = probe + stride;
            --remaining;
        }
        remaining >>= 1;
    }
    return nullptr;
}

// 0x007E8A70. A ten-entry set over the codes 0x29..0x32. The byte table at
// 0x007E8A9C is 00 00 01 01 00 01 00 01 01 00 and the jump table at
// 0x007E8A94 sends entry 0 to `mov al,1` and entry 1 to the bare return, so
// the answer is true for indices 0, 1, 4, 6 and 9. Codes outside the range
// answer false.
bool InSetA_7e8a70(unsigned code) {
    const unsigned index = code - 0x29u;
    return index <= 9u && ((0x253u >> index) & 1u) != 0u;
}

// 0x007E8AB0. The byte the class table at 0x008C1548 holds for a code.
unsigned TableByte_7e8ab0(unsigned code) {
    return reinterpret_cast<const unsigned char*>(NFS_AT(rdata_008C1548))[code & 0xffu];
}

// 0x007E8AE0. The low byte of the argument into the first byte of the object.
void NFS_THISCALL StoreByte_7e8ae0(void* self, unsigned value) {
    At<unsigned char>(self, 0x0) = static_cast<unsigned char>(value);
}

// 0x007E8AF0. The word at +0x00 shifted past its low byte, masked by the
// argument.
unsigned NFS_THISCALL ShiftedAnd_7e8af0(void* self, unsigned mask) {
    return (At<unsigned>(self, 0x0) >> 8) & mask;
}

// 0x007E8B10. Replace the bits the mask names in everything above the low byte
// of the word at +0x00. The original builds the keep-mask as
// `(~mask << 8) | 0xff`, which leaves the low byte alone whatever the mask.
void NFS_THISCALL StoreField_7e8b10(void* self, unsigned mask,
                                    unsigned value) {
    const unsigned kept = At<unsigned>(self, 0x0) & ((~mask << 8) | 0xffu);
    At<unsigned>(self, 0x0) = kept | (value << 8);
}

// 0x007E8B70. One byte from the far side into the first byte of the object.
void NFS_THISCALL CopyByte_7e8b70(void* self, const void* source) {
    At<unsigned char>(self, 0x0) = *static_cast<const unsigned char*>(source);
}

// 0x007E8BD0, 0x007E8BE0, 0x007E8C10 and 0x007E9A80. A self-relative link
// resolved: the word at the offset is a step from the object's own address,
// and zero means there is nothing there.
//
// The pair at +0x08 differs from the pair at +0x04 by one instruction -- it
// falls out of the test with the loaded zero already in eax rather than
// clearing it -- which is the same answer.
template <unsigned Offset>
void* NFS_THISCALL RelativeAt(void* self) {
    const unsigned step = At<unsigned>(self, Offset);
    if (step == 0u) {
        return nullptr;
    }
    return static_cast<unsigned char*>(self) + step;
}

// 0x007E8BF0. The reverse: a pointer stored as the step from the object to it,
// and a null pointer stored as zero rather than as its own difference.
void NFS_THISCALL StoreRelative_7e8bf0(void* self, void* target) {
    if (target == nullptr) {
        At<unsigned>(self, 0x4) = 0u;
        return;
    }
    At<unsigned>(self, 0x4) = static_cast<unsigned>(
        static_cast<unsigned char*>(target) - static_cast<unsigned char*>(self));
}

// 0x007E8C50. The complement of 0x007E8A70 over the same ten codes, behind a
// guard: a code whose byte in the class table at 0x008C1548 is zero answers
// false outright, and a code past the ten answers true. The byte table at
// 0x007E8C90 is the same 00 00 01 01 00 01 00 01 01 00, but here the jump
// table at 0x007E8C88 has the two targets the other way round, so the answer
// is true for indices 2, 3, 5, 7 and 8.
bool InSetB_7e8c50(unsigned code) {
    if (reinterpret_cast<const unsigned char*>(NFS_AT(rdata_008C1548))[code & 0xffu] ==
        0u) {
        return false;
    }
    const unsigned index = code - 0x29u;
    if (index > 9u) {
        return true;
    }
    return ((0x1acu >> index) & 1u) != 0u;
}

// 0x007E8CA0. The class of an element, from the kind code in its first byte.
//
// Two jump tables, read out of the image. The first covers 0x69..0x81: the
// byte table at 0x007E8D18 names four singletons -- 0x69 gives 0x80, 0x6F
// gives 0x20, 0x7C gives 0x10, 0x81 gives 0x01 -- and sends everything else to
// the default. The second covers 0x29..0x32 with the byte table at 0x007E8D3C
// and answers 0x04 for the same five indices 0x007E8A70 accepts. What is left
// asks 0x007E8C50 and answers 0x02 or nothing; `neg al; sbb eax,eax; and 2` is
// that and no more.
unsigned NFS_THISCALL Kind_7e8ca0(void* self) {
    const unsigned code = At<unsigned>(self, 0x0) & 0xffu;

    const unsigned high = code - 0x69u;
    if (high <= 0x18u) {
        if (high == 0x00u) { return 0x80u; }
        if (high == 0x06u) { return 0x20u; }
        if (high == 0x13u) { return 0x10u; }
        if (high == 0x18u) { return 0x01u; }
    }

    const unsigned low = code - 0x29u;
    if (low <= 9u && ((0x253u >> low) & 1u) != 0u) {
        return 0x04u;
    }
    return InSetB_7e8c50(code) ? 0x02u : 0x00u;
}

// 0x007E8D50. The first element of the chain whose class is the one asked
// for. The chain ends either on a zero step or on a step that lands on the
// null address; the original tests both and so does this.
//
void* NFS_THISCALL Find_7e8d50(void* self, unsigned kind) {
    unsigned char* node = static_cast<unsigned char*>(self);
    while (node != nullptr) {
        if (Kind_7e8ca0(node) == kind) {
            return node;
        }
        const unsigned step = At<unsigned>(node, 0x4);
        if (step == 0u) {
            break;
        }
        node += step;
    }
    return nullptr;
}

unsigned char* FindShapeElement(void* shape, ShapeElementKind kind) {
    return static_cast<unsigned char*>(Find_7e8d50(shape, static_cast<unsigned>(kind)));
}

// 0x007E9280. Put an element into the chain behind the first element of its
// own class, or on the end of the chain if there is no such element. The
// answer is always true; it is `mov al,1` on every path.
//
// The original has no guard on either end. Reached with a null chain, or with
// a null element, it writes through the null pointer -- both are paths the
// game never takes, and neither is turned into a return here.
bool NFS_THISCALL Splice_7e9280(void* self, void* node) {
    unsigned char* const item = static_cast<unsigned char*>(node);
    const unsigned kind = Kind_7e8ca0(item);

    unsigned char* previous = nullptr;
    unsigned char* current = static_cast<unsigned char*>(self);
    while (current != nullptr) {
        if (Kind_7e8ca0(current) == kind) {
            const unsigned step = At<unsigned>(current, 0x4);
            unsigned char* const rest =
                (step != 0u) ? current + step : nullptr;
            At<unsigned>(item, 0x4) =
                (rest != nullptr) ? static_cast<unsigned>(rest - item) : 0u;
            At<unsigned>(current, 0x4) =
                static_cast<unsigned>(item - current);
            return true;
        }
        previous = current;
        const unsigned step = At<unsigned>(current, 0x4);
        if (step == 0u) {
            break;
        }
        current += step;
    }

    // Without the barrier GCC can see that `previous` is null on the path
    // where the chain was empty, and is free to do what it likes with the
    // stores that follow. The original simply makes them.
    asm volatile("" : "+r"(previous));
    At<unsigned>(previous, 0x4) = static_cast<unsigned>(item - previous);
    At<unsigned>(item, 0x4) = 0u;
    return true;
}

// 0x007E93E0. Two words in, and the third cleared.
void NFS_THISCALL Init_7e93e0(void* self, unsigned first, unsigned second) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned>(self, 0x8) = 0u;
}

// 0x007E9400. The object writes itself into +0x08 of the one it was handed.
void NFS_THISCALL StoreBackref_7e9400(void* self, void* target) {
    At<void*>(target, 0x8) = self;
}

// 0x007E94F0. Give a chain up, tail first: the next element, then the
// element's own payload if bit 11 says it owns one, then the element itself if
// bit 10 says the same. The word at +0x00 is re-read before each test.
//
// The payload address is the self-relative step at +0x08 resolved -- and when
// that step is zero the original hands the allocator a null pointer rather
// than the element. Kept.
//
// msvc/relay.cpp reaches this address; with the jump standing here that call
// site names the code that lives there -- `CodeAt`.
void Release_7e94f0(void* node) {
    unsigned char* const item = static_cast<unsigned char*>(node);

    const unsigned step = At<unsigned>(item, 0x4);
    if (step != 0u) {
        unsigned char* const next = item + step;
        if (next != nullptr) {
            Release_7e94f0(next);
        }
    }

    if ((At<unsigned>(item, 0x0) & 0x800u) != 0u) {
        const unsigned own = At<unsigned>(item, 0x8);
        void* const payload = (own != 0u) ? static_cast<void*>(item + own)
                                          : static_cast<void*>(nullptr);
        ::nfs::egami::ShapeMemory::Release(payload);
    }

    if ((At<unsigned>(item, 0x0) & 0x400u) != 0u) {
        ::nfs::egami::ShapeMemory::Release(item);
    }
}

// 0x007E9540. Three codes, written as one subtraction and two decrements.
bool InSet_7e9540(unsigned code) {
    return code == 0x60u || code == 0x61u || code == 0x62u;
}

// 0x007E9560. Eight codes, 0x08..0x0F. The jump table at 0x007E957C has all
// eight of its entries pointing at the same `mov al,1`, so the switch is a
// range test and nothing else.
bool InSet_7e9560(unsigned code) {
    return (code - 8u) <= 7u;
}

// 0x007E95A0. The same eight codes and two more, 0x79 and 0x7B. The jump table
// at 0x007E95C8 is again eight copies of one target.
bool InSet_7e95a0(unsigned code) {
    return code == 0x79u || code == 0x7bu || (code - 8u) <= 7u;
}

// 0x007E9600. Bit 8 of the word at +0x00 set from "the argument is exactly
// one" -- not from "the argument is not zero".
void NFS_THISCALL SetBit8_7e9600(void* self, unsigned value) {
    unsigned word = At<unsigned>(self, 0x0) & ~0x100u;
    if (value == 1u) {
        word |= 0x100u;
    }
    At<unsigned>(self, 0x0) = word;
}

// 0x007E9750, 0x007E9760 and 0x007E9970. The low word of the argument stored
// as a whole word. 0x007E9750 and 0x007E9970 are the same body twice.
template <unsigned Offset>
void NFS_THISCALL StoreWord(void* self, unsigned value) {
    At<unsigned>(self, Offset) = static_cast<unsigned short>(value);
}

// 0x007E9940. The top four bits of the word at +0x00.
void NFS_THISCALL SetTopNibble_7e9940(void* self, unsigned value) {
    At<unsigned>(self, 0x0) =
        (At<unsigned>(self, 0x0) & 0x0fffffffu) | (value << 28);
}

// 0x007E9980. Four words in at +0x10.
void NFS_THISCALL StoreFour_7e9980(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth) {
    At<unsigned>(self, 0x10) = first;
    At<unsigned>(self, 0x14) = second;
    At<unsigned>(self, 0x18) = third;
    At<unsigned>(self, 0x1c) = fourth;
}

// 0x007E99A0. The same four words back out, one through each pointer.
void NFS_THISCALL LoadFour_7e99a0(void* self, unsigned* first,
                                  unsigned* second, unsigned* third,
                                  unsigned* fourth) {
    *first = At<unsigned>(self, 0x10);
    *second = At<unsigned>(self, 0x14);
    *third = At<unsigned>(self, 0x18);
    *fourth = At<unsigned>(self, 0x1c);
}

// 0x007E99F0. A self-relative link at +0x08 with a length beside it at +0x0C;
// a null target clears both rather than storing its difference.
void NFS_THISCALL StorePair_7e99f0(void* self, void* target, unsigned length) {
    if (target == nullptr) {
        At<unsigned>(self, 0x8) = 0u;
        At<unsigned>(self, 0xc) = 0u;
        return;
    }
    At<unsigned>(self, 0x8) = static_cast<unsigned>(
        static_cast<unsigned char*>(target) - static_cast<unsigned char*>(self));
    At<unsigned>(self, 0xc) = length;
}

// 0x007E9B40. Set a texture descriptor up: clear the whole hundred and fifty
// two bytes, mark it kind 2, turn the depth into a format code through
// 0x007EB150, and fill the four fields the caller passed.
//
// The tail is the ten format codes of 0x007E95A0 written a second time --
// 0x79, 0x7B and 0x08..0x0F, and the jump table at 0x007E9BB8 is one entry
// that every index of the byte table reaches. For those the descriptor also
// gets kind bit 2, the constant 0x2A at +0x54, and a single bit at +0x5C
// chosen by the depth.
void* NFS_THISCALL Init_7e9b40(void* self, unsigned width, unsigned height,
                               unsigned depth, unsigned tag) {
    using DepthFn = unsigned(unsigned);

    ImageDescriptor::ResetStorage(self);
    At<unsigned>(self, 0x4) = 2u;

    const unsigned format = ::nfs::CodeAt<DepthFn>(0x007eb150u)(depth);

    At<unsigned>(self, 0x18) = width;
    At<unsigned>(self, 0x28) = tag;
    At<unsigned>(self, 0x14) = format;
    At<unsigned>(self, 0x1c) = height;

    if (format == 0x79u || format == 0x7bu || (format - 8u) <= 7u) {
        At<unsigned>(self, 0x4) |= 4u;
        At<unsigned>(self, 0x54) = 0x2au;
        At<unsigned>(self, 0x5c) = 1u << (depth & 31u);
    }
    return self;
}

// 0x007E9BD0. The out-of-line copy of the three-way choice that 0x007E9D50
// carries inline: four bits of width answer 0x10, eight answer 0x100, and
// anything else answers zero.
//
// Its argument arrives in eax and nowhere else, and it takes nothing off the
// stack -- MSVC handed the value out in a register outside any convention.
unsigned NFS_REGPARM3 Select_7e9bd0(unsigned width) {
    if (width == 4u) {
        return 0x10u;
    }
    return (width == 8u) ? 0x100u : 0u;
}

// 0x007E9DE0, 0x007E9E00 and 0x007E9E20. Three sizes of a descriptor's
// payload, each a field and a header.
unsigned Span_7e9de0(const void* self) {
    return At<unsigned>(self, 0x90) + 0x11u;
}

unsigned Span_7e9e00(const void* self) {
    return At<unsigned>(self, 0x84) + 0x10u;
}

unsigned Span_7e9e20(const void* self) {
    return At<unsigned>(self, 0x80) * At<unsigned>(self, 0x7c) * 4u + 0x20u;
}

// 0x007E9E40. What a whole shape will take: the flags at +0x04 name which
// elements the descriptor asks for, and each one is added on after the running
// total is rounded up to sixteen -- but only when the total is not already
// zero, so the first element added starts at nothing.
//
// The rounding is written two ways in the original. Bits 2, 8 and 4 use
// `(n + 15) & ~15`; bits 7 and 5 use `((n - 1) & ~15) + 16`. Both are kept as
// they stand: the two agree on every value the total can hold, and the choice
// is the compiler's, not the code's.
//
// The byte at +0x04 is read for bit 1 before 0x007E9BF0 runs and the whole
// word is read again afterwards, which is why there are two loads here.
unsigned TotalSpan_7e9e40(const void* self) {
    using MeasureFn = unsigned(const void*);

    unsigned total = 0u;
    if ((At<unsigned char>(self, 0x4) & 0x02u) != 0u) {
        total = ::nfs::Named<MeasureFn>(&::nfs::egami::Measure_7e9bf0)(self);
    }

    const unsigned flags = At<unsigned>(self, 0x4);

    if ((flags & 0x004u) != 0u) {
        if (total != 0u && At<unsigned>(self, 0x60) == 0u) {
            total = (total + 0xfu) & ~0xfu;
        }
        total += static_cast<unsigned>(nfs::egami::SizeOf_7e9d50(self));
    }
    if ((flags & 0x100u) != 0u) {
        if (total != 0u) {
            total = (total + 0xfu) & ~0xfu;
        }
        total += 0x20u;
    }
    if ((flags & 0x010u) != 0u) {
        if (total != 0u) {
            total = (total + 0xfu) & ~0xfu;
        }
        total += At<unsigned>(self, 0x80) * At<unsigned>(self, 0x7c) * 4u +
                 0x20u;
    }
    if ((flags & 0x080u) != 0u) {
        if (total != 0u) {
            total = ((total - 1u) & ~0xfu) + 0x10u;
        }
        total += At<unsigned>(self, 0x84) + 0x10u;
    }
    if ((flags & 0x020u) != 0u) {
        if (total != 0u) {
            total = ((total - 1u) & ~0xfu) + 0x10u;
        }
        total += At<unsigned>(self, 0x90) + 0x11u;
    }
    return total;
}

// 0x007E9F70. The image element built out of a texture descriptor.
//
// The first byte of the element is the descriptor's format code, and the word
// that byte sits in is then read back whole and rebuilt: bit 22 from "the
// field at +0x58 is exactly one", the byte and the top nibble cleared, and the
// low byte put back from the copy that was taken before the masking. The
// element's payload starts at +0x20 and is as long as 0x007E9D50 says less
// that header.
void NFS_THISCALL Fill_7e9f70(void* self, const void* source) {
    nfs::egami::ApplyFlags_7e9ef0(self, source);

    At<unsigned char>(self, 0x0) = At<unsigned char>(source, 0x54);

    unsigned word = At<unsigned>(self, 0x0);
    At<unsigned>(self, 0x18) = At<unsigned short>(source, 0x5c);
    word &= 0xffbfffffu;
    At<unsigned>(self, 0x1c) = 1u;

    unsigned rebuilt = (At<unsigned>(source, 0x58) == 1u) ? 0x400000u : 0u;
    rebuilt |= word;
    rebuilt &= 0xfeffff00u;
    At<unsigned>(self, 0x0) = (rebuilt | (word & 0xffu)) & 0x0fffffffu;

    const unsigned span =
        static_cast<unsigned>(nfs::egami::SizeOf_7e9d50(source));
    At<unsigned>(self, 0x8) = 0x20u;
    At<unsigned>(self, 0xc) = span - 0x20u;
}

// 0x007EA050. The palette element: four words of the descriptor and a payload
// that starts at +0x20 with no length recorded.
void NFS_THISCALL Fill_7ea050(void* self, const void* source) {
    nfs::egami::ApplyFlags_7e9ef0(self, source);
    At<unsigned char>(self, 0x0) = 0x7au;

    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x6c);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x70);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x68);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x64);
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x8) = 0x20u;
}

// 0x007EA0A0. The same palette element, allocated first. The two masks on the
// word at +0x00 clear bit 10 and set it again, which is a set and nothing
// else.
void* Create_7ea0a0(const void* source, unsigned tag) {
    void* const self = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18E8)), 0x20u, 0x10u, 0x20u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18B0)), 0x23cu);

    nfs::egami::ApplyFlags_7e9ef0(self, source);
    At<unsigned char>(self, 0x0) = 0x7au;

    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x6c);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x70);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x68);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x64);
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x8) = 0x20u;
    At<unsigned>(self, 0x0) |= 0x400u;
    return self;
}

// 0x007EA130. The hot-spot element: four words of the descriptor, and a
// payload of one word per cell behind a header of 0x20. The length recorded at
// +0x0C is the payload without that header, which the original writes as
// `cells * 4 + 0x20 - 0x20`.
void NFS_THISCALL Fill_7ea130Body(void* self, const void* source) {
    nfs::egami::ApplyFlags_7e9ef0(self, source);
    At<unsigned char>(self, 0x0) = 0x7cu;

    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x74);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x78);
    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x7c);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x80);

    const unsigned span =
        At<unsigned>(source, 0x7c) * At<unsigned>(source, 0x80) * 4u + 0x20u;
    At<unsigned>(self, 0x8) = 0x20u;
    At<unsigned>(self, 0xc) = span - 0x20u;
}

NFS_KEEP_ECX_THISCALL_R(1, void, Fill_7ea130, (void*, const void*),
                        Fill_7ea130Body)

// 0x007EA190. The hot-spot element, allocated first.
void* Create_7ea190(const void* source, unsigned tag) {
    const unsigned span =
        At<unsigned>(source, 0x80) * At<unsigned>(source, 0x7c) * 4u + 0x20u;

    void* const self = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18FC)), span, 0x10u, 0x20u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18B0)), 0x265u);

    Fill_7ea130(self, source);
    At<unsigned>(self, 0x0) |= 0x400u;
    return self;
}

// 0x007EA1F0. The name element: a payload of one string at +0x10, which is
// filled in on the spot with "EAGL" and the descriptor's index.
void NFS_THISCALL Fill_7ea1f0(void* self, const void* source) {

    nfs::egami::ApplyFlags_7e9ef0(self, source);
    const unsigned index = At<unsigned>(source, 0x84);

    At<unsigned char>(self, 0x0) = 0x69u;
    At<unsigned>(self, 0x8) = 0x10u;
    At<unsigned>(self, 0xc) = index;

    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        static_cast<char*>(self) + 0x10,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1918)), index);
}

// 0x007EA260. The name element, allocated first.
void* Create_7ea260(const void* source, unsigned tag) {
    const unsigned span = At<unsigned>(source, 0x84) + 0x10u;

    void* const self = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1898)), span, 0x10u, 0x10u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18B0)), 0x28cu);

    Fill_7ea1f0(self, source);
    At<unsigned>(self, 0x0) |= 0x400u;
    return self;
}

// 0x007EA2B0. The comment element: a payload of one string at +0x10, as long
// as the descriptor's length plus a terminator, less that header.
void NFS_THISCALL Fill_7ea2b0(void* self, const void* source) {
    nfs::egami::ApplyFlags_7e9ef0(self, source);
    At<unsigned char>(self, 0x0) = 0x6fu;

    const unsigned span = At<unsigned>(source, 0x90) + 0x11u;
    At<unsigned>(self, 0x8) = 0x10u;
    At<unsigned>(self, 0xc) = span - 0x10u;
}

// 0x007EA2F0. The comment element, allocated first. The length is taken out of
// the descriptor twice, once for the allocation and once for the field.
void* Create_7ea2f0(const void* source, unsigned tag) {
    const unsigned span = At<unsigned>(source, 0x90) + 0x11u;

    void* const self = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1920)), span, 0x10u, 0x10u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18B0)), 0x2afu);

    nfs::egami::ApplyFlags_7e9ef0(self, source);
    At<unsigned char>(self, 0x0) = 0x6fu;

    At<unsigned>(self, 0xc) = (At<unsigned>(source, 0x90) + 0x11u) - 0x10u;
    At<unsigned>(self, 0x0) |= 0x400u;
    At<unsigned>(self, 0x8) = 0x10u;
    return self;
}

// 0x007EA380. Three bits of the element's word at +0x00 spread into three
// whole words of a descriptor.
void NFS_THISCALL Export_7ea380(void* self, void* out) {
    ExportThreeBits(self, out);
}

// 0x007EA470. The same three bits, and what an image element carries: the
// kind code, the word at +0x18, and bit 22.
void NFS_THISCALL Export_7ea470(void* self, void* out) {
    ExportThreeBits(self, out);
    At<unsigned>(out, 0x4) |= 0x4u;
    At<unsigned>(out, 0x54) = At<unsigned>(self, 0x0) & 0xffu;
    At<unsigned>(out, 0x5c) = At<unsigned>(self, 0x18);
    At<unsigned>(out, 0x58) = (At<unsigned>(self, 0x0) >> 22) & 1u;
}

// 0x007EA4C0. The same three bits, and the four words a palette element
// carries.
void NFS_THISCALL Export_7ea4c0(void* self, void* out) {
    ExportThreeBits(self, out);
    At<unsigned>(out, 0x4) |= 0x100u;
    At<unsigned>(out, 0x64) = At<unsigned>(self, 0x10);
    At<unsigned>(out, 0x68) = At<unsigned>(self, 0x14);
    At<unsigned>(out, 0x6c) = At<unsigned>(self, 0x18);
    At<unsigned>(out, 0x70) = At<unsigned>(self, 0x1c);
}

// 0x007EA510. The same three bits, and the four words a hot-spot element
// carries.
void NFS_THISCALL Export_7ea510(void* self, void* out) {
    ExportThreeBits(self, out);
    At<unsigned>(out, 0x4) |= 0x10u;
    At<unsigned>(out, 0x74) = At<unsigned>(self, 0x10);
    At<unsigned>(out, 0x78) = At<unsigned>(self, 0x14);
    At<unsigned>(out, 0x7c) = At<unsigned>(self, 0x18);
    At<unsigned>(out, 0x80) = At<unsigned>(self, 0x1c);
}

// 0x007EA560. The same three bits, and the one word a name element carries.
void NFS_THISCALL Export_7ea560(void* self, void* out) {
    ExportThreeBits(self, out);
    At<unsigned>(out, 0x4) |= 0x80u;
    At<unsigned>(out, 0x84) = At<unsigned>(self, 0xc);
}

// 0x007EA5A0. The same three bits, and the length of the comment element's
// string -- measured on the spot, and measured through the self-relative link
// at +0x08, which the original resolves to a null pointer when the step is
// zero rather than to the element.
//
// The count is read one byte at a time through a volatile pointer on purpose.
// Written as a plain loop, GCC at -O3 turns it into a call to strlen, and
// the original makes no call there. The barrier is there for the same reason
// as the one in 0x007E9280: left visible, the null pointer of the zero-step
// path is a read GCC is free to replace with a trap, and the original simply
// makes it.
void NFS_THISCALL Export_7ea5a0(void* self, void* out) {
    ExportThreeBits(self, out);
    At<unsigned>(out, 0x4) |= 0x20u;

    const unsigned step = At<unsigned>(self, 0x8);
    const volatile char* text = reinterpret_cast<const volatile char*>(
        (step != 0u) ? static_cast<unsigned char*>(self) + step : nullptr);
    asm volatile("" : "+r"(text));

    unsigned length = 0u;
    while (text[length] != '\0') {
        ++length;
    }
    At<unsigned>(out, 0x90) = length;
}

// A kind-0x100 palette descriptor has four data words plus its header.
__attribute__((noipa, no_icf)) unsigned PaletteDescriptorElementSize(const void*) {
    return 0x20u;
}

}  // namespace nfs::egami

// 0x007E88F0 gets no replacement line here: it is registered once, in
// frontend/wordkeyrows.cpp, and a second line would be a duplicate hook. The
// line is left out rather than commented, because the tools read the macro
// out of the source text without stripping comments first.

NFS_BIND_CODE(0x007e9dd0, nfs::egami::PaletteDescriptorElementSize);
NFS_DIAGNOSTIC_CODE(0x007e9dd0, nfs::egami::PaletteDescriptorElementSize);
NFS_BIND_CODE(0x007e8a70, nfs::egami::InSetA_7e8a70);
NFS_DIAGNOSTIC_CODE(0x007e8a70, nfs::egami::InSetA_7e8a70);
NFS_BIND_CODE(0x007e8ab0, nfs::egami::TableByte_7e8ab0);
NFS_DIAGNOSTIC_CODE(0x007e8ab0, nfs::egami::TableByte_7e8ab0);
NFS_BIND_CODE(0x007e8ae0, nfs::egami::StoreByte_7e8ae0);
NFS_DIAGNOSTIC_CODE(0x007e8ae0, nfs::egami::StoreByte_7e8ae0);
NFS_BIND_CODE(0x007e8af0, nfs::egami::ShiftedAnd_7e8af0);
NFS_DIAGNOSTIC_CODE(0x007e8af0, nfs::egami::ShiftedAnd_7e8af0);
NFS_BIND_CODE(0x007e8b10, nfs::egami::StoreField_7e8b10);
NFS_DIAGNOSTIC_CODE(0x007e8b10, nfs::egami::StoreField_7e8b10);
NFS_BIND_CODE(0x007e8b70, nfs::egami::CopyByte_7e8b70);
NFS_DIAGNOSTIC_CODE(0x007e8b70, nfs::egami::CopyByte_7e8b70);

NFS_BIND_CODE(0x007e8bd0, nfs::egami::RelativeAt<0x4>);
NFS_DIAGNOSTIC_CODE(0x007e8bd0, nfs::egami::RelativeAt<0x4>);
NFS_BIND_CODE(0x007e8be0, nfs::egami::RelativeAt<0x4>);
NFS_DIAGNOSTIC_CODE(0x007e8be0, nfs::egami::RelativeAt<0x4>);
NFS_BIND_CODE(0x007e8c10, nfs::egami::RelativeAt<0x8>);
NFS_DIAGNOSTIC_CODE(0x007e8c10, nfs::egami::RelativeAt<0x8>);
NFS_BIND_CODE(0x007e8d50, nfs::egami::Find_7e8d50);
NFS_DIAGNOSTIC_CODE(0x007e8d50, nfs::egami::Find_7e8d50);
NFS_BIND_CODE(0x007e94f0, nfs::egami::Release_7e94f0);
NFS_DIAGNOSTIC_CODE(0x007e94f0, nfs::egami::Release_7e94f0);
NFS_BIND_CODE(0x007e9a80, nfs::egami::RelativeAt<0x8>);
NFS_DIAGNOSTIC_CODE(0x007e9a80, nfs::egami::RelativeAt<0x8>);

NFS_BIND_CODE(0x007e8bf0, nfs::egami::StoreRelative_7e8bf0);
NFS_DIAGNOSTIC_CODE(0x007e8bf0, nfs::egami::StoreRelative_7e8bf0);
NFS_BIND_CODE(0x007e8c50, nfs::egami::InSetB_7e8c50);
NFS_DIAGNOSTIC_CODE(0x007e8c50, nfs::egami::InSetB_7e8c50);
NFS_BIND_CODE(0x007e8ca0, nfs::egami::Kind_7e8ca0);
NFS_DIAGNOSTIC_CODE(0x007e8ca0, nfs::egami::Kind_7e8ca0);

NFS_BIND_CODE(0x007e9280, nfs::egami::Splice_7e9280);
NFS_DIAGNOSTIC_CODE(0x007e9280, nfs::egami::Splice_7e9280);
NFS_BIND_CODE(0x007e93e0, nfs::egami::Init_7e93e0);
NFS_DIAGNOSTIC_CODE(0x007e93e0, nfs::egami::Init_7e93e0);
NFS_BIND_CODE(0x007e9400, nfs::egami::StoreBackref_7e9400);
NFS_DIAGNOSTIC_CODE(0x007e9400, nfs::egami::StoreBackref_7e9400);

NFS_BIND_CODE(0x007e9540, nfs::egami::InSet_7e9540);
NFS_DIAGNOSTIC_CODE(0x007e9540, nfs::egami::InSet_7e9540);
NFS_BIND_CODE(0x007e9560, nfs::egami::InSet_7e9560);
NFS_DIAGNOSTIC_CODE(0x007e9560, nfs::egami::InSet_7e9560);
NFS_BIND_CODE(0x007e95a0, nfs::egami::InSet_7e95a0);
NFS_DIAGNOSTIC_CODE(0x007e95a0, nfs::egami::InSet_7e95a0);
NFS_BIND_CODE(0x007e9600, nfs::egami::SetBit8_7e9600);
NFS_DIAGNOSTIC_CODE(0x007e9600, nfs::egami::SetBit8_7e9600);

NFS_BIND_CODE(0x007e9750, nfs::egami::StoreWord<0x18>);
NFS_DIAGNOSTIC_CODE(0x007e9750, nfs::egami::StoreWord<0x18>);
NFS_BIND_CODE(0x007e9760, nfs::egami::StoreWord<0x1c>);
NFS_DIAGNOSTIC_CODE(0x007e9760, nfs::egami::StoreWord<0x1c>);
NFS_BIND_CODE(0x007e9970, nfs::egami::StoreWord<0x18>);
NFS_DIAGNOSTIC_CODE(0x007e9970, nfs::egami::StoreWord<0x18>);

NFS_BIND_CODE(0x007e9940, nfs::egami::SetTopNibble_7e9940);
NFS_DIAGNOSTIC_CODE(0x007e9940, nfs::egami::SetTopNibble_7e9940);
NFS_BIND_CODE(0x007e9980, nfs::egami::StoreFour_7e9980);
NFS_DIAGNOSTIC_CODE(0x007e9980, nfs::egami::StoreFour_7e9980);
NFS_BIND_CODE(0x007e99a0, nfs::egami::LoadFour_7e99a0);
NFS_DIAGNOSTIC_CODE(0x007e99a0, nfs::egami::LoadFour_7e99a0);
NFS_BIND_CODE(0x007e99f0, nfs::egami::StorePair_7e99f0);
NFS_DIAGNOSTIC_CODE(0x007e99f0, nfs::egami::StorePair_7e99f0);
NFS_BIND_CODE(0x007e9b40, nfs::egami::Init_7e9b40);
NFS_DIAGNOSTIC_CODE(0x007e9b40, nfs::egami::Init_7e9b40);
NFS_BIND_CODE(0x007e9bd0, nfs::egami::Select_7e9bd0);
NFS_DIAGNOSTIC_CODE(0x007e9bd0, nfs::egami::Select_7e9bd0);

NFS_BIND_CODE(0x007e9de0, nfs::egami::Span_7e9de0);
NFS_DIAGNOSTIC_CODE(0x007e9de0, nfs::egami::Span_7e9de0);
NFS_BIND_CODE(0x007e9e00, nfs::egami::Span_7e9e00);
NFS_DIAGNOSTIC_CODE(0x007e9e00, nfs::egami::Span_7e9e00);
NFS_BIND_CODE(0x007e9e20, nfs::egami::Span_7e9e20);
NFS_DIAGNOSTIC_CODE(0x007e9e20, nfs::egami::Span_7e9e20);
NFS_BIND_CODE(0x007e9e40, nfs::egami::TotalSpan_7e9e40);
NFS_DIAGNOSTIC_CODE(0x007e9e40, nfs::egami::TotalSpan_7e9e40);

NFS_BIND_CODE(0x007e9f70, nfs::egami::Fill_7e9f70);
NFS_DIAGNOSTIC_CODE(0x007e9f70, nfs::egami::Fill_7e9f70);
NFS_BIND_CODE(0x007ea050, nfs::egami::Fill_7ea050);
NFS_DIAGNOSTIC_CODE(0x007ea050, nfs::egami::Fill_7ea050);
NFS_BIND_CODE(0x007ea0a0, nfs::egami::Create_7ea0a0);
NFS_DIAGNOSTIC_CODE(0x007ea0a0, nfs::egami::Create_7ea0a0);
NFS_BIND_CODE(0x007ea130, nfs::egami::Fill_7ea130);
NFS_DIAGNOSTIC_CODE(0x007ea130, nfs::egami::Fill_7ea130);
NFS_BIND_CODE(0x007ea190, nfs::egami::Create_7ea190);
NFS_DIAGNOSTIC_CODE(0x007ea190, nfs::egami::Create_7ea190);
NFS_BIND_CODE(0x007ea1f0, nfs::egami::Fill_7ea1f0);
NFS_DIAGNOSTIC_CODE(0x007ea1f0, nfs::egami::Fill_7ea1f0);
NFS_BIND_CODE(0x007ea260, nfs::egami::Create_7ea260);
NFS_DIAGNOSTIC_CODE(0x007ea260, nfs::egami::Create_7ea260);
NFS_BIND_CODE(0x007ea2b0, nfs::egami::Fill_7ea2b0);
NFS_DIAGNOSTIC_CODE(0x007ea2b0, nfs::egami::Fill_7ea2b0);
NFS_BIND_CODE(0x007ea2f0, nfs::egami::Create_7ea2f0);
NFS_DIAGNOSTIC_CODE(0x007ea2f0, nfs::egami::Create_7ea2f0);

NFS_BIND_CODE(0x007ea380, nfs::egami::Export_7ea380);
NFS_DIAGNOSTIC_CODE(0x007ea380, nfs::egami::Export_7ea380);
NFS_BIND_CODE(0x007ea470, nfs::egami::Export_7ea470);
NFS_DIAGNOSTIC_CODE(0x007ea470, nfs::egami::Export_7ea470);
NFS_BIND_CODE(0x007ea4c0, nfs::egami::Export_7ea4c0);
NFS_DIAGNOSTIC_CODE(0x007ea4c0, nfs::egami::Export_7ea4c0);
NFS_BIND_CODE(0x007ea510, nfs::egami::Export_7ea510);
NFS_DIAGNOSTIC_CODE(0x007ea510, nfs::egami::Export_7ea510);
NFS_BIND_CODE(0x007ea560, nfs::egami::Export_7ea560);
NFS_DIAGNOSTIC_CODE(0x007ea560, nfs::egami::Export_7ea560);
NFS_BIND_CODE(0x007ea5a0, nfs::egami::Export_7ea5a0);
NFS_DIAGNOSTIC_CODE(0x007ea5a0, nfs::egami::Export_7ea5a0);

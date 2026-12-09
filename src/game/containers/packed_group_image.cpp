#include "game/containers/packed_group_image.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include <cstdint>

namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(std::uintptr_t address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Write(std::uintptr_t address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
unsigned HeaderStorage(unsigned records) {
    return ((records + 15u) & 0xfffffff0u) * 16u;
}

unsigned PlaneStorageChoice(unsigned index) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return Read(0x008A3524u + index * sizeof(unsigned));
#else
    static constexpr unsigned choices[] = {4u, 16u, 32u, 64u};
    return choices[index];
#endif
}
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Start of a node's 16-byte records: +0xC, taken as a record count from
// the node itself when bit 1 of +0x4 is set.
inline unsigned char* RecordStart(unsigned char* node) {
    unsigned char* base = At<unsigned char*>(node, 0xc);
    if ((At<unsigned>(node, 0x4) & 0x2u) != 0) {
        base = node + reinterpret_cast<unsigned>(base) * 0x10u;
    }
    return base;
}

template <class T>
T& ImageWord(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The child array of a descriptor: with bit 1 of the flags word +0x4 the
// word +0xC counts 16-byte records from the descriptor itself, otherwise it
// is the address of the array.
unsigned ChildRecordsAddress(unsigned node) {
    const unsigned base = ImageWord<unsigned>(node + 0xc);
    if ((ImageWord<unsigned>(node + 0x4) & 2u) != 0u) {
        return node + (base << 4);
    }
    return base;
}

}  // namespace

// 0x5CF6B0, 168 bytes. Measures a record tree: answers the record count,
// the node's +0x8 leaves plus one for itself and, for every child (the
// first +0x4 >> 5 records), the child's own count plus 0xE; the leaves'
// payload sizes (+0x4 >> 8 of each, rounded up to 0x100) are added to
// `*bytes`. Both ends are re-read on every step, as in the original.
// Thiscall, `ret 0x4`.
unsigned NFS_THISCALL PackedGroupImage::MeasureTree(void* self, unsigned* bytes) {
    unsigned char* const node = static_cast<unsigned char*>(self);
    unsigned count = At<unsigned>(node, 0x8) + 1;
    unsigned char* child = RecordStart(node);
    while (child != RecordStart(node) +
                        (At<unsigned>(node, 0x4) >> 5) * 0x10u) {
        count += MeasureTree(child, bytes) + 0xeu;
        child += 0x10u;
    }
    unsigned char* leaf =
        RecordStart(node) + (At<unsigned>(node, 0x4) >> 5) * 0x10u;
    while (leaf != RecordStart(node) + ((At<unsigned>(node, 0x4) >> 5) +
                                           At<unsigned>(node, 0x8)) *
                                              0x10u) {
        *bytes += ((At<unsigned>(leaf, 0x4) >> 8) + 0xffu) & 0xffffff00u;
        leaf += 0x10u;
    }
    return count;
}

// 0x5CF8B0, 275 bytes. Packs the payloads of a record tree into one
// block: every leaf record whose kind ((+0x4 >> 3) & 0x1F) is `kind` and
// whose size (+0x4 >> 8) is not zero has its payload copied (a dword run
// and a byte tail) to `cursor` rounded up to `align`, and is rewritten to
// point there relatively (bit 1 of +0x4 raised, +0xC the distance from the
// record); the children are then packed by this same function one after
// another. `origin` and `flag` only go down to the children. Answers the
// bytes the cursor moved. Both loop ends are taken once, before the walk.
// Thiscall, `ret 0x14`.
unsigned NFS_THISCALL PackedGroupImage::PackTreePlane(void* self, unsigned origin,
    unsigned cursor, unsigned kind, unsigned align, unsigned flag) {
    unsigned char* const node = static_cast<unsigned char*>(self);
    const unsigned start = cursor;
    unsigned char* const base = RecordStart(node);
    const unsigned children = At<unsigned>(node, 0x4) >> 5;
    unsigned char* const childEnd = base + children * 0x10u;
    unsigned char* const leafEnd = childEnd + At<unsigned>(node, 0x8) * 0x10u;
    for (unsigned char* leaf = childEnd; leaf < leafEnd; leaf += 0x10u) {
        const unsigned word = At<unsigned>(leaf, 0x4);
        if (((word >> 3) & 0x1fu) != kind || (word >> 8) == 0) {
            continue;
        }
        cursor = (cursor + (align - 1)) & ~(align - 1);
        const unsigned char* source =
            (word & 0x2u) != 0
                ? leaf + At<unsigned>(leaf, 0xc)
                : At<const unsigned char*>(leaf, 0xc);
        CopyBlock(reinterpret_cast<void*>(cursor), source, word >> 8);
        const unsigned packed = At<unsigned>(leaf, 0x4) | 0x2u;
        ::nfs::StoreWord<unsigned>(leaf, 0xc,
            cursor - reinterpret_cast<unsigned>(leaf));
        At<unsigned>(leaf, 0x4) = packed;
        cursor += packed >> 8;
    }
    for (unsigned char* child = base; child < childEnd; child += 0x10u) {
        cursor += PackTreePlane(child, origin, cursor, kind, align, flag);
    }
    return cursor - start;
}

// 0x005CF760, 331 bytes. Flattens a descriptor tree into 16-byte records.
// With a non-null `out` the node itself is written there (0x005C7ED0,
// thiscall, `ret 0x8`, with `index`). The records past the first
// flags>>5 children (the +0x8 of them) are copied in place of the inlined
// 0x005C7D10 to out + (index + flags>>5) * 16, each guarded by the
// placement test on the record (0x005CF7C7); the fourth word is +0xC of
// the source when bit 2 of its flags is set and of address 0 otherwise
// (the `neg; sbb; not; and` at 0x005CF7D6 read unconditionally). Then
// every one of the first flags>>5 children is flattened recursively into
// out + i * 16 with the running next index less i; the answer is the next
// free index. Every bound is re-read each turn. Thiscall, three stack
// words (out E+4, index E+8, the passed-through word E+0xC), `ret 0xc`.
unsigned NFS_THISCALL PackedGroupImage::FlattenTree(void* self, unsigned out,
    unsigned index, unsigned extra) {
    const unsigned node = reinterpret_cast<unsigned>(self);
    if (out != 0u) {
        WriteFlatRecord(reinterpret_cast<void*>(out), self, index);
    }
    unsigned record =
        out + 4u + (((ImageWord<unsigned>(node + 0x4) >> 5) + index) << 4);
    unsigned source = ChildRecordsAddress(node) +
                      ((ImageWord<unsigned>(node + 0x4) >> 5) << 4);
    for (;;) {
        const unsigned end =
            ChildRecordsAddress(node) +
            (((ImageWord<unsigned>(node + 0x4) >> 5) +
              ImageWord<unsigned>(node + 0x8))
             << 4);
        if (source >= end) {
            break;
        }
        if (record - 4u != 0u) {
            const unsigned holder =
                (ImageWord<unsigned>(source + 0x4) & 4u) != 0u ? source
                                                                : 0u;
            const unsigned payload =
                ImageWord<unsigned>(::nfs::Opaque(holder) + 0xc);
            ImageWord<unsigned>(record - 4u) =
                ImageWord<unsigned>(source);
            unsigned held = (ImageWord<unsigned>(record) & 0xfffffff8u) |
                            (ImageWord<unsigned>(source + 0x4) & 1u);
            ImageWord<unsigned>(record) = held;
            held ^= (ImageWord<unsigned>(source + 0x4) ^ held) & 0xf8u;
            ImageWord<unsigned>(record) = held;
            const unsigned flags = ImageWord<unsigned>(source + 0x4);
            held = flags ^ ((flags ^ held) & 0xffu);
            ImageWord<unsigned>(record) = held;
            ImageWord<unsigned>(record + 0x4) =
                ImageWord<unsigned>(source + 0x8);
            ImageWord<unsigned>(record + 0x8) =
                (held & 0xffffff00u) != 0u ? payload : 0u;
        }
        source += 0x10u;
        record += 0x10u;
    }
    unsigned next = index + (ImageWord<unsigned>(node + 0x4) >> 5) +
                    ImageWord<unsigned>(node + 0x8);
    unsigned child = ChildRecordsAddress(node);
    unsigned target = out + (index << 4);
    unsigned i = index;
    while (child < ChildRecordsAddress(node) +
                       ((ImageWord<unsigned>(node + 0x4) >> 5) << 4)) {
        next = FlattenTree(reinterpret_cast<void*>(child), target, next - i, extra) + i;
        ++i;
        child += 0x10u;
        target += 0x10u;
    }
    return next;
}

unsigned PackedGroupImage::Measure(attrib::UGroup* source) {
    unsigned payloadBytes = 0x1e0u;
    const unsigned records = MeasureTree(source, &payloadBytes);
    return HeaderStorage(records) + payloadBytes;
}

unsigned PackedGroupImage::PackIncoming(
    attrib::UGroup* source, volatile PackedGroupLayoutArguments* arguments) {
    const auto* const planes = reinterpret_cast<const volatile PackedGroupPlanePolicy*>(arguments->planes);
    const std::uintptr_t object = reinterpret_cast<std::uintptr_t>(arguments->object);
    const unsigned records = FlattenTree(
        source, object, 1u, reinterpret_cast<unsigned>(planes));
    // Header output is fetched after flattening, not captured on entry.
    const std::uintptr_t header = reinterpret_cast<std::uintptr_t>(arguments->headerBytes);
    const unsigned headerBytes = HeaderStorage(records);
    Write(header, headerBytes);
    std::uintptr_t cursor = object + headerBytes;
    for (unsigned index = 0; index != 32u; ++index) {
        const unsigned high = (planes->high >> index) & 1u;
        const unsigned low = (planes->low >> index) & 1u;
        const unsigned choice = PlaneStorageChoice(low + high * 2u);
        const unsigned char flag = (planes->flags & (1u << index)) != 0u ? 1u : 0u;
        // Preserve the upper three bytes currently in the true incoming cell.
        *reinterpret_cast<volatile unsigned char*>(&arguments->planes) = flag;
        const unsigned packed = reinterpret_cast<unsigned>(arguments->planes);
        const unsigned bytes = PackTreePlane(
            reinterpret_cast<void*>(object), cursor, cursor, index, choice, packed);
        // A callback can change the incoming output pointer before this read.
        const std::uintptr_t blockBytes = reinterpret_cast<std::uintptr_t>(arguments->blockBytes);
        const unsigned aligned = (bytes + 255u) & 0xffffff00u;
        cursor += aligned;
        Write(blockBytes + index * 4u, aligned);
    }
    return static_cast<unsigned>(cursor - object);
}

unsigned PackedGroupImage::Pack(attrib::UGroup* source, void* object,
                                unsigned* headerBytes, unsigned* blockBytes,
                                PackedGroupPlanePolicy* planes) {
    volatile PackedGroupLayoutArguments outgoing{object, headerBytes, blockBytes, planes};
    return PackIncoming(source, &outgoing);
}
}  // namespace nfs::containers

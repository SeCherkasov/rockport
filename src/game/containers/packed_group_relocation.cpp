#include "game/containers/packed_group_relocation.h"
#include "game/attrib/legacy/locateinpages.h"
#include <cstdint>

namespace nfs::containers {
namespace {
typedef unsigned Word __attribute__((may_alias));
volatile Word& Cell(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<std::uintptr_t>(base) + offset);
}
unsigned Address(const volatile void* pointer) {
    return reinterpret_cast<std::uintptr_t>(pointer);
}
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }

// Four private outgoing words, also read by LocateInPages as its page map.
struct __attribute__((may_alias)) RelocationPages {
    unsigned count;
    unsigned sizes;
    unsigned pages;
    unsigned flat;
};
static_assert(sizeof(RelocationPages) == 16);

unsigned End(void* node, bool includeLeaves) {
    const unsigned flags = Cell(node, 4);
    unsigned body = Cell(node, 12);
    if ((flags & 2u) != 0u) body = Address(node) + (body << 4);
    unsigned count = flags >> 5;
    if (includeLeaves) count += Cell(node, 8);
    return body + (count << 4);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL PackedGroupRelocation::RelocateNode(void* node, void* pages) {
    const unsigned held = Cell(node, 12);
    void* const moved = attrib::LocateInPages(pages, Address(node), held << 4, held);
    const unsigned flags = Cell(node, 4) & ~2u;
    Cell(node, 12) = Address(moved);
    Cell(node, 4) = flags;

    unsigned cursor = Address(moved);
    while (cursor != End(node, false)) {
        RelocateNode(Pointer(cursor), pages);
        cursor += 16u;
    }
    cursor = End(node, false);
    for (;;) {
        const unsigned end = End(node, true);
        if (cursor == end) return Pointer(end);
        void* const leaf = Pointer(cursor);
        const unsigned body = Cell(leaf, 12);
        void* const relocated = attrib::LocateInPages(pages, Address(leaf), body, body);
        const unsigned leafFlags = Cell(leaf, 4) & ~2u;
        Cell(leaf, 12) = Address(relocated);
        Cell(leaf, 4) = leafFlags;
        cursor += 16u;
    }
}

__attribute__((noipa, force_align_arg_pointer))
void* PackedGroupRelocation::ApplyIncoming(const volatile PackedGroupRelocationArguments* arguments) {
    const unsigned mode = arguments->mode;
    void** const target = arguments->target;
    void* const pages = arguments->pages;
    volatile RelocationPages outgoing;
    outgoing.count = mode;
    void* const held = Pointer(Cell(target, 0));
    outgoing.pages = Address(target);
    const unsigned flat = arguments->flat;
    outgoing.sizes = Address(pages);
    outgoing.flat = flat;
    RelocateNode(held, const_cast<RelocationPages*>(&outgoing));
    return held;
}

__attribute__((noipa, force_align_arg_pointer))
void* PackedGroupRelocation::ResolveIncoming(volatile PackedGroupResolveArguments* arguments) {
    const unsigned char flag = *reinterpret_cast<volatile unsigned char*>(&arguments->flag);
    if (flag == 0) return arguments->group;
    void* const held = arguments->group;
    volatile RelocationPages outgoing;
    outgoing.pages = Address(&arguments->group);
    outgoing.sizes = Address(&arguments->flag);
    const unsigned flat = arguments->flat;
    arguments->flag = 0x40000000u;
    outgoing.count = 1u;
    outgoing.flat = flat;
    RelocateNode(held, const_cast<RelocationPages*>(&outgoing));
    return held;
}

void* PackedGroupRelocation::Apply(unsigned mode, void* pages, void** target, unsigned flat) {
    const volatile PackedGroupRelocationArguments outgoing{mode, pages, target, flat};
    return ApplyIncoming(&outgoing);
}
void* PackedGroupRelocation::Resolve(void* group, unsigned flag, unsigned flat) {
    volatile PackedGroupResolveArguments outgoing{group, flag, flat};
    return ResolveIncoming(&outgoing);
}
}  // namespace nfs::containers

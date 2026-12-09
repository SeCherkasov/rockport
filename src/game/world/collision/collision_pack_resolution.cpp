#include "game/world/collision/wcollisionpack.h"

#include "core/hook.h"
#include "game/attrib/collections/ugroup.h"
#include "game/world/collision/wcollisionarticle.h"

namespace nfs::world {
namespace {

using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using GroupBase = void* NFS_THISCALL(void*);

volatile Word& Cell(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        static_cast<unsigned char*>(owner) + offset);
}

struct __attribute__((may_alias)) ResolutionArguments {
    volatile unsigned chunkOrOffset;
    volatile unsigned relocation;
};
static_assert(sizeof(ResolutionArguments) == 8);
static_assert(offsetof(ResolutionArguments, relocation) == 4);

}  // namespace

struct WCollisionPack::SectionResolution {
    WCollisionPack* const pack;
    void* const chunk;
    ResolutionArguments& original;

    void* Locate(unsigned code) const {
        return static_cast<attrib::UGroup*>(chunk)->LocateSecond(code);
    }

    unsigned EndAddress() const {
        const unsigned base = reinterpret_cast<unsigned>(
            CodeAt<GroupBase>(0x005c8140u)(chunk));
        const unsigned firstCount = Cell(chunk, 4) >> 5;
        const unsigned secondCount = Cell(chunk, 8);
        return base + ((firstCount + secondCount) << 4);
    }

    static unsigned ReachedAddress(void* section) {
        const unsigned flags = *reinterpret_cast<volatile unsigned char*>(
            static_cast<unsigned char*>(section) + 4);
        unsigned address = Cell(section, 12);
        if ((flags & 2u) != 0) address += reinterpret_cast<unsigned>(section);
        return address;
    }

    void PublishSection(void* section, unsigned dataOffset,
                        unsigned countOffset) const {
        if (reinterpret_cast<unsigned>(section) == EndAddress()) {
            Cell(pack, dataOffset) = 0;
            Cell(pack, countOffset) = 0;
        } else {
            Cell(pack, dataOffset) = ReachedAddress(section);
            // The data publication can alias this count. Sample it afterward.
            Cell(pack, countOffset) = Cell(section, 8);
        }
    }

    void PublishViews() const {
        void* const instances = Locate(0x63690000u);
        void* const objects = Locate(0x636f0000u);
        PublishSection(instances, 8, 4);
        PublishSection(objects, 16, 12);
    }

    void ResolveArticle(void* entry) const {
        const unsigned tag = *reinterpret_cast<volatile Half*>(
            static_cast<unsigned char*>(entry) + 0x1a);
        // Native compares a zero-extended halfword against FFFFFFFF. Its
        // fallback cannot be selected; retain the ordinary packed ca code.
        const unsigned code = tag | 0x63610000u;
        void* const section = Locate(code);
        unsigned article = 0;
        if (reinterpret_cast<unsigned>(section) != EndAddress()) {
            article = ReachedAddress(section);
        }
        bool present = article != 0;
        asm volatile("" : "+q"(present) : : "memory");
        Cell(entry, 0x1c) = article;
        if (present) {
            WCollisionArticle::ResolveSurfaces(reinterpret_cast<void*>(article));
        }
    }

    static void RelocateArticle(void* entry, unsigned relocation) {
        const unsigned article = Cell(entry, 0x1c);
        if (article != 0) Cell(entry, 0x1c) = article + relocation;
    }

    void ResolveEntries() const {
        if (Cell(pack, 4) == 0) return;
        // Native reuses genuine incoming S+4 after retaining the chunk.
        original.chunkOrOffset = 0;
        unsigned taken = 0;
        for (;;) {
            const unsigned offset = original.chunkOrOffset;
            const unsigned first = Cell(pack, 8);
            void* const entry = reinterpret_cast<void*>(first + offset);
            const unsigned relocation = original.relocation;
            if (relocation != 0) RelocateArticle(entry, relocation);
            else ResolveArticle(entry);

            // A callback may change both the original offset and the pack.
            const unsigned previousOffset = original.chunkOrOffset;
            const unsigned count = Cell(pack, 4);
            ++taken;
            bool more = taken < count;
            asm volatile("" : "+q"(more) : : "memory");
            original.chunkOrOffset = previousOffset + 0x40u;
            if (!more) break;
        }
    }
};

__attribute__((noipa, force_align_arg_pointer))
void WCollisionPack::ResolveBorrowed(void* owner, void* arguments) {
    asm volatile("" : "+r"(owner) : : "memory");
    auto& original = *static_cast<ResolutionArguments*>(arguments);
    void* const chunk = reinterpret_cast<void*>(original.chunkOrOffset);
    SectionResolution resolution{static_cast<WCollisionPack*>(owner), chunk,
                                 original};
    resolution.PublishViews();
    resolution.ResolveEntries();
}

__attribute__((naked)) void NFS_THISCALL
WCollisionPack::ResolveSections(void*, void*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&ResolveBorrowed) : "memory");
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007639b0, nfs::world::WCollisionPack::ResolveSections);
NFS_DIAGNOSTIC_CODE(0x007639b0, nfs::world::WCollisionPack::ResolveSections);

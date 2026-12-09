#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/map/map_icon_categories.h"
#include "game/text/percent_text.h"
#include "game/frontend/legacy/minimap.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/string/search_operations.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::sweep22 { void* NFS_THISCALL ExpandRecord_58bbd0(void*, unsigned); }
namespace nfs::frontend {
void ElementCentre_524ee0(void*, float*, float*);
void MarkSubtree(void*);
void NFS_THISCALL DrainPooledList_59c930(void*);
void NFS_THISCALL DrainNodes_594310(void*);
void NFS_THISCALL ReadTwoPairs_5b3670(void*, unsigned, unsigned*, unsigned*);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }
void* Offset(void* self, unsigned offset) { return static_cast<unsigned char*>(self) + offset; }
void AppendArt(void* head, void* value) {
    void* const node = memory::PooledListNodes::Allocate();
    if (node != nullptr) At<Pointer>(node, 8) = value;
    void* const last = At<Pointer>(head, 4);
    At<Pointer>(last, 0) = node;
    At<Pointer>(head, 4) = node;
    // Deliberately unchecked: a null allocation reaches these native stores.
    At<Pointer>(node, 4) = last;
    At<Pointer>(node, 0) = head;
}
}

struct Minimap::Construction {
    Minimap* self;
    volatile unsigned* actualScreen;
    volatile unsigned reused; // Native frame word: corner/table cursor, then Y output.
    volatile int stage;
};

void Minimap::InitializeArtPrefix(Construction& work) {
    const unsigned screen = *work.actualScreen;
    void* const head = Offset(this, 8);
    At<Pointer>(head, 0) = head;
    At<Pointer>(head, 4) = head;
    At<Word>(this, 0x10) = screen;
    At<Word>(this, 0x18) = 0x40010000u;
    At<Word>(this, 0x1c) = 0;
    At<Word>(this, 0x20) = 0;
    At<Word>(this, 0x24) = 0;
    At<unsigned char>(this, 0x28) = 0;
    void* const second = Offset(this, 0x30);
    At<Word>(this, 0) = NFS_AT(rdata_008A2034, 0xc);
    work.stage = 0;
    At<Pointer>(second, 0) = second;
    At<Pointer>(second, 4) = second;
    for (unsigned entry = 0x4c; entry != 0x8c; entry += 8) {
        At<Word>(this, entry + 4) = 0;
        At<Word>(this, entry) = 0;
    }
    At<Word>(this, 0xa4) = 0;
    At<Word>(this, 0xa0) = 0;
    At<Word>(this, 0x9c) = 0;
    work.reused = reinterpret_cast<unsigned>(Offset(this, 0x4c));
    At<Word>(this, 0xa8) = 0;
    At<Word>(this, 0xac) = 0;
    At<Word>(this, 0xc0) = 0xffffffffu;
    *reinterpret_cast<volatile Word*>(&MinimapArrowOffsetX()) = 0;
    work.stage = 1;
    At<Word>(this, 0xb0) = 0;
    At<Word>(this, 0xb4) = 0;
    At<Word>(this, 0xb8) = 0;
    At<Word>(this, 0xbc) = 0;
}

void Minimap::BindInitialTiles(Construction& work) {
    *work.actualScreen = reinterpret_cast<unsigned>(Offset(this, 0x3c));
    for (unsigned tile = 1; tile != 5; ++tile) {
        const unsigned hash = str::HashFormatted(Text(NFS_AT(rdata_008A2034)), tile);
        void* const found = SelectByName(static_cast<const char*>(At<Pointer>(this, 0x10)), Key(hash));
        if (found != nullptr) AppendArt(Offset(this, 8), found);
        At<Pointer>(reinterpret_cast<void*>(*work.actualScreen), 0) = found;
        if (found != nullptr) {
            auto* const corners = reinterpret_cast<unsigned*>(work.reused);
            ReadTwoPairs_5b3670(found, 0, corners, corners + 2);
        }
        const unsigned nextTile = *work.actualScreen + 4u;
        const unsigned nextCorners = work.reused + 0x10u;
        *work.actualScreen = nextTile;
        work.reused = nextCorners;
    }
}

void* Minimap::ResolveInitialArt(unsigned name, bool typed) {
    const unsigned hash = str::HashFormatted(Text(name));
    const char* const screen = static_cast<const char*>(At<Pointer>(this, 0x10));
    void* const found = typed ? SelectNodeOfKind1_5251a0(screen, Key(hash))
                             : SelectByName(screen, Key(hash));
    if (found != nullptr) AppendArt(Offset(this, 8), found);
    return found;
}

void Minimap::BindFixedArt() {
    At<Pointer>(this, 0x38) = ResolveInitialArt(NFS_AT(rdata_0089B148), false);
    At<Pointer>(this, 0x8c) = ResolveInitialArt(NFS_AT(rdata_008A201C), true);
    At<Pointer>(this, 0x90) = ResolveInitialArt(NFS_AT(rdata_008A2008), true);
    At<Pointer>(this, 0x94) = ResolveInitialArt(NFS_AT(rdata_008A1FF4), true);
    ResolveInitialArt(NFS_AT(rdata_008A1FE0), false);
    ResolveInitialArt(NFS_AT(rdata_008A1FD0), false);
    for (unsigned i = 0; i != 0x88; ++i) At<Word>(this, 0x118 + i * 4) = 0;
    const unsigned group = str::HashFormatted(Text(NFS_AT(rdata_008A1FB8)));
    At<Pointer>(this, 0xc8) = sweep22::ExpandRecord_58bbd0(this, group);
    At<Pointer>(this, 0xcc) = ResolveInitialArt(NFS_AT(rdata_008A1F9C), true);
}

void Minimap::BindPlayerArt(Construction& work) {
    const auto* const categories = MapIconCategories::Rows();
    *work.actualScreen = 0;
    unsigned racerSlot = reinterpret_cast<unsigned>(Offset(this, 0xf0));
    do {
        unsigned player = *work.actualScreen;
        unsigned hash = str::HashFormatted(Text(NFS_AT(rdata_0089D924)), player);
        void* found = SelectNodeOfKind1_5251a0(static_cast<const char*>(At<Pointer>(this, 0x10)), Key(hash));
        if (found != nullptr) AppendArt(Offset(this, 8), found);
        player = *work.actualScreen;
        At<Pointer>(reinterpret_cast<void*>(racerSlot - 0x20u), 0) = found;
        hash = str::HashFormatted(Text(NFS_AT(rdata_008A1F88)), player);
        found = SelectNodeOfKind1_5251a0(static_cast<const char*>(At<Pointer>(this, 0x10)), Key(hash));
        if (found != nullptr) AppendArt(Offset(this, 8), found);
        At<Pointer>(reinterpret_cast<void*>(racerSlot), 0) = found;
        work.reused = racerSlot + 0x28u;
        for (unsigned kind = 0; kind != MapIconCategories::Count; ++kind) {
            const auto& category = categories[kind];
            if (category.visibilityMask != 0) {
                const unsigned heldPlayer = *work.actualScreen;
                bool applicable = true;
                if (heldPlayer != 0) {
                    const char* const name = category.itemFormat;
                    applicable =
                        str::FindSubstring(name, ::nfs::text::PercentSuffix()) != nullptr;
                }
                if (!applicable) {
                    At<Pointer>(reinterpret_cast<void*>(work.reused), 0) = nullptr;
                } else {
                    const char* const name = category.itemFormat;
                    hash = str::HashFormatted(name, heldPlayer);
                    found = SelectNodeOfKind1_5251a0(static_cast<const char*>(At<Pointer>(this, 0x10)), Key(hash));
                    if (found != nullptr) AppendArt(Offset(this, 8), found);
                    At<Pointer>(reinterpret_cast<void*>(work.reused), 0) = found;
                    if (found != nullptr) MarkSubtree(found);
                }
            }
            work.reused += 0x20u;
        }
        const unsigned nextPlayer = *work.actualScreen + 1u;
        racerSlot += 4;
        *work.actualScreen = nextPlayer;
        if (nextPlayer >= 8u) break;
    } while (true);
}

void Minimap::BindFinalArtAndOrigin(Construction& work) {
    void* const checkpoint = ResolveInitialArt(NFS_AT(rdata_008A0174), true);
    // Read the package before +110 publication; these fields may alias.
    const char* const screen = static_cast<const char*>(At<Pointer>(this, 0x10));
    At<Pointer>(this, 0x110) = checkpoint;
    void* const found = SelectNodeOfKind1_5251a0(screen, Key(0xe8741681u));
    if (found != nullptr) AppendArt(Offset(this, 8), found);
    void* const map = At<Pointer>(this, 0x38);
    At<Pointer>(this, 0x114) = found;
    if (map == nullptr) return;
    void* const placement = Offset(At<Pointer>(map, 0x2c), 0x1c);
    At<Word>(this, 0x9c) = At<Word>(placement, 0);
    At<Word>(this, 0xa0) = At<Word>(placement, 4);
    At<Word>(this, 0xa4) = At<Word>(placement, 8);
    auto* const x = reinterpret_cast<float*>(const_cast<unsigned*>(work.actualScreen));
    auto* const y = reinterpret_cast<float*>(const_cast<unsigned*>(&work.reused));
    ElementCentre_524ee0(At<Pointer>(this, 0x38), x, y);
    At<Word>(this, 0xb8) = *work.actualScreen;
    ElementCentre_524ee0(At<Pointer>(this, 0x38), y, x);
    At<Word>(this, 0xbc) = *work.actualScreen;
}

void Minimap::ReleaseArtStage(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    if (stage == 1) {
        DrainNodes_594310(Offset(work.self, 0x30));
    } else {
        DrainPooledList_59c930(work.self);
    }
}

void Minimap::UnwindArt(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    // Native states 1 -> 0 -> -1 retain the base credit if member cleanup throws.
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseArtStage, UnwindArt, payload);
    }
}

void Minimap::ConstructArt(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    work.self->InitializeArtPrefix(work);
    work.self->BindInitialTiles(work);
    work.self->BindFixedArt();
    work.self->BindPlayerArt(work);
    work.self->BindFinalArtAndOrigin(work);
    work.stage = -1;
}

Minimap* __attribute__((noipa, force_align_arg_pointer))
Minimap::InitializeArt(volatile unsigned& screen) {
    Construction work{this, &screen, 0, -1};
    platform::RunWithRuntimeCleanup(ConstructArt, UnwindArt, &work);
    return this;
}

Minimap* Minimap::InitializeArtAt(void* storage, const char* screen) {
    volatile unsigned outgoingScreen = reinterpret_cast<unsigned>(screen);
    return static_cast<Minimap*>(storage)->InitializeArt(outgoingScreen);
}

namespace minimap_construction_entries {
Minimap* __attribute__((noipa, force_align_arg_pointer)) Body(Minimap* self, volatile unsigned* screen) {
    return self->InitializeArt(*screen);
}
Minimap* NFS_THISCALL __attribute__((naked,noipa)) Construct(Minimap*, const char*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $8" : : "i"(&Body) : "memory");
}
}
}
NFS_BIND_CODE(0x0059D500, nfs::frontend::minimap_construction_entries::Construct);
NFS_DIAGNOSTIC_CODE(0x0059D500, nfs::frontend::minimap_construction_entries::Construct);

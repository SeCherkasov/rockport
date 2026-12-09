#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/scenery/visible_section_boundaries.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "game/world/scenery/visible_section_directory.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math {
int PointInsideGrownRange(const float*, const float*, const float*, float);
bool NFS_REGPARM3 PointInsideRing(const void*, int, int, const void*);
}
namespace nfs::world {
template<unsigned CountAt, unsigned ArrayAt, bool WideKey>
int NFS_THISCALL RemoveWord(void*, int);
extern template int NFS_THISCALL RemoveWord<0x10u, 0x12u, true>(void*, int);
void NFS_THISCALL SortWords_724af0(void*);

struct __attribute__((may_alias)) VisibleSectionBoundary {
    unsigned char unk_00[8];
    unsigned short key;
    signed char pointCount;
    unsigned char unk_0b;
    float lower[2];
    float upper[2];
    unsigned char unk_1c[8];
};
struct __attribute__((may_alias)) VisibleSectionSource {
    unsigned char unk_00[0x18];
    short groupCount;
    unsigned char unk_1a[0x20];
    short extraCount;
};
struct __attribute__((may_alias)) VisibleSectionChangeList {
    unsigned char unk_00[0x30];
    unsigned changeCount;
};
struct __attribute__((packed, may_alias)) VisibleSectionChange {
    unsigned char adding;
    unsigned char unk_01;
    short regionKey;
    short word;
};
struct __attribute__((may_alias)) VisibleSectionCollectionArguments {
    VisibleSectionSource* source;
    unsigned outputScratch;
    int capacity;
};
struct __attribute__((may_alias)) VisibleSectionApplyArguments {
    VisibleSectionChangeList* source;
    VisibleSectionChangeList* record;
};
static_assert(offsetof(VisibleSectionDirectory, firstRegion) == 0x10);
static_assert(offsetof(VisibleSectionDirectory, activeOverlay) == 0x58);
static_assert(offsetof(VisibleSectionDirectory, undoChanges) == 0x5c);
static_assert(sizeof(VisibleSectionDirectory) == 0x60);
static_assert(offsetof(VisibleSectionRegion, wordCount) == 0x10);
static_assert(offsetof(VisibleSectionBoundary, lower) == 0x0c);
static_assert(offsetof(VisibleSectionBoundary, upper) == 0x14);
static_assert(sizeof(VisibleSectionBoundary) == 0x24);
static_assert(offsetof(VisibleSectionSource, extraCount) == 0x3a);
static_assert(sizeof(VisibleSectionChangeList) == 0x34);
static_assert(sizeof(VisibleSectionChange) == 6);
static_assert(sizeof(VisibleSectionCollectionArguments) == 12);
static_assert(sizeof(VisibleSectionApplyArguments) == 8);

namespace {
template<class T> volatile T& WordAt(const void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
VisibleSectionRegion* Head(VisibleSectionDirectory* self) {
    return reinterpret_cast<VisibleSectionRegion*>(&self->firstRegion);
}
volatile VisibleSectionRegion& Region(VisibleSectionRegion* region) { return *region; }
void AppendUnique(short* output, int& count, volatile int& capacity, short value) {
    for (int i = 0; i < count; ++i)
        if (WordAt<short>(output, static_cast<unsigned>(i) * 2u) == value) return;
    if (count < capacity) {
        WordAt<short>(output, static_cast<unsigned>(count) * 2u) = value;
        ++count;
    }
}
bool HasWord(VisibleSectionRegion* region, int count, short key) {
    for (int i = 0; i < count; ++i)
        if (WordAt<short>(region, 0x12u + static_cast<unsigned>(i) * 2u) == key) return true;
    return false;
}
void RecordInverse(VisibleSectionChangeList* record, VisibleSectionChange* change) {
    const unsigned count = WordAt<unsigned>(record, 0x30);
    WordAt<unsigned>(record, 0x30) = count + 1u;
    auto* slot = reinterpret_cast<VisibleSectionChange*>(reinterpret_cast<unsigned>(record) +
        0x34u + count * 6u);
    WordAt<unsigned>(slot, 0) = WordAt<unsigned>(change, 0);
    WordAt<unsigned short>(slot, 4) = WordAt<unsigned short>(change, 4);
    WordAt<unsigned char>(slot, 0) = WordAt<unsigned char>(change, 0) == 0 ? 1 : 0;
}
bool IsNear(volatile unsigned& actualDistanceBits) {
    unsigned short status;
    __asm__ volatile("flds %[distance]\n\tfcomps %[limit]\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tsetnp %%al"
        : "=a"(status) : [distance] "m"(actualDistanceBits),
          [limit] "m"(Global<float>(NFS_AT_INT(earlySharedFloat0p1)))
        : "cc", "st", "memory");
    return (status & 0xffu) != 0;
}
[[gnu::noipa]] int CollectIncoming(VisibleSectionDirectory* self,
    volatile VisibleSectionCollectionArguments* incoming) { return self->CollectSections(*incoming); }
[[gnu::noipa]] void ApplyIncoming(VisibleSectionDirectory* self,
    volatile VisibleSectionApplyArguments* incoming) { self->ApplyChanges(*incoming); }
[[gnu::noipa]] void* FindIncoming(VisibleSectionDirectory* self,
    volatile unsigned* incoming) { return self->FindRegion(*incoming); }
}  // namespace

int VisibleSectionDirectory::CollectSections(volatile VisibleSectionCollectionArguments& incoming) {
    auto* source = incoming.source;
    if (source == nullptr) return 0;
    int groupCount = WordAt<short>(source, 0x18);
    auto* const output = reinterpret_cast<short*>(incoming.outputScratch);
    int count = 0;
    if (groupCount > 0) {
        auto* const head = Head(this);
        incoming.outputScratch = reinterpret_cast<unsigned>(source) + 0x1au;
        int groupIndex = 0;
        do {
            auto* region = Region(head).next;
            if (region != head) {
                const short key = Global<short>(incoming.outputScratch);
                while (Region(region).key != key) {
                    region = Region(region).next;
                    if (region == head) break;
                }
                if (region != head && Region(region).wordCount > 0) {
                    unsigned wordAddress = reinterpret_cast<unsigned>(region) + 0x12u;
                    int i = 0;
                    do {
                        AppendUnique(output, count, incoming.capacity, Global<short>(wordAddress));
                        ++i;
                        wordAddress += 2u;
                    } while (i < Region(region).wordCount);
                    // Native restores the source from its original formal after this inner loop.
                    source = incoming.source;
                }
            }
            incoming.outputScratch = incoming.outputScratch + 2u;
            groupCount = WordAt<short>(source, 0x18);
        } while (++groupIndex < groupCount);
    }
    const int extraCount = WordAt<short>(source, 0x3a);
    incoming.outputScratch = 0;
    if (extraCount > 0) {
        unsigned extraAddress = reinterpret_cast<unsigned>(source) + 0x3cu;
        int available = extraCount;
        do {
            const int value = Global<short>(extraAddress);
            AppendUnique(output, count, incoming.capacity, static_cast<short>(value));
            const int letter = value / 100;
            const int remainder = value % 100;
            const signed char code = static_cast<signed char>(static_cast<unsigned char>(letter + 0x40));
            if (code >= 0x41 && code <= 0x54 && remainder >= 1) {
                const int bound = Global<int>(NFS_AT_INT(data_00903164));
                if (remainder < bound) {
                    const unsigned raised = static_cast<unsigned>(value) + static_cast<unsigned>(bound);
                    AppendUnique(output, count, incoming.capacity, static_cast<short>(raised));
                }
            }
            source = incoming.source;
            const unsigned index = incoming.outputScratch;
            available = WordAt<short>(source, 0x3a);
            const unsigned nextIndex = index + 1u;
            incoming.outputScratch = nextIndex;
            extraAddress += 2u;
            if (__builtin_bit_cast(int, nextIndex) >= available) break;
        } while (true);
    }
    return count;
}
void VisibleSectionDirectory::ApplyChanges(volatile VisibleSectionApplyArguments& incoming) {
    auto* const source = incoming.source;
    if (__builtin_bit_cast(int, WordAt<unsigned>(source, 0x30)) <= 0) return;
    auto* record = incoming.record;
    auto* const head = Head(this);
    __asm__ volatile("" : "+r"(record) : : "memory");
    auto* change = reinterpret_cast<VisibleSectionChange*>(reinterpret_cast<unsigned>(source) + 0x34u);
    unsigned index = 0;
    do {
        auto* region = Region(head).next;
        if (region != head) {
            const short key = WordAt<short>(change, 2);
            while (Region(region).key != key) {
                region = Region(region).next;
                if (region == head) break;
            }
            if (region != head) {
                const unsigned char adding = WordAt<unsigned char>(change, 0);
                const int heldCount = Region(region).wordCount;
                bool modify;
                if (adding != 0) {
                    modify = heldCount <= 0 || !HasWord(region, heldCount, WordAt<short>(change, 4));
                } else {
                    modify = heldCount > 0 && HasWord(region, heldCount, WordAt<short>(change, 4));
                }
                if (modify) {
                    __asm__ volatile("" : "+r"(region) : : "memory");
                    const int word = WordAt<short>(change, 4);
                    if (adding != 0) VisibleSectionRegion::AddWord(region, word);
                    else RemoveWord<0x10u, 0x12u, true>(region, word);
                    SortWords_724af0(region);
                    if (record != nullptr) RecordInverse(record, change);
                }
            }
        }
        auto* const currentSource = incoming.source;
        const int currentCount = __builtin_bit_cast(int, WordAt<unsigned>(currentSource, 0x30));
        ++index;
        change = reinterpret_cast<VisibleSectionChange*>(reinterpret_cast<unsigned>(change) + 6u);
        if (__builtin_bit_cast(int, index) >= currentCount) break;
    } while (true);
}
VisibleSectionRegion* VisibleSectionDirectory::FindRegion(volatile unsigned& actualPointBits) {
    auto* point = reinterpret_cast<const float*>(actualPointBits);
    auto* head = Head(this);
    auto* owner = this;
    __asm__ volatile("" : "+r"(point), "+r"(head), "+r"(owner) : : "memory");
    for (auto* region = Region(head).next; region != head; region = Region(region).next) {
        auto* boundary = Region(region).boundary;
        __asm__ volatile("" : "+r"(region), "+r"(boundary) : : "memory");
        if (math::PointInsideGrownRange(boundary->lower, boundary->upper, point, 0.0f) == 0) continue;
        const int points = WordAt<signed char>(boundary, 0x0a);
        const void* ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(boundary) + 0x24u);
        if (!math::PointInsideRing(point, 0, points, ring)) continue;
        auto* next = Region(region).next;
        auto* previous = Region(region).previous;
        Region(previous).next = next;
        Region(next).previous = previous;
        auto* const first = Region(head).next;
        Region(head).next = region;
        Region(first).previous = region;
        Region(region).next = first;
        Region(region).previous = head;
        return region;
    }
    void* const nearest = FindNearestVisibleSectionBoundary(
        reinterpret_cast<SceneryBoundaryLinks*>(owner), point,
        reinterpret_cast<float*>(const_cast<unsigned*>(&actualPointBits)));
    if (!IsNear(actualPointBits)) return nullptr;
    auto* region = Region(head).next;
    if (region == head) return nullptr;
    const unsigned short key = WordAt<unsigned short>(nearest, 8);
    while (static_cast<unsigned short>(Region(region).key) != key) {
        region = Region(region).next;
        if (region == head) return nullptr;
    }
    return region;
}
void VisibleSectionDirectory::DeactivateOverlay() {
    auto* owner = this;
    __asm__ volatile("" : "+r"(owner) : : "memory");
    auto& state = static_cast<volatile VisibleSectionDirectory&>(*owner);
    if (state.activeOverlay == nullptr) return;
    auto& count = ::nfs::SceneVisibilityOverrideCount();
    count = count - 1u;
    ApplyVisibleSectionChanges(owner, state.undoChanges, nullptr);
    auto* const block = state.undoChanges;
    if (block != nullptr) memory::runtime::Release(block);
    state.activeOverlay = nullptr;
}

#define VISIBLE_BORROWED_FRONT(helper, bytes) \
    __asm__ volatile( \
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t" \
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t" \
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t" \
        "call %P[target]\n\taddl $8, %%esp\n\tpopl %%ebp\n\t" \
        ".cfi_def_cfa %%esp, 4\n\t.cfi_restore %%ebp\n\tret $" #bytes \
        : : [target] "i"(&helper) : "memory")
[[gnu::naked, gnu::noipa]] int NFS_THISCALL CollectVisibleSections(void*, void*, short*, int) {
    VISIBLE_BORROWED_FRONT(CollectIncoming, 12);
}
[[gnu::naked, gnu::noipa]] void NFS_THISCALL ApplyVisibleSectionChanges(void*, void*, void*) {
    VISIBLE_BORROWED_FRONT(ApplyIncoming, 8);
}
[[gnu::naked, gnu::noipa]] void* NFS_THISCALL FindVisibleSectionRegion(void*, const float*) {
    VISIBLE_BORROWED_FRONT(FindIncoming, 4);
}
#undef VISIBLE_BORROWED_FRONT
void NFS_THISCALL DeactivateVisibleSectionOverlay(void* self) {
    static_cast<VisibleSectionDirectory*>(self)->DeactivateOverlay();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0072c750, nfs::world::CollectVisibleSections);
NFS_DIAGNOSTIC_CODE(0x0072c750, nfs::world::CollectVisibleSections);
NFS_BIND_CODE(0x0072c8e0, nfs::world::ApplyVisibleSectionChanges);
NFS_DIAGNOSTIC_CODE(0x0072c8e0, nfs::world::ApplyVisibleSectionChanges);
NFS_BIND_CODE(0x0072ca00, nfs::world::FindVisibleSectionRegion);
NFS_DIAGNOSTIC_CODE(0x0072ca00, nfs::world::FindVisibleSectionRegion);
NFS_BIND_CODE(0x0072dff0, nfs::world::DeactivateVisibleSectionOverlay);
NFS_DIAGNOSTIC_CODE(0x0072dff0, nfs::world::DeactivateVisibleSectionOverlay);

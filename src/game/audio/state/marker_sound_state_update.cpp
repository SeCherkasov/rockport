#include "game/audio/legacy/cstatemgr_base.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/streaming/streamed_member_registry.h"
#include "game/audio/state/marker_sound_state_detail.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
}
namespace nfs::audio {

// Native Update reuses this storage across every source and every callback.
// Words3 and7 of the event have no native initializer; do not clear the packet.
struct MarkerEvent {
    volatile unsigned kind;
    volatile unsigned source;
    volatile unsigned levelWord;
    unsigned unk_0c;
    volatile unsigned xWord;
    volatile unsigned yWord;
    volatile unsigned zWord;
    unsigned unk_1c;
    volatile unsigned flags;
};

struct MarkerSourceFrame {
    volatile unsigned savedOffset;
    MarkerSoundStateManager* volatile manager;
    unsigned flat[2];
    unsigned placed[3];
    unsigned unk_1c;
    unsigned point[3];
    unsigned unk_2c;
    MarkerEvent event;
};
static_assert(offsetof(MarkerSourceFrame, flat) == 8);
static_assert(offsetof(MarkerSourceFrame, placed) == 0x10);
static_assert(offsetof(MarkerSourceFrame, point) == 0x20);
static_assert(offsetof(MarkerSourceFrame, event) == 0x30);
static_assert(sizeof(MarkerEvent) == 0x24);

using namespace marker_detail;
namespace {

bool SourceIsBelowThreshold(unsigned index) {
    unsigned below;
    const volatile float& level = Global<volatile float>(
        NFS_AT_INT(bss_009142C8) + index * 4u);
    asm volatile(
        "flds %[level]\n\t"
        "fcomps %[limit]\n\t"
        "fnstsw %%ax\n\t"
        "test $5,%%ah\n\t"
        "setnp %%al\n\t"
        "movzbl %%al,%%eax"
        : "=&a"(below)
        : [level] "m"(level), [limit] "m"(NFS_OBJ(rdata_00897E08, .field_00))
        : "cc", "st");
    return below != 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* PlaceSourceAndFindRegion(MarkerSourceFrame* frame, unsigned offset) {
    void* section;
    // The four ScaleAdd words remain pending through the Z/Y/X readback and
    // point.Z publication. FindRegion's one word is pending for both X stores.
    // ESI owns the shared scratch; EBP owns all compiler parameter operands.
    asm volatile(
        "mov %[frame],%%esi\n\t"
        "mov %[offset],%%edi\n\t"
        "push $0x3e19999a\n\t"
        "mov %[along],%%eax\n\t"
        "add %%edi,%%eax\n\t"
        "push %%eax\n\t"
        "mov %[base],%%ecx\n\t"
        "add %%edi,%%ecx\n\t"
        "push %%ecx\n\t"
        "lea 0x10(%%esi),%%edx\n\t"
        "push %%edx\n\t"
        "call %P[scaleAdd]\n\t"
        "mov 0x18(%%esi),%%edx\n\t"
        "mov 0x14(%%esi),%%ecx\n\t"
        "mov 0x10(%%esi),%%eax\n\t"
        "mov %%edx,0x28(%%esi)\n\t"
        "add $16,%%esp\n\t"
        "lea 8(%%esi),%%edx\n\t"
        "mov %%ecx,0x24(%%esi)\n\t"
        "mov %%ecx,12(%%esi)\n\t"
        "push %%edx\n\t"
        "mov $" NFS_ASM_AT(nfs_world_visible_section_manager, +0x0, 0x009a3b50) ",%%ecx\n\t"
        "mov %%eax,0x20(%%esi)\n\t"
        "mov %%eax,8(%%esi)\n\t"
        "call %P[findRegion]"
        : "=&a"(section)
        : [frame] "m"(frame), [offset] "m"(offset),
          [base] "i"(NFS_AT_INT(bss_00914560)),
          [along] "i"(NFS_AT_INT(bss_00914520)),
          [scaleAdd] "i"(&::nfs::math::MultiplyAdd3IntoFirst),
          [findRegion] "i"(&::nfs::world::FindVisibleSectionRegion)
        : "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return section;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DispatchMarkerEvent(void* router, MarkerEvent* event) {
    // Each held vptr precedes its outgoing word; each target is read with
    // that word pending. Both native targets own RET4, including full EAX.
    asm volatile(
        "mov %[event],%%esi\n\t"
        "mov %[router],%%ecx\n\t"
        "mov (%%ecx),%%edx\n\t"
        "push %%esi\n\t"
        "call *12(%%edx)\n\t"
        "test %%eax,%%eax\n\t"
        "jz 1f\n\t"
        "mov (%%eax),%%edx\n\t"
        "push %%esi\n\t"
        "mov %%eax,%%ecx\n\t"
        "call *12(%%edx)\n\t"
        "1:"
        : : [router] "m"(router), [event] "m"(event)
        : "eax", "ecx", "edx", "esi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace

void MarkerSoundStateManager::EmitMarkers(MarkerSourceFrame& frame,
                                         void** entries, unsigned index) {
    while (entries != nullptr) {
        void* const entry = Read<void*>(entries, 0);
        if (entry == nullptr) break;
        const unsigned kind = Read<unsigned>(entry, 0xc);
        const void* const model = Read<void*>(entry, 0x10);
        if (kind == 0x10007) {
            auto& event = frame.event;
            event.kind = 2;
            event.source = 0;
            event.levelWord = 0;
            event.xWord = 0;
            event.yWord = 0;
            event.zWord = 0;
            event.flags = 0;
            const unsigned hash = Read<unsigned>(model, 0);
            if (hash == 0xf40a48efu || hash == 0x72f66b23u ||
                hash == 0xb6bd9c95u || hash == 0xf3abe1c2u) {
                event.kind = 2;
            } else if (hash == 0x001d5d4fu) {
                event.kind = 1;
            }
            const unsigned source = Global<volatile unsigned>(
                NFS_AT_INT(bss_009142D0) + index * 4u);
            const unsigned level = Global<volatile unsigned>(
                NFS_AT_INT(bss_009142C8) + index * 4u);
            event.source = source;
            const unsigned x = Read<unsigned>(model, 0x10);
            event.levelWord = level;
            const unsigned y = Read<unsigned>(model, 0x14);
            const unsigned z = Read<unsigned>(model, 0x18);
            event.xWord = x;
            void* const router = Global<void* volatile>(NFS_AT_INT(bss_00911F80));
            event.zWord = z;
            event.yWord = y;
            DispatchMarkerEvent(router, &event);
        }
        entries = reinterpret_cast<void**>(reinterpret_cast<unsigned>(entries) + 4u);
    }
}

void MarkerSoundStateManager::ProcessSource(MarkerSourceFrame& frame,
        unsigned index, unsigned& heldOffset) {
    if (SourceIsBelowThreshold(index)) return;
    void* const section = PlaceSourceAndFindRegion(&frame, heldOffset);
    // The indirection at9A3BA4 is unconditional, even for a null section.
    const void* const indexBase = static_cast<void* volatile&>(
        ::nfs::world::VisibleSectionManager::Shared().field_54);
    const unsigned firstIndex = Read<unsigned>(indexBase, 0);
    if (section == nullptr) return;
    const unsigned sectionIndex = static_cast<unsigned>(
        static_cast<int>(Read<short>(section, 0xc))) + firstIndex;
    auto* const entries = static_cast<void**>(::nfs::world::CollectStreamedSpheres(
        reinterpret_cast<const float*>(frame.point),
        __builtin_bit_cast(int, sectionIndex)));
    EmitMarkers(frame, entries, index);
    // Native ESI held the offset until CollectSpheres replaced it by the list.
    // It then reloads this shared frame cell after all event callbacks.
    heldOffset = frame.savedOffset;
}

void MarkerSoundStateManager::Update(const volatile unsigned& step) {
    MarkerSourceFrame frame;
    frame.manager = this;
    ScanNearbySmackables();
    unsigned index = 0;
    unsigned offset = 0;
    int count = __builtin_bit_cast(int,
        Global<volatile unsigned>(NFS_AT_INT(data_008EF998)));
    MarkerSoundStateManager* heldManager = this;
    if (count > 0) {
        frame.savedOffset = offset;
        do {
            ProcessSource(frame, index, offset);
            count = __builtin_bit_cast(int,
                Global<volatile unsigned>(NFS_AT_INT(data_008EF998)));
            ++index;
            offset += 0x10u;
            const bool again = __builtin_bit_cast(int, index) < count;
            frame.savedOffset = offset;
            if (!again) break;
        } while (true);
        heldManager = frame.manager;
    }
    auto* const fields = static_cast<volatile MarkerSoundStateManager*>(heldManager);
    const unsigned next = fields->countdown - 1u;
    fields->countdown = next;
    if (__builtin_bit_cast(int, next) < 0) fields->countdown = 4;
    // Original4FA4F5 reads the physical incoming word only at this point.
    CSTATEMGR_Base::UpdateParams(
        reinterpret_cast<CSTATEMGR_Base*>(heldManager), step);
}

}  // namespace nfs::audio

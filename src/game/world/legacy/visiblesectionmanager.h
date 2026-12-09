#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/containers/linked_list.h"

namespace nfs::world {

// VisibleSectionManager, as its methods read it. Offsets are from the bodies
// at 0x007299E0, 0x00729A30, 0x00729BF0; `this` is the object itself in
// each. The shared instance uses this complete observed storage layout.
// +0x4, +0x10, +0x58, +0x5C are from 0x00729A80, 0x0072CA00, and
// 0x0072DFF0. The pointer at +0x54 is stored by the 0x00731E70 loader.
struct VisibleSectionManager {
    struct Record {
        containers::RingLinks links;
        unsigned char unk_08[0x14];
    };
    static_assert(sizeof(Record) == 0x1c);

    static VisibleSectionManager& Shared();

    // Native section numbers are unchecked and use 32-bit address arithmetic.
    unsigned SectionSlotAddress(unsigned index = 0) const {
        return reinterpret_cast<unsigned>(unk_60) + index * 4u;
    }
    void InitializeStorage();
    void ReleaseStorage();

    // 731D80: full overlay selection; its sole scene consumer has a void contract.
    void SelectOverlay(const char* name);
    static void NFS_THISCALL SelectOverlayEntry(VisibleSectionManager*, const char*)
        __attribute__((naked, noipa));
    static int LoadEventManagerChunk(void* chunk) __attribute__((force_align_arg_pointer));
    static int UnloadEventManagerChunk(unsigned* chunk) __attribute__((force_align_arg_pointer));
    static int LoadSceneryChunk(void* block) __attribute__((force_align_arg_pointer));
    static int UnloadSceneryChunk(void* block) __attribute__((force_align_arg_pointer));
    static int NFS_THISCALL LoadChunk(VisibleSectionManager*, const void* chunk) __attribute__((force_align_arg_pointer));
    static int NFS_THISCALL HandleChunkMessage(VisibleSectionManager*, const void* message) __attribute__((force_align_arg_pointer));
    static int LoadRegisteredChunk(void* chunk) __attribute__((force_align_arg_pointer));
    static int UnloadRegisteredChunk(void* chunk) __attribute__((force_align_arg_pointer));

    void* field_0;
    void* field_4;
    void* field_8;
    void* field_c;
    void* field_10;
    void* field_14;
    unsigned char unk_18[4];
    unsigned char unk_1c[4];
    void* field_20;
    void* field_24;
    unsigned char unk_28[8];
    unsigned char unk_30[4];
    unsigned char unk_34[0x14];
    void* field_48;
    void* field_4c;
    unsigned unk_50;
    void* field_54;
    void* field_58;
    void* field_5c;
    unsigned unk_60[0xaf0];
    int field_2c20;
    Record records[0x200];
    void* field_6424;
    void* field_6428;
    unsigned unk_642c;
    // 0x00725060 stores unsigned group keys in exactly 256 DWORD slots.
    // The separate dynamic registry at +0x60 retains unknown capacity.
    unsigned field_6430[256];
};
static_assert(offsetof(VisibleSectionManager, field_0) == 0x0);
static_assert(offsetof(VisibleSectionManager, field_4) == 0x4);
static_assert(offsetof(VisibleSectionManager, field_10) == 0x10);
static_assert(offsetof(VisibleSectionManager, field_54) == 0x54);
static_assert(offsetof(VisibleSectionManager, field_58) == 0x58);
static_assert(offsetof(VisibleSectionManager, field_5c) == 0x5c);
static_assert(offsetof(VisibleSectionManager, unk_50) == 0x50);
static_assert(offsetof(VisibleSectionManager, unk_60) == 0x60);
static_assert(offsetof(VisibleSectionManager, field_2c20) == 0x2c20);
static_assert(offsetof(VisibleSectionManager, records) == 0x2c24);
static_assert(offsetof(VisibleSectionManager, field_6424) == 0x6424);
static_assert(sizeof(VisibleSectionManager) == 0x6830);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern VisibleSectionManager sharedVisibleSectionManager
    __asm__("nfs_world_visible_section_manager");
}  // namespace detail
#endif

inline __attribute__((always_inline)) VisibleSectionManager& VisibleSectionManager::Shared() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::sharedVisibleSectionManager;
#else
    return *reinterpret_cast<VisibleSectionManager*>(0x009a3b50u);
#endif
}

}  // namespace nfs::world

static_assert(offsetof(nfs::world::VisibleSectionManager, field_8) == 0x8);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_c) == 0xc);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_14) == 0x14);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_20) == 0x20);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_24) == 0x24);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_48) == 0x48);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_4c) == 0x4c);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_6428) == 0x6428);
static_assert(offsetof(nfs::world::VisibleSectionManager, field_6430) == 0x6430);

#pragma once

#include "core/original.h"
#include "game/world/collision/world_connection_reference.h"
#include <cstddef>

namespace nfs::camera {
struct ShowcaseConstructionArguments {
    void* parameters;
    void* target;
};

// The 48h allocation and its two interface tables are witnessed by 47A820
// and 4854A0. The cached record/interior words belong to reference+28.
struct __attribute__((may_alias)) CDActionShowcase {
    unsigned table;
    unsigned char comList[0x14];
    unsigned holderTable;
    void* holderList;
    void* director;
    void* anchor;
    world::WorldConnectionReference reference;
    void* target;
    void* attachments;
    void* car;
    void* savedRecord;

    static __attribute__((noipa)) CDActionShowcase* MakeForRegistered(void* parameters);
    static CDActionShowcase* ConstructArguments(CDActionShowcase*,
        const volatile ShowcaseConstructionArguments&);
    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags)
        __attribute__((force_align_arg_pointer));
    void AcquireCar();
    void UpdateArgument(const volatile unsigned& stepCell);
    void DropBindings(void* candidate);
    void* GetMover() const;
};
static_assert(sizeof(ShowcaseConstructionArguments) == 8);
static_assert(sizeof(CDActionShowcase) == 0x48);
static_assert(alignof(CDActionShowcase) == 4);
#define SHOWCASE_OFFSET(member, value) static_assert(offsetof(CDActionShowcase, member) == value)
SHOWCASE_OFFSET(table, 0);
SHOWCASE_OFFSET(comList, 4);
SHOWCASE_OFFSET(holderTable, 0x18);
SHOWCASE_OFFSET(holderList, 0x1c);
SHOWCASE_OFFSET(director, 0x20);
SHOWCASE_OFFSET(anchor, 0x24);
SHOWCASE_OFFSET(reference, 0x28);
SHOWCASE_OFFSET(target, 0x38);
SHOWCASE_OFFSET(attachments, 0x3c);
SHOWCASE_OFFSET(car, 0x40);
SHOWCASE_OFFSET(savedRecord, 0x44);
#undef SHOWCASE_OFFSET

extern "C" CDActionShowcase* NFS_THISCALL ShowcaseConstructArguments(
    CDActionShowcase*, const volatile ShowcaseConstructionArguments&);
extern "C" void NFS_THISCALL ShowcaseUpdateArgument(CDActionShowcase*, const volatile unsigned&);
extern "C" void NFS_THISCALL ShowcaseDropBindings(CDActionShowcase*, void*);
}  // namespace nfs::camera

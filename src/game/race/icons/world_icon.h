#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::render { struct EmitterGroup; }
namespace nfs::world { struct WorldModel; }

namespace nfs::race {

// The icon's deleting entry returns exactly this 0x20-byte record to FastMem.
struct __attribute__((may_alias)) WorldIcon {
    unsigned short kind;
    unsigned short flags;
    short section;
    short alternate;
    world::WorldModel* model;
    render::EmitterGroup* group;
    unsigned positionWords[3];
    short heading;
    unsigned short unk_1e;

    static WorldIcon* Construct(void* storage, unsigned short kind,
                                const unsigned* position, float angle);
    void FindSection();
    void UpdateTransform();
    static void DropToGround(WorldIcon* icon);
    void ReleaseView();
    void Activate();
    static world::WorldModel* CreateModel(unsigned name);
    static world::WorldModel* NFS_STDCALL CreateModelEntry(unsigned)
        __attribute__((naked, noipa));
    render::EmitterGroup* SpawnEmitter(unsigned key);
    static render::EmitterGroup* NFS_THISCALL SpawnEmitterEntry(
        WorldIcon*, unsigned) __attribute__((naked, noipa));
    static WorldIcon* OnEmitterReleased(WorldIcon*, unsigned group);
    void ShowIfActive();
    void Show();
    void Hide();
    void Unspawn();
    void Reset();
    WorldIcon* Destroy(unsigned flags);

private:
    static world::WorldModel* CreateModelIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static render::EmitterGroup* SpawnEmitterIncoming(WorldIcon*, const unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(sizeof(WorldIcon) == 0x20);
static_assert(offsetof(WorldIcon, kind) == 0);
static_assert(offsetof(WorldIcon, flags) == 2);
static_assert(offsetof(WorldIcon, section) == 4);
static_assert(offsetof(WorldIcon, alternate) == 6);
static_assert(offsetof(WorldIcon, model) == 8);
static_assert(offsetof(WorldIcon, group) == 0xc);
static_assert(offsetof(WorldIcon, positionWords) == 0x10);
static_assert(offsetof(WorldIcon, heading) == 0x1c);
static_assert(offsetof(WorldIcon, unk_1e) == 0x1e);

}  // namespace nfs::race

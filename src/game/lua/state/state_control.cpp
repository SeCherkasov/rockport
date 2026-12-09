#include "game/lua/state/state_control.h"

#include <cstddef>

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) CollectorAccounting {
    unsigned char unk_00[0x20];
    unsigned collectionThreshold;
    unsigned allocatedBytes;
};
static_assert(offsetof(CollectorAccounting, collectionThreshold) == 0x20);
static_assert(offsetof(CollectorAccounting, allocatedBytes) == 0x24);

// Only the fields written by the native reset operation are described.
struct __attribute__((may_alias)) InitialState {
    unsigned char unk_00[0x14];
    unsigned unk_14;
    unsigned unk_18;
    unsigned unk_1c;
    unsigned unk_20;
    unsigned unk_24;
    unsigned unk_28;
    unsigned short unk_2c;
    unsigned short unk_2e;
    unsigned char unk_30;
    unsigned char unk_31;
    unsigned char unk_32;
    unsigned char unk_33;
    unsigned unk_34;
    unsigned unk_38;
    unsigned unk_3c;
    unsigned globalsKind;
    unsigned unk_44;
    unsigned unk_48;
    unsigned unk_4c;
    unsigned unk_50;
    unsigned unk_54;
};
static_assert(sizeof(InitialState) == 0x58);
static_assert(offsetof(InitialState, unk_1c) == 0x1c);
static_assert(offsetof(InitialState, unk_2c) == 0x2c);
static_assert(offsetof(InitialState, unk_30) == 0x30);
static_assert(offsetof(InitialState, unk_34) == 0x34);
static_assert(offsetof(InitialState, globalsKind) == 0x40);
static_assert(offsetof(InitialState, unk_54) == 0x54);
}  // namespace

unsigned StateControl::CollectionThreshold(ValueStack* state) {
    return reinterpret_cast<volatile CollectorAccounting*>(state->shared)
        ->collectionThreshold >> 10;
}

unsigned StateControl::AllocatedKilobytes(ValueStack* state) {
    return reinterpret_cast<volatile CollectorAccounting*>(state->shared)
        ->allocatedBytes >> 10;
}

void StateControl::SetCollectionThreshold(ValueStack* state, unsigned kilobytes) {
    auto* const accounting = reinterpret_cast<volatile CollectorAccounting*>(state->shared);
    accounting->collectionThreshold = kilobytes > 0x3fffffu
        ? 0xffffffffu : kilobytes << 10;
}

ValueStack* NFS_REGPARM3 StateControl::Reset(ValueStack* state) {
    auto& initial = *reinterpret_cast<volatile InitialState*>(state);
    initial.unk_1c = 0;
    initial.unk_20 = 0;
    initial.unk_50 = 0;
    initial.unk_3c = 0;
    initial.unk_32 = 0;
    initial.unk_30 = 0;
    initial.unk_34 = 0;
    initial.unk_31 = 1;
    initial.unk_38 = 0;
    initial.unk_48 = 0;
    initial.unk_2c = 0;
    initial.unk_2e = 0;
    initial.unk_14 = 0;
    initial.unk_28 = 0;
    initial.unk_54 = 0;
    initial.globalsKind = 0;
    return state;
}

}  // namespace nfs::lua

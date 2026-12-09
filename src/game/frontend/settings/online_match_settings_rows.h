#pragma once

#include "core/original.h"
#include "game/frontend/widgets/fe_toggle_widget.h"

namespace nfs::frontend {

// Native debug allocation identities and the matching constructor table stores.
struct __attribute__((may_alias)) OL_NumPlayers {
    FEToggleWidget widget;
    union { unsigned initialPlayerLimit; int field_5c; };
    union { unsigned selectedPlayerCount; int field_60; };

    OL_NumPlayers* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Initialize(unsigned flag);
    static OL_NumPlayers* NFS_THISCALL InitializeStorage(OL_NumPlayers*, unsigned)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
};
struct __attribute__((may_alias)) OL_DisconnectPercentage {
    FEToggleWidget widget;
    union { unsigned minimumChoice; int field_5c; };

    OL_DisconnectPercentage* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Initialize(unsigned flag);
    static OL_DisconnectPercentage* NFS_THISCALL InitializeStorage(OL_DisconnectPercentage*, unsigned)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
};
static_assert(offsetof(OL_NumPlayers, initialPlayerLimit) == 0x5c);
static_assert(offsetof(OL_NumPlayers, selectedPlayerCount) == 0x60);
static_assert(sizeof(OL_NumPlayers) == 0x64);
static_assert(offsetof(OL_DisconnectPercentage, minimumChoice) == 0x5c);
static_assert(sizeof(OL_DisconnectPercentage) == 0x60);
}  // namespace nfs::frontend

#pragma once

#include "game/frontend/widgets/fe_toggle_widget.h"

namespace nfs::frontend {

// The first flag's UI meaning is not established by its stored-byte witness.
enum class OnlineOptionFlag : unsigned {
    Field174,
    BadConnectionWarning
};

// Choice rows own this prefix. The session-count row additionally carries the
// accepted FESliderWidget control and placement tail at offsets 0x5c..0x9c.
struct __attribute__((may_alias)) OnlineSettingsRow {
    FEToggleWidget row;

    unsigned ToggleStoredFlag(OnlineOptionFlag field, unsigned key);
    unsigned DrawStoredFlagOpaque(OnlineOptionFlag field, unsigned incomingEax);
    unsigned DrawConnectionStateOpaque(unsigned incomingEax);
    unsigned ApplySessionCount(unsigned key);
    unsigned DrawSessionCount();
    unsigned SetUpSessionCount();

private:
    unsigned AcceptAndRedraw(unsigned key);
    unsigned PublishTitleOpaque(unsigned title, unsigned incomingEax);
};

static_assert(sizeof(OnlineSettingsRow) == 0x5c);
static_assert(offsetof(OnlineSettingsRow, row) == 0);

}  // namespace nfs::frontend

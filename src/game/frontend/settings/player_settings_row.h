#pragma once

#include "game/frontend/widgets/fe_toggle_widget.h"

namespace nfs::frontend {

int SelectSettingsPlayer(int player);

// Per-player stored bytes retain explicit field names until their label or
// operation proves a more specific role. The selected player uses a 0x14 stride.
enum class PlayerOptionFlag : unsigned {
    Field80 = 0x00,
    Field81 = 0x01,
    Field82 = 0x02,
    Field83 = 0x03,
    Field84 = 0x04,
    Field85 = 0x05,
    Field86 = 0x06,
    Field87 = 0x07
};

struct __attribute__((may_alias)) PlayerSettingsRow {
    FEToggleWidget row;

    void InitializeChoice(unsigned table);
    unsigned ToggleFlag(PlayerOptionFlag field, unsigned key);
    unsigned StepTransmission(unsigned key);
    unsigned StepPair(unsigned key);
    unsigned ToggleMask(unsigned key);
    unsigned ToggleDeviceFlag(unsigned key);
    unsigned StepDrivingCamera(const volatile unsigned& incomingKey);
    unsigned DrawFlag(PlayerOptionFlag field);
    unsigned DrawTransmission();
    unsigned DrawPair();
    unsigned DrawDrivingCamera();
    unsigned DrawMask();

private:
    unsigned AcceptAndRedraw(unsigned key);
    void PublishTitle(unsigned name);
    unsigned PublishValue(unsigned name, unsigned nullReply);
};

static_assert(sizeof(PlayerSettingsRow) == 0x5c);
static_assert(offsetof(PlayerSettingsRow, row) == 0);

}  // namespace nfs::frontend

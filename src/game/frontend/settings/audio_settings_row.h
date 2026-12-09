#pragma once

#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/widgets/fe_slider_widget.h"

#include <cstddef>

namespace nfs::frontend {

// Channel numbers follow the seven stored volume words. Only the frontend
// music channel has a distinct native value-normalization rule.
enum class AudioVolumeChannel : unsigned {
    Channel0,
    Channel1,
    FrontendMusic,
    Channel3,
    Channel4,
    Channel5,
    Channel6
};

enum class AudioBoolean : unsigned {
    UnknownToggle,
    EaTraxMusicMode
};

// The shared 0x5c-byte row prefix; volume rows additionally own the accepted
// FESliderWidget control and placement tail, making their allocation 0x9c.
struct __attribute__((may_alias)) AudioSettingsRow {
    FEToggleWidget row;

    void InitializeVolume(unsigned table);
    void InitializeChoice(unsigned table);
    unsigned ApplyVolume(AudioVolumeChannel channel, unsigned key);
    unsigned Toggle(AudioBoolean setting, unsigned key);
    unsigned CycleOutputMode(unsigned key);
    unsigned DrawVolume(AudioVolumeChannel channel, unsigned name);
    unsigned DrawBoolean(AudioBoolean setting, unsigned name);
    unsigned DrawOutputMode();

private:
    unsigned AcceptAndRedraw(unsigned key);
    unsigned VolumeWord() const;
    FESliderWidget* VolumeWidget();
};

static_assert(sizeof(AudioSettingsRow) == 0x5c);
static_assert(offsetof(AudioSettingsRow, row) == 0);

}  // namespace nfs::frontend

#pragma once

#include "game/frontend/widgets/fe_toggle_widget.h"

namespace nfs::frontend {

// Field names remain explicit where the original stores no semantic name.
enum class VideoScalar : unsigned {
    Field28 = 0x28,
    Field2c = 0x2c,
    Field30 = 0x30
};
enum class VideoFlag : unsigned {
    Field34 = 0x34,
    Field39 = 0x39,
    Field3a = 0x3a,
    Field47 = 0x47
};
enum class VideoQuality : unsigned {
    Field3c = 0x3c,
    Field3d = 0x3d
};
enum class DisplayDetail : unsigned {
    Field08 = 0x08,
    Field24 = 0x24,
    Field44 = 0x44,
    Field58 = 0x58,
    Field68 = 0x68,
    Shadow = 0x80
};

// Choice rows use this complete 0x5c-byte prefix. Slider rows retain the
// accepted FESliderWidget control and tail in their 0x9c-byte allocation.
struct __attribute__((may_alias)) VideoSettingsRow {
    FEToggleWidget row;

    void InitializeSlider(unsigned flag, unsigned table);
    void InitializeChoice(unsigned char flag, unsigned table);
    unsigned ApplyScalar(VideoScalar field, unsigned key);
    unsigned ToggleFlag(VideoFlag field, unsigned key);
    unsigned StepPair(unsigned key);
    unsigned CycleQuality(VideoQuality field, unsigned key);
    unsigned ApplyDetail(DisplayDetail field, unsigned key);
    unsigned ChangeResolution(unsigned key);
    unsigned DrawScalar(VideoScalar field, unsigned name);
    unsigned DrawDetail(DisplayDetail field, unsigned name);
    unsigned DrawLevelOfDetail();
    static bool HasCustomLevelOfDetail();
    static void RedrawLevelOfDetailIfPresent();
    unsigned DrawSliderName(unsigned name);
    unsigned DrawQuality(VideoQuality field, unsigned name);
    void DrawResolution();
    unsigned ConfigureLevelOfDetail();
    unsigned ConfigureShadowDetail();

private:
    unsigned AcceptAndRedraw(unsigned key);
    unsigned RedrawSlider();
    unsigned SampleWord() const;
    void PublishTitle(unsigned name);
};

static_assert(sizeof(VideoSettingsRow) == 0x5c);
static_assert(offsetof(VideoSettingsRow, row) == 0);

}  // namespace nfs::frontend

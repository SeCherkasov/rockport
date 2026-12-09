#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend::widescreen {
// Retail package selection is independent of the port's dynamic widescreen layout.
unsigned char UseRetailWidescreenAssets();
const char* SelectRetailIntroMoviePackage();

inline bool InLoadingScreen = false;
// Actual backbuffer dimensions, published at 0x00982BE4/0x00982BE8.
inline unsigned Width() { const unsigned value = *reinterpret_cast<const unsigned*>(NFS_AT(bss_00982BE4)); return value ? value : 640u; }
inline unsigned Height() { const unsigned value = *reinterpret_cast<const unsigned*>(NFS_AT(bss_00982BE8)); return value ? value : 480u; }
inline float Aspect() { return static_cast<float>(Width()) / static_cast<float>(Height()); }
// WidescreenFix shared 0x008AE8F8, referenced at 0x006C9C45.
inline float AutosculptWidth() { return 480.0f * Aspect(); }
// WidescreenFix arrest-blur UV scale at 0x006D4C1B (0x008AFA08).
inline float ArrestBlurScaleX() { return (1.0f / 640.0f) * ((4.0f / 3.0f) / Aspect()); }
inline float HudScaleX() { return (1.0f / static_cast<float>(Width()) * (static_cast<float>(Height()) / 480.0f)) * 2.0f; }
inline float HudHalfWidth() { return 640.0f / (640.0f * HudScaleX()); }
inline float HudOffset() { return HudHalfWidth() - 320.0f; }
// Auto-fit keeps the configured unit scale as the upper bound.
inline float FrontEndScale() { const float scale = Aspect() / (4.0f / 3.0f); return scale < 1.0f ? scale : 1.0f; }
inline float MovieScale() { const float scale = Aspect() / (16.0f / 9.0f); return scale < 1.0f ? scale : 1.0f; }
inline float HorizontalProjectionScale() { return (1.0f / (Aspect() / (4.0f / 3.0f))) / 1.047485948f; }
}

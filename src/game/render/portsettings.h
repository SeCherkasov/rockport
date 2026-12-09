#pragma once

#include "game/render/lighting/shadow_targets.h"

#include "core/config.h"
#include "game/frontend/widescreen.h"

namespace nfs::render::portsettings {
inline unsigned RequestedShadowHeight() { return ::nfs::ShadowResolution(); }
inline unsigned RequestedShadowWidth() {
    const float width = RequestedShadowHeight() * (::nfs::frontend::widescreen::Aspect() / (4.0f / 3.0f));
    return width > 16384.0f ? 16384u : (width > 1.0f ? static_cast<unsigned>(width) : 1u);
}
inline float ShadowBiasScale() {
    const unsigned width = ShadowTargets::Width(), height = ShadowTargets::Height();
    const unsigned largest = width > height ? width : height;
    return largest > 3072u ? static_cast<float>(largest) / 3072.0f : 1.0f;
}
}

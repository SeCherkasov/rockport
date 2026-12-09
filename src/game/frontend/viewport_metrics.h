#pragma once
#include "game/input/bindings/cursor_state.h"
#include "game/render/passes/frontend_quad_vertices.h"

namespace nfs::frontend {
// Renderer-owned backbuffer cells are borrowed, so resize changes are visible
// to the next UI calculation. Zero dimensions retain the port's 640x480 fallback.
struct ViewportMetrics {
    const volatile unsigned& width;
    const volatile unsigned& height;
    unsigned Width() const;
    unsigned Height() const;
    float Aspect() const;
    float AutosculptWidth() const;
    float ArrestBlurScaleX() const;
    float HudScaleX() const;
    float HudHalfWidth() const;
    float HudOffset() const;
    float FrontEndScale() const;
    float MovieScale() const;
    float HorizontalProjectionScale() const;
};
struct FrontendCursorValues {
    const volatile input::CursorState& cursor;
    const ViewportMetrics& viewport;
    const volatile float& halfHeight;
    void ReadPosition(float* across, float* down) const;
    float* ReadWheel(float*) const;
    bool IsInside(unsigned sample, const float* corner, const float* span) const;
    void WriteSnapshot(volatile short*) const;
};
} // namespace nfs::frontend

namespace nfs::render {
void BuildFrontendQuad(const FrontendQuadShape&, const frontend::ViewportMetrics&,
                       float scaleY, FrontendQuadVertex (&output)[4]);
}

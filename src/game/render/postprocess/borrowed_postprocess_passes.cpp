#if defined(__x86_64__)
#include "game/render/postprocess/borrowed_postprocess_passes.h"
#include "platform/render.h"
#include <bit>
#include <cstdlib>

namespace nfs::render {
namespace {
void* Selected(void* const (&cells)[3], int selector) {
    if (selector < -1 || selector > 1) std::abort();
    return cells[selector + 1];
}
}
void BorrowedMotionBlurPasses::CopyScene() {
    const auto status=platform::render::CopySurface(targets_.device,targets_.display,Selected(targets_.surfaces,0));
    if(okay_)*okay_=status>=0&&*okay_;
}
void BorrowedMotionBlurPasses::FourTaps(unsigned pass, float (&weights)[4], float (&corners)[4]) {
    const int source = pass == 0 ? 0 : 1;
    const int destination = pass == 0 ? 1 : 0;
    const auto status=RenderFourTapPass(sink_,Selected(targets_.surfaces,destination),
                     Selected(targets_.textures,source),4,weights,corners);
    if(okay_)*okay_=status>=0&&*okay_;
}
void BorrowedMotionBlurPasses::Compose(unsigned colour, unsigned source, unsigned destination) {
    platform::render::SetPipelineProperty(targets_.device,
        platform::render::gpu::PipelineProperty::BlendColour, colour);
    void* textures[] = {Selected(targets_.textures, 0)};
    const unsigned white = 0xffffffffu;
    const auto status=RenderPanelPass(state_,sink_,targets_.display,1,textures,&white,
                    1,source,destination,white);
    if(okay_)*okay_=status>=0&&*okay_;
}
volatile unsigned* BorrowedColourGradePasses::Map(void* texture) {
    platform::render::ImageMapping mapping{};
    const long status = platform::render::MapTexture(texture, 0, &mapping, platform::render::MapAccess::Write);
    if (status < 0 || !mapping.bits) std::abort();
    return static_cast<volatile unsigned*>(mapping.bits);
}
unsigned BorrowedColourGradePasses::Unmap(void* texture, bool submitted) {
    const long status = platform::render::UnlockTexture(texture, 0);
    if (submitted) platform::render::SubmitTextureWrite(texture, 0);
    return static_cast<unsigned>(status);
}
void BorrowedColourGradePasses::SetColourMask(unsigned mask) {
    platform::render::SetPipelineProperty(targets_.device,
        platform::render::gpu::PipelineProperty::ColourMask, mask);
}
bool BorrowedColourGradePasses::Split() const { return targets_.split; }
void BorrowedColourGradePasses::DrawTarget(void* target, int source, unsigned pass) {
    PostprocessPassState state = state_;
    state.gradeScale = frame_.scale;
    state.gradeLevel = std::bit_cast<unsigned>(frame_.blend);
    state.gradeSquare = frame_.tables.square;
    state.gradeRamp = frame_.tables.ramp;
    RenderFullscreenPass(state, sink_, target, Selected(targets_.textures, source), 13, 0, 2, 1, pass);
}
void BorrowedColourGradePasses::Draw(int target, int source, unsigned pass) {
    DrawTarget(Selected(targets_.surfaces, target), source, pass);
}
void BorrowedColourGradePasses::DrawToDisplay(int source, unsigned pass) {
    DrawTarget(targets_.display, source, pass);
}
} // namespace nfs::render
#endif

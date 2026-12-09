#pragma once
#include "game/render/passes/native_postprocess_pass.h"
#include "game/render/postprocess/colour_table_pixels.h"
#include "game/render/postprocess/motion_blur_frame.h"

namespace nfs::render {
struct BorrowedPostprocessTargets {
    void* device;
    void* display;
    // Selectors -1, 0 and 1 name the predecessor and the two ping-pong cells.
    void* surfaces[3];
    void* textures[3];
    bool split;
};
class BorrowedMotionBlurPasses final : public MotionBlurPasses {
public:
    BorrowedMotionBlurPasses(BorrowedPostprocessTargets& targets,
        PostprocessPassState& state, PostprocessPassSink& sink,bool* okay=nullptr)
        : targets_(targets), state_(state), sink_(sink),okay_(okay) {}
    void CopyScene() override;
    void FourTaps(unsigned, float (&)[4], float (&)[4]) override;
    void Compose(unsigned, unsigned, unsigned) override;
private:
    BorrowedPostprocessTargets& targets_;
    PostprocessPassState& state_;
    PostprocessPassSink& sink_;
    bool* okay_;
};
class BorrowedColourGradePasses final : public ColourGradePasses {
public:
    BorrowedColourGradePasses(BorrowedPostprocessTargets& targets,
        PostprocessPassState& state, ColourGradeFrame& frame, PostprocessPassSink& sink)
        : targets_(targets), state_(state), frame_(frame), sink_(sink) {}
    volatile unsigned* Map(void*) override;
    unsigned Unmap(void*, bool) override;
    void SetColourMask(unsigned) override;
    bool Split() const override;
    void Draw(int, int, unsigned) override;
    void DrawToDisplay(int, unsigned) override;
private:
    void DrawTarget(void*, int, unsigned);
    BorrowedPostprocessTargets& targets_;
    PostprocessPassState& state_;
    ColourGradeFrame& frame_;
    PostprocessPassSink& sink_;
};
} // namespace nfs::render

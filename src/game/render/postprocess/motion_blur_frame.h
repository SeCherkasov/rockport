#pragma once
namespace nfs::render {
struct MotionBlurFrame {
    const float* viewMatrix;
    const float* velocity;
    float speedInput;
    float strength, increase, decrease;
    float minimum, full, maximumLevel, scale;
    bool pendingFlush, permitted, alternate;
};
struct MotionBlurPasses {
    virtual void CopyScene() = 0;
    virtual void FourTaps(unsigned pass, float (&weights)[4], float (&corners)[4]) = 0;
    virtual void Compose(unsigned blendColour, unsigned first, unsigned second) = 0;
};
void RenderMotionBlur(MotionBlurFrame& frame, MotionBlurPasses& passes);
}

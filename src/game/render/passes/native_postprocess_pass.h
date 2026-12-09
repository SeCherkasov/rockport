#pragma once

namespace nfs::render {
struct FullscreenTap;
struct PostprocessExtent { unsigned width, height; };
struct PostprocessVertex {
    float x, y, z;
    unsigned colour;
    float uv[8];
};
static_assert(sizeof(PostprocessVertex) == 48);
struct PostprocessPassSetup {
    void* target;
    unsigned shader, pass, blend, source, destination;
    bool clearDepth, resetAlphaTest, fourUv;
};
enum class PostprocessParameter {
    Weights, TapVector, TapLevel, GradeVector, GradeLevel, GradeFixed
};
// The caller owns resources and the GPU/material lifetime. These sinks receive
// the finished arithmetic outputs; they never calculate coordinates or weights.
struct PostprocessPassSink {
    virtual PostprocessExtent SurfaceSize(void* target) = 0;
    virtual PostprocessExtent TextureSize(void* texture) = 0;
    // Select/bind the target and shader. Submit performs the configured pass
    // draw after parameter uploads; End restores the caller's view/viewport.
    virtual void Begin(const PostprocessPassSetup&) = 0;
    virtual void SampleCount(unsigned shader, unsigned count) = 0;
    virtual void Texture(unsigned slot, void* texture) = 0;
    virtual void Vectors(PostprocessParameter, const float* values, unsigned count) = 0;
    virtual void Scalar(PostprocessParameter, unsigned bits) = 0;
    virtual void Identity() = 0;
    // Four vertices are a triangle fan. All borrowed arrays are consumed here.
    virtual void Submit(const void* vertices, unsigned count, unsigned stride) = 0;
    virtual long End() = 0;
};
struct PostprocessPassState {
    int displayWidth, displayHeight;
    bool reducedSamples;
    bool fading;
    float fade, sourceLevel;
    float gradeScale;
    float gradeColour[3];
    unsigned gradeW, gradeLevel;
    void* gradeSquare;
    void* gradeRamp;
    bool panelClearsDepth;
};
long RenderFullscreenPass(const PostprocessPassState&, PostprocessPassSink&,
    void* target, void* texture, unsigned mode, unsigned blend, unsigned source,
    unsigned destination, unsigned pass);
// Counts/modes retain the original valid range: one through four active taps
// or panel layers. Panel mode five selects the caller-owned special shader.
long RenderTapPass(const PostprocessPassState&, PostprocessPassSink&,
    void* target, void* texture, int count, const FullscreenTap* taps, int mode);
long RenderFourTapPass(PostprocessPassSink&, void* target, void* texture,
    int count, const float* vector, const float* rectangle);
long RenderPanelPass(const PostprocessPassState&, PostprocessPassSink&,
    void* target, int mode, void* const* textures, const unsigned* tints,
    unsigned blend, unsigned source, unsigned destination, unsigned vertexWord);
} // namespace nfs::render

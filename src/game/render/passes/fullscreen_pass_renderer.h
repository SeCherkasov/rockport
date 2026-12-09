#pragma once

namespace nfs::render {

// Native tap records are three float words; the weight is also uploaded raw.
struct __attribute__((may_alias)) FullscreenTap {
    float weight;
    float offsetU;
    float offsetV;
};
static_assert(sizeof(FullscreenTap) == 12);

class FullscreenPassRenderer final {
public:
    // The native endings carry SetViewport's result through EAX.
    static long Render(void* target, void* texture, unsigned mode,
                       unsigned blend, unsigned source, unsigned destination,
                       unsigned pass);
    static long RenderTaps(void* target, void* texture, int count,
                           const FullscreenTap* taps, int mode);
    static long RenderFourTaps(void* target, void* texture, int count,
                               const unsigned* vectorWords,
                               const float* rectangle);

private:
    struct RenderArguments;
    struct TapArguments;
    struct FourTapArguments;
    struct Workspace;
    struct TapWorkspace;
    struct FourTapWorkspace;
    friend struct FullscreenPassRendererEntries;

    static long RenderBorrowed(RenderArguments& arguments);
    static long RenderTapsBorrowed(TapArguments& arguments);
    static long RenderFourTapsBorrowed(FourTapArguments& arguments);
    static void BuildQuad(Workspace& work);
    static void ConfigureParameters(void* effect, unsigned mode, Workspace& work);
    static int BeginTapPass(TapArguments& arguments, TapWorkspace& work,
                            int mode, void*& effect);
    static void BuildTapQuad(TapWorkspace& work);
    static void ConfigureTaps(TapArguments& arguments, TapWorkspace& work,
                               void* effect, int heldCount);
    static void ConfigureTapLevel(void* effect, TapWorkspace& work);
    static void* BuildFourTapQuad(FourTapArguments& arguments,
                                  FourTapWorkspace& work);
    static void ConfigureFourTaps(FourTapArguments& arguments,
                                   FourTapWorkspace& work, void* effect);
};

}  // namespace nfs::render

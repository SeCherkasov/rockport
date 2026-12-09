#pragma once

namespace nfs::render {

struct FullscreenTap;
struct SurfaceFilterState;

class SurfaceFilterPasses final {
public:
#if defined(__i386__)
    static void ResolveScene();
    static void FilterPair();
    static void FilterRepeatedly();

private:
    static void CopyBackbuffer(void* target);
    static void Filter(unsigned target, unsigned texture, const FullscreenTap* taps,
                       int count, int mode);
#else
    static void ResolveScene(SurfaceFilterState&);
    static void FilterPair(SurfaceFilterState&);
    static void FilterRepeatedly(SurfaceFilterState&);
#endif
};

}  // namespace nfs::render

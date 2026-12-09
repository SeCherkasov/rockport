#pragma once

namespace nfs::anim {
struct AnimationRuntimeEntries;

class AnimationRuntime {
public:
    static void Initialize(unsigned capacity);
    static void Shutdown();
private:
    friend struct AnimationRuntimeEntries;
    static void InitializeArgument(const volatile unsigned& capacity);
};
}  // namespace nfs::anim

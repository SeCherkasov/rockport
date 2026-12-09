#pragma once

namespace nfs::car {
using RenderFrameWord = unsigned __attribute__((may_alias));
struct __attribute__((aligned(16), may_alias)) RenderReferenceFrame {
    volatile RenderFrameWord words[16];

    void SetIdentity();
    void SetMirror();
};
static_assert(sizeof(RenderReferenceFrame) == 0x40);
static_assert(alignof(RenderReferenceFrame) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern RenderReferenceFrame halfTurnRenderFrame __asm__("halfTurnRenderFrame");
extern RenderReferenceFrame mirrorRenderFrame __asm__("mirrorRenderFrame");
#endif

// Persistent resources and reference frames shared by car part rendering.
// The existing pool service retains allocation and shutdown responsibility.
class CarRenderEnvironment {
public:
    static void Initialize();

private:
    static void CreatePartModelPool();
    static void PrepareHalfTurnFrame();
    static void PrepareMirrorFrame();
};
}  // namespace nfs::car

#pragma once

namespace nfs::render {
struct LightContext;
// Two alternating banks hold temporary render records until the next frame.
class FrameArena {
public:
    static void Open(unsigned totalBytes);
    static void OpenBanks(unsigned bytesPerBank);
    static void ReleaseBanks();
    static void* AllocateBytes(unsigned bytes);
    static void* AllocateMatrices(unsigned count);
    static void Swap();
    static LightContext* AllocateViewContext();
};
}  // namespace nfs::render

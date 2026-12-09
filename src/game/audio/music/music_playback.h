#pragma once

#include <cstddef>

namespace nfs::audio {

// Music playback object, vtable 0x00899920. The controller is shared by
// track loading, restart and gain scaling. Offsets
// are from the bodies at 0x004DEAB0, 0x004DEBC0, 0x004F0330; the size is
// not known (no constructor read).
struct MusicPlayback {
    // 0x004DEC30: release shared players, track bindings and workspace.
    static void Shutdown();

    unsigned char pad_0[0x28];
    void* soundController;
};
static_assert(offsetof(MusicPlayback, soundController) == 0x28);

}  // namespace nfs::audio

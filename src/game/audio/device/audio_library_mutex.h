#pragma once

namespace nfs::audio {
// Owns the default sound-library mutex. The game can install a registry hook
// while the outer library lock continues to track its nesting independently.
class AudioLibraryMutex final {
public:
    static int Enter();
    static int Leave();
    static unsigned Create();
    static int Close();
    static unsigned Wait();
    static int Release();
    static int DefaultEnter();
    static int DefaultLeave();
    static int RegistryEnter();
};
} // namespace nfs::audio

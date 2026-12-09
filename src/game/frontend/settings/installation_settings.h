#pragma once

namespace nfs::frontend {

// Installer registry values: registration, data paths, sizes and locale.
// 6CB680 is cdecl with no arguments; both native tails return byte 1 in AL.
class InstallationSettings final {
public:
    static unsigned char Read();
};

}  // namespace nfs::frontend

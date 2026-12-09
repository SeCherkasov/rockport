#pragma once

namespace nfs::camera {

// The two global key-table cursors are separate from procedural shake noise.
class CameraShakerPlayback final {
public:
    static unsigned Advance(unsigned tickWord, unsigned eaxSeed);
    static unsigned AdvanceEntry(unsigned tickWord);
};

} // namespace nfs::camera

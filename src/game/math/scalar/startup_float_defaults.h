#pragma once

namespace nfs::math {

// Callbacks for three fixed positions in the game's startup table.
class StartupFloatDefaults {
public:
    static void InitializeFloatDefault4500();
    static void InitializeFloatDefault100();
    static void InitializeAudioRedlineBound();
};

}  // namespace nfs::math

#pragma once

#include "game/audio/effects/eaxsound.h"

namespace nfs::audio {

// The nullable entry points check the runtime flag before touching the owner
// or interpreting the incoming word as a float.
class AudioSystem {
public:
    static EAXSound* Current();
    static unsigned __attribute__((naked, noipa)) Initialize();
    static void InitializeDriver(EAXSound* sound);
    static void UpdateEncoded(EAXSound* sound, unsigned elapsedBits);
    static void Shutdown();
    static void SetFrontEndScreenActive(bool enable, const char* name);
    static void LoadFrontEnd(unsigned completionWord, unsigned contextWord);
    static void LoadInGame(unsigned completionWord, unsigned contextWord);

private:
    static EAXSound* PrepareDriverStorage()
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::audio

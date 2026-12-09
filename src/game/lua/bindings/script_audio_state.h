#pragma once

namespace nfs::lua {
// Script-side game-audio state events and the cop-speech channel query.
class ScriptAudioState final {
public:
    static void SetFlag(const char* name, unsigned value);
    static bool IsCopSpeechPlaying();
private:
    struct PendingStateEvent;
    static void SetFlagIncoming(const char* const volatile* name, unsigned value);
    static void ConstructEvent(void*);
    static void CancelEvent(void*);
    static void ApplySoundState(unsigned state, unsigned value);
};
} // namespace nfs::lua

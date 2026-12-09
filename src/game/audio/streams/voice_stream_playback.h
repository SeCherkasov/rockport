#pragma once
#include "core/original.h"
namespace nfs::audio {
struct VoiceStreamWorkspace;
// Opens and replenishes the two-buffer, pitch-ramped voice stream.
class VoiceStreamPlayback final {
public:
    static int NFS_THISCALL Start(VoiceStreamWorkspace* owner, float amount);
    static unsigned NFS_THISCALL Fill(VoiceStreamWorkspace* owner, short* buffer);
    // Middleware callback words are (buffer, context), cdecl, full EAX.
    static unsigned FillFromCallback(short* buffer, VoiceStreamWorkspace* owner);
private:
    static int StartIncoming(VoiceStreamWorkspace* owner, volatile unsigned* amount);
    static unsigned FillIncoming(VoiceStreamWorkspace* owner, volatile unsigned* buffer);
};
} // namespace nfs::audio

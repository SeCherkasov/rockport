#pragma once
#include "core/original.h"
namespace nfs::audio {
struct VoiceStreamWorkspace;
class VoiceStreamConfiguration final {
public:
    // Description is held before original S4 becomes the integer/F32 scratch.
    // Only AL is the native status.
    static char NFS_THISCALL Configure(VoiceStreamWorkspace* owner, void* description);
    // These are the two physical F32 words. The native body reuses both
    // original incoming cells for its scaled float and rounded integer.
    static char NFS_THISCALL UpdateFrequency(VoiceStreamWorkspace* owner,
                                           unsigned positionBits, unsigned amountBits);
    // Native returns an un-narrowed x87 quotient, not a float return slot.
    static long double NFS_THISCALL Rate(VoiceStreamWorkspace* owner);
private:
    static char ConfigureIncoming(VoiceStreamWorkspace* owner, volatile unsigned* incoming);
    static char UpdateIncoming(VoiceStreamWorkspace* owner, volatile unsigned* incoming);
};
} // namespace nfs::audio

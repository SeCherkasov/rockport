#pragma once

namespace nfs::replay {

struct JoylogBuffer;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned replayPlaybackState __asm__("replayPlaybackState");
extern unsigned replayCaptureState __asm__("replayCaptureState");
extern JoylogBuffer* replayPlaybackBuffer __asm__("replayPlaybackBuffer");
extern JoylogBuffer* replayCaptureBuffer __asm__("replayCaptureBuffer");
extern int replayPrintEnd __asm__("replayPrintEnd");

struct ReplayPrintStorage {
    unsigned char* buffer;
    unsigned char unk_04[4];
};
static_assert(sizeof(ReplayPrintStorage) == 8);
extern ReplayPrintStorage replayPrintStorage __asm__("replayPrintStorage");
#endif

inline unsigned& PlaybackState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return replayPlaybackState;
#else
    return *reinterpret_cast<unsigned*>(0x009258d4u);
#endif
}

inline unsigned& CaptureState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return replayCaptureState;
#else
    return *reinterpret_cast<unsigned*>(0x009258d8u);
#endif
}

inline JoylogBuffer*& PlaybackBuffer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return replayPlaybackBuffer;
#else
    return *reinterpret_cast<JoylogBuffer**>(0x009258dcu);
#endif
}

inline JoylogBuffer*& CaptureBuffer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return replayCaptureBuffer;
#else
    return *reinterpret_cast<JoylogBuffer**>(0x009258e0u);
#endif
}

inline int& PrintEnd() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return replayPrintEnd;
#else
    return *reinterpret_cast<int*>(0x009258e4u);
#endif
}

inline unsigned char*& PrintBuffer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return replayPrintStorage.buffer;
#else
    return *reinterpret_cast<unsigned char**>(0x009258ecu);
#endif
}

}  // namespace nfs::replay

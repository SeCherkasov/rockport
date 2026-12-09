#pragma once
namespace nfs::audio {
class AudioParameterRecord final {
public:
    // cdecl1, EDX preserved, full EAX zero. Bytes 6, 7, 0x12 and 0x13 survive.
    static int Reset(void* record);
    static int ResetIncoming(void* record);
};
}

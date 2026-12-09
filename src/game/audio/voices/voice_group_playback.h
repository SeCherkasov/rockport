#pragma once

namespace nfs::audio {
// Starts one middleware channel and rolls back a group whose playback fails.
class VoiceGroupPlayback final {
public:
    static int Start(int slot, void* request, void* format, void* settings);
    static int StartFromHeader(int owner, int owner2, void* bank,
                               unsigned char* request, unsigned char* header,
                               int key, int velocity, int pitch);
    static int StartBankEntry(void* bank, unsigned char* entry, void* ownerWord1,
                              void* ownerWord2, unsigned char* request);
    static int PostBankEvent(int bank, int index, int argument);
    static void FlushPendingBankEvents(void* object, int second, int third);
    static int SelectNextRoute(int* cursor, void* record);
    static int StartSelectedVoice(int, int index, int rate, int left, int right,
                                  int, void* source);
private:
    static int StartIncoming(const volatile unsigned* incoming);
};
} // namespace nfs::audio

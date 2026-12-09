#pragma once

namespace nfs::net {
const char* ReadPeerReplyStatusEntry_863cc0(const char* text);

// Classifies the reply prefix and returns the text following its first line.
// The status destination is held across all searches and comparisons.
class PeerReplyStatus final {
public:
    static const char* Read(const char* text, volatile int* status);

private:
    static const char* ReadIncoming(volatile int* status, const void* originalText,
                                    void* scratch);
    friend const char* ReadPeerReplyStatusEntry_863cc0(const char* text);
};
}  // namespace nfs::net

#pragma once

namespace nfs::net {

// A key/value line of a peer reply. Values are bounded by CR/LF and capacity,
// not by NUL. Missing keys or '=' leave the destination untouched.
class PeerReplyFields final {
public:
    static int Read(const char* key, int capacity, const char* text,
                    char* output, int indexed);
private:
    static int ReadIncoming(const char* key, int capacity, const char* text,
                            const void* originalArguments);
    friend int ReadPeerReplyFieldEntry_863c10();
};
}  // namespace nfs::net

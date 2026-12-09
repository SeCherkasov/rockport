#pragma once

namespace nfs::net {

class TransportRecordReader final {
public:
    // cdecl1: validates/unfolds the received record in the connection store.
    // Returns its borrowed body pointer, or null on a digest mismatch.
    static unsigned char* Verify(void* connection)
        __attribute__((noipa, force_align_arg_pointer));
    // cdecl3: two borrowed key pointers, packet bytes, signed byte length.
    // Replies 0, -1 (short packet), or -2 (trailer mismatch).
    static int CheckTrailer(void** keys, const unsigned char* packet, int length)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net

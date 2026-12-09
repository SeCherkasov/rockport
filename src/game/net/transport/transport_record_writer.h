#pragma once

namespace nfs::net {

class TransportRecordWriter final {
public:
    // Three cdecl words. The payload is borrowed and copied during this call.
    // Returns zero on success, -1 when length is outside [1, 0x3e80].
    static int Append(void* session, const void* payload, int length)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net

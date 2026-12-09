#pragma once

namespace nfs::net {

class NetworkTextStorage final {
public:
    // Release the held network allocation, duplicate the late source and
    // publish its replacement. The reply retains the raw native EAX bits.
    __attribute__((naked)) static unsigned Replace(char** slot, const char* text);
private:
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned ReplaceIncoming(volatile unsigned* cells);
};

} // namespace nfs::net

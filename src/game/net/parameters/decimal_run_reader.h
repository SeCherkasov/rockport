#pragma once

namespace nfs::net {

class DecimalRunReader final {
public:
    // Clear the output first, accumulate modulo 2^32, and return the stop
    // cursor. A nonpositive width selects the native maximum of 256 digits.
    __attribute__((noipa, force_align_arg_pointer))
    static const char* Read(const char* text, int width, volatile unsigned* value);

    // Native EAX cursor, ECX width, ESI output; no stack arguments.
    __attribute__((naked)) static const char* ReadEntry();
};

} // namespace nfs::net

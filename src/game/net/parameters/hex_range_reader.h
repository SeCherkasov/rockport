#pragma once

namespace nfs::net {

class HexRangeReader final {
public:
    // Stop on the first non-hex signed byte; arithmetic wraps modulo 2^32.
    __attribute__((noipa, force_align_arg_pointer))
    static const signed char* ReadNumber(const signed char* cursor, unsigned* value);
    // Require ':' and skip an optional trailing ','.
    static const signed char* ReadRange(const signed char* cursor,
                                        unsigned* first, unsigned* last);

    __attribute__((naked)) static const signed char* ReadNumberEntry();
    __attribute__((naked)) static const signed char* ReadRangeEntry(unsigned* last);
private:
    struct LastArgument;
    __attribute__((noipa, force_align_arg_pointer))
    static const signed char* ReadRangeIncoming(const signed char* cursor,
        unsigned* first, LastArgument* lastArgument);
};

} // namespace nfs::net

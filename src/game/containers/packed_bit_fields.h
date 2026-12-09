#pragma once

namespace nfs::containers {
// Native packed-field encoding: aligned word runs and field/byte bit order.
class PackedBitFields final {
public:
    static unsigned WriteRun(unsigned value, unsigned base, unsigned bit,
                             unsigned width);
    static unsigned ReverseFields(void* buffer, int count, ...);

private:
    struct Field { unsigned width, cursor, overflow, bits; };
    static unsigned WriteIncoming(volatile unsigned* value, unsigned base,
                                  unsigned bit);
    static unsigned PrepareField(Field* field, volatile unsigned* buffer,
                                 unsigned cursor);
    static unsigned ReverseBytes(unsigned span, volatile unsigned* buffer);
};
}  // namespace nfs::containers

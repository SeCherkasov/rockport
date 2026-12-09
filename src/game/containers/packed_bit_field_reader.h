#pragma once

namespace nfs::containers {
// Decode the in-place packed representation using owned width/offset scratch arrays.
class PackedBitFieldReader final {
public:
    static unsigned ReadFields(void* buffer, int count, ...);
private:
    struct Stream { unsigned count, base, end, cursor; };
    struct Field { unsigned width, offset, overflow, bits; };
    static void CapturePairs(volatile unsigned* frame, unsigned count,
                             unsigned widths, unsigned offsets);
    static void ReverseStream(Stream* stream, volatile unsigned* frame,
                              unsigned count, unsigned widths, unsigned offsets);
    static unsigned ExtractField(Field* field, volatile unsigned* frame,
                                 unsigned base, unsigned cursor, unsigned delta);
};
}  // namespace nfs::containers

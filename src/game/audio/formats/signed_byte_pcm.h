#pragma once

namespace nfs::audio {
// Signed byte samples index the shared float table by their raw low byte.
class SignedBytePcm final {
public:
    static unsigned BuildTable();
    static void Expand(int count, const unsigned char* source,
                       unsigned* destination);
private:
    static unsigned BuildTableIncoming(volatile int* counter);
    static void ExpandIncoming(const volatile unsigned* input);
};
} // namespace nfs::audio

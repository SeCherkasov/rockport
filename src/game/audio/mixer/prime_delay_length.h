#pragma once

namespace nfs::audio {
// Integer sizing used for the feedback delay's prime-length buffer.
class PrimeDelayLength final {
public:
    static int SquareRoot(int value);
    static int Select(int first, int second);
    static int Aligned(int first, int second);

private:
    struct Selection { unsigned length; unsigned limit; unsigned remainder; };
    static unsigned long long RootIncoming(const volatile unsigned* value);
    static void SelectScaled(unsigned scaled, Selection* reply);
};
} // namespace nfs::audio

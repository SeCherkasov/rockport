#pragma once

namespace nfs::runtime {
// Each native thread owns a wrapping 32-bit state; the reply is its middle
// fifteen bits. This is separate from the game's shared random generator.
class ThreadRandom final {
public:
    static int Next();
};
} // namespace nfs::runtime

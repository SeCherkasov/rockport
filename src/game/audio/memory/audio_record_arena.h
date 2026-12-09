#pragma once

namespace nfs::audio {
// The middleware arena borrows its complete block from the library caller.
// Allocation records grow down from the block's end; payloads are 16-aligned.
class AudioRecordArena final {
public:
    static void Initialize(void* block, int bytes);
    static void* Allocate(unsigned bytes);
    static void* Release(unsigned address);
    static void* ReleaseBlock(void* block) {
        return Release(reinterpret_cast<unsigned>(block));
    }
    static void Clamp(const unsigned* offset, unsigned* available);
private:
    static void* AllocateIncoming(volatile unsigned* available);
};
} // namespace nfs::audio

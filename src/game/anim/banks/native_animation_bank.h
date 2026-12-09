#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace nfs::anim {
struct NativeAnimationChannelInfo {
    std::string name;
    std::uint32_t key{};
    unsigned frames{};
};
// Data-only ELF animation banks retain serialized offsets. Relocation targets
// are native views; no 32-bit pointer is written into the source image.
struct NativeAnimationSkeleton {
    std::uint32_t key{};
    unsigned count{};
    std::vector<std::uint8_t> records;
    std::vector<unsigned> scales;
    bool Load(std::span<const std::uint8_t> elf, std::string& error);
};
class NativeAnimationBank {

public:
    NativeAnimationBank();
    ~NativeAnimationBank();
    NativeAnimationBank(NativeAnimationBank&&) noexcept;
    NativeAnimationBank& operator=(NativeAnimationBank&&) noexcept;
    bool Load(std::span<const std::uint8_t> elf, std::string& error);
    std::span<const NativeAnimationChannelInfo> Channels() const;
    unsigned PoseWords(std::uint32_t key) const;
    bool Sample(std::uint32_t key, float frame, std::span<float> pose, std::string& error);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
